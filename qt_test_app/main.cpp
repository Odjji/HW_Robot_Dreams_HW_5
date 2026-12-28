#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "core_test_adapter.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    // Створюємо об'єкт адаптера ядра та реєструємо його в контексті QML
    CoreTestAdapter adapter;
    engine.rootContext()->setContextProperty("adapter", &adapter);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);


    engine.loadFromModule("TestAppModule", "main");

    return app.exec();
}

