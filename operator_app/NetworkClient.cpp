#include "NetworkClient.h"
#include "net_codec.h"
#include "ScenarioParser.h"

#include <QNetworkDatagram>
#include <QDebug>
#include <sstream>
#include <algorithm>

NetworkClient::NetworkClient(const QString &host, quint16 port, QObject *parent)
    : QObject(parent), m_serverHost(host), m_serverPort(port)
{
    m_socket = new QUdpSocket(this);
    m_socket->bind(QHostAddress::AnyIPv4, 0);

    connect(m_socket, &QUdpSocket::readyRead, this, &NetworkClient::onReadyRead);

    // 1. Періодичний запит STATUS (щосекунди)
    m_statusTimer = new QTimer(this);
    connect(m_statusTimer, &QTimer::timeout, this, &NetworkClient::sendStatusQuery);
    m_statusTimer->start(1000);

    // 2. Таймер перевірки тиші та стану зв'язку (кожні 500 мс)
    m_checkConnectionTimer = new QTimer(this);
    connect(m_checkConnectionTimer, &QTimer::timeout, this, &NetworkClient::checkConnectionStatus);
    m_checkConnectionTimer->start(500);

    // 3. Таймер повторного запиту відсутніх частин (кожні 400 мс)
    m_retryTimer = new QTimer(this);
    connect(m_retryTimer, &QTimer::timeout, this, &NetworkClient::onRetryTimeout);

    // Перший запит STATUS при запуску
    sendStatusQuery();
}

void NetworkClient::sendDatagram(const std::string &payload) {
    std::string encoded = net_codec::encode_datagram(payload);
    m_socket->writeDatagram(encoded.c_str(), static_cast<qint64>(encoded.size()), m_serverHost, m_serverPort);
}

void NetworkClient::sendStatusQuery() {
    sendDatagram("STATUS");
}

void NetworkClient::checkConnectionStatus() {
    bool wasConnected = m_isConnected;
    int oldSilent = m_silentSeconds;

    if (!m_lastResponseTimer.isValid()) {
        m_isConnected = false;
        m_silentSeconds = 0;
    } else {
        qint64 elapsedMs = m_lastResponseTimer.elapsed();
        m_silentSeconds = static_cast<int>(elapsedMs / 1000);
        m_isConnected = (elapsedMs <= 3000);
    }

    if (wasConnected != m_isConnected || oldSilent != m_silentSeconds) {
        emit connectionStatusChanged(m_isConnected, m_silentSeconds);
    }
}

void NetworkClient::onReadyRead() {
    while (m_socket->hasPendingDatagrams()) {
        QNetworkDatagram datagram = m_socket->receiveDatagram();
        std::string rawData = datagram.data().toStdString();

        std::string payload;
        if (!net_codec::decode_datagram(rawData, payload)) {
            // CRC пошкоджено або невірний формат — ігноруємо датаграму!
            continue;
        }

        // Перезапускаємо таймер тиші при отриманні кожної коректної датаграми
        if (!m_lastResponseTimer.isValid()) {
            m_lastResponseTimer.start();
        } else {
            m_lastResponseTimer.restart();
        }

        processDatagram(payload);
    }
}

void NetworkClient::processDatagram(const std::string &payload) {
    std::istringstream iss(payload);
    std::string cmd;
    if (!(iss >> cmd)) return;

    if (cmd == "STATE") {
        uint32_t oldest = 0;
        uint32_t newest = 0;
        if (!(iss >> oldest >> newest)) return;

        m_newestAvailableId = newest;

        // Якщо наша черга m_nextFetchId виявилася меншою за найстаріший доступний ID — зсуваємося
        if (oldest > 0 && m_nextFetchId < oldest) {
            m_nextFetchId = oldest;
        }

        // Якщо зараз нічого не завантажується та є доступні нові сценарії
        if (m_currentDownloadingId == 0 && m_nextFetchId <= newest && newest > 0) {
            m_currentDownloadingId = m_nextFetchId;
            m_pendingParts.clear();
            m_totalPartsExpected = -1;
            m_retryCount = 0;

            // Запитуємо всі частини нового сценарію GET <id> -1
            sendDatagram("GET " + std::to_string(m_currentDownloadingId) + " -1");
            m_retryTimer->start(400);
        }
    }
    else if (cmd == "DATA") {
        uint32_t id = 0;
        int part = -1;
        int total = -1;

        if (!(iss >> id >> part >> total)) return;

        // Ігноруємо запізнілі датаграми від попередніх сценаріїв
        if (id != m_currentDownloadingId) return;

        // Перевіряємо суперечливий total
        if (m_totalPartsExpected != -1 && total != m_totalPartsExpected) return;

        m_totalPartsExpected = total;

        // Зчитуємо рядок даних (пропускаючи початковий пробіл)
        std::string line;
        if (iss.peek() == ' ') iss.get();
        std::getline(iss, line);

        m_pendingParts[part] = line;

        // Перевіряємо, чи зібрано всі частини від 0 до total - 1
        if (m_totalPartsExpected > 0 && static_cast<int>(m_pendingParts.size()) == m_totalPartsExpected) {
            std::vector<std::string> lines;
            lines.reserve(m_totalPartsExpected);
            bool allPresent = true;
            for (int i = 0; i < m_totalPartsExpected; ++i) {
                auto it = m_pendingParts.find(i);
                if (it == m_pendingParts.end()) {
                    allPresent = false;
                    break;
                }
                lines.push_back(it->second);
            }

            if (allPresent) {
                auto scenarioOpt = ScenarioParser::parse(m_currentDownloadingId, lines);
                if (scenarioOpt.has_value()) {
                    emit scenarioReceived(scenarioOpt.value());
                }

                // Сценарій успішно завантажено! Скидаємо стан та переходимо до наступного
                m_retryTimer->stop();
                m_currentDownloadingId = 0;
                m_nextFetchId++;
                m_pendingParts.clear();
                m_totalPartsExpected = -1;
            }
        }
    }
    else if (cmd == "ERR") {
        uint32_t id = 0;
        std::string errType;
        if (!(iss >> id >> errType)) return;

        if (id == m_currentDownloadingId) {
            if (errType == "EXPIRED" || errType == "UNKNOWN") {
                // Сценарій вибув з історії — пропускаємо його
                m_retryTimer->stop();
                m_currentDownloadingId = 0;
                m_nextFetchId++;
                m_pendingParts.clear();
                m_totalPartsExpected = -1;
            }
        }
    }
}

void NetworkClient::requestMissingParts() {
    if (m_currentDownloadingId == 0) return;

    if (m_totalPartsExpected == -1) {
        // Якщо ми ще не отримали жодної частини і не знаємо total — перезапитуємо GET <id> -1
        sendDatagram("GET " + std::to_string(m_currentDownloadingId) + " -1");
    } else {
        // Повторно запитуємо лише ті частини, яких бракує!
        for (int p = 0; p < m_totalPartsExpected; ++p) {
            if (m_pendingParts.find(p) == m_pendingParts.end()) {
                sendDatagram("GET " + std::to_string(m_currentDownloadingId) + " " + std::to_string(p));
            }
        }
    }
}

void NetworkClient::onRetryTimeout() {
    if (m_currentDownloadingId == 0) return;

    m_retryCount++;
    if (m_retryCount > 10) {
        // Якщо після 10 спроб сценарій не зчитується — зупиняємо повтори,
        // наступний STATUS/STATE спробує заново якщо він ще доступний
        m_retryTimer->stop();
        m_currentDownloadingId = 0;
        m_pendingParts.clear();
        m_totalPartsExpected = -1;
    } else {
        requestMissingParts();
    }
}


