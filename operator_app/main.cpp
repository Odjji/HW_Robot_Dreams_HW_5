#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QCommandLineParser>
#include <QCommandLineOption>

#include "ScenarioListModel.h"
#include "NetworkClient.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("OperatorConsole");
    app.setApplicationVersion("1.0");

    // Парсинг аргументів командного рядка для адреси та порту проксі
    QCommandLineParser parser;
    parser.setApplicationDescription("Drone Operator Console (HW 12)");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption hostOption(QStringList() << "a" << "address" << "host",
                                  "Proxy UDP Host Address", "host", "127.0.0.1");
    QCommandLineOption portOption(QStringList() << "p" << "port",
                                  "Proxy UDP Port", "port", "9500");

    parser.addOption(hostOption);
    parser.addOption(portOption);
    parser.process(app);

    QString host = parser.value(hostOption);
    quint16 port = static_cast<quint16>(parser.value(portOption).toUInt());

    qInfo() << "Підключення до проксі:" << host << ":" << port;

    ScenarioListModel scenarioModel;
    NetworkClient networkClient(host, port);

    // Підключаємо отримання нових сценаріїв до моделі списку
    QObject::connect(&networkClient, &NetworkClient::scenarioReceived,
                     &scenarioModel, &ScenarioListModel::addScenario);

    QQmlApplicationEngine engine;

    // Реєструємо C++ об'єкти в QML контексті
    engine.rootContext()->setContextProperty("scenarioModel", &scenarioModel);
    engine.rootContext()->setContextProperty("networkClient", &networkClient);

    const QUrl url(QStringLiteral("qrc:/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);

    engine.load(url);

    return app.exec();
}
