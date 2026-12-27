#pragma once

#include <QObject>
#include <QUdpSocket>
#include <QHostAddress>
#include <QTimer>
#include <QElapsedTimer>
#include <map>
#include <string>
#include <vector>
#include "ScenarioData.h"

class NetworkClient : public QObject {
    Q_OBJECT

    // Властивості для відображення стану зв'язку в QML UI
    Q_PROPERTY(bool isConnected READ isConnected NOTIFY connectionStatusChanged)
    Q_PROPERTY(int silentSeconds READ silentSeconds NOTIFY connectionStatusChanged)

public:
    explicit NetworkClient(const QString &host, quint16 port, QObject *parent = nullptr);

    bool isConnected()  const { return m_isConnected; }
    int silentSeconds() const { return m_silentSeconds; }

signals:
    void scenarioReceived(const ScenarioData &scenario);
    void connectionStatusChanged(bool isConnected, int silentSeconds);

private slots:
    void onReadyRead();
    void sendStatusQuery();
    void checkConnectionStatus();
    void onRetryTimeout();

private:
    void sendDatagram(const std::string &payload);
    void processDatagram(const std::string &payload);
    void requestMissingParts();

    QUdpSocket *m_socket{nullptr};
    QHostAddress m_serverHost;
    quint16 m_serverPort{0};

    QTimer *m_statusTimer{nullptr}; 
    QTimer *m_checkConnectionTimer{nullptr};
    QTimer *m_retryTimer{nullptr};
    QElapsedTimer m_lastResponseTimer;

    bool m_isConnected{false};
    int m_silentSeconds{0};

    // Стан завантаження сценаріїв
    uint32_t m_newestAvailableId{0};
    uint32_t m_nextFetchId{1};
    uint32_t m_currentDownloadingId{0};
    int m_totalPartsExpected{-1};
    int m_retryCount{0};

    std::map<int, std::string> m_pendingParts;
};

