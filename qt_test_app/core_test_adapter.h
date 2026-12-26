#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QString>
#include <vector>

// Підключення заголовкових файлів чистий C++ бібліотеки ядра
#include "core.h"
#include "types.h"
#include "trajectory.h"

/**
 * @brief Клас CoreTestAdapter — C++ Адаптер між QML графічним інтерфейсом та чистою C++ бібліотекою ядра.
 * 
 * Цей клас успадковано від QObject. Він відповідає за:
 * 1. Збереження поточного стану вхідних даних (висота, вітер, модель балістики, список цілей).
 * 2. Валідацію вхідних даних та обробку помилок.
 * 3. Автоматичне скидання застарілого результату при будь-якій зміні вхідних параметрів.
 * 4. Конвертацію C++ типів ядра (std::vector<Target>, Sol_Candidate) у типи Qt/QML (QVariantList, QVariantMap).
 */
class CoreTestAdapter : public QObject
{
    Q_OBJECT

    // --- Властивості вхідних даних сцени (доступні для читання й запису в QML) ---
    /// Висота скиду боєприпасу у метрах (> 0)
    Q_PROPERTY(double altitude READ altitude WRITE setAltitude NOTIFY inputDataChanged)
    /// X-складова швидкості вітру (м/с)
    Q_PROPERTY(double windX READ windX WRITE setWindX NOTIFY inputDataChanged)
    /// Y-складова швидкості вітру (м/с)
    Q_PROPERTY(double windY READ windY WRITE setWindY NOTIFY inputDataChanged)
    /// Модель траєкторії балістики ("hover" або "forward")
    Q_PROPERTY(QString trajectoryModel READ trajectoryModel WRITE setTrajectoryModel NOTIFY inputDataChanged)

    // --- Властивості стану розрахунку та помилок (тільки читання) ---
    /// Прапорець наявності актуального результату розрахунку
    Q_PROPERTY(bool hasResult READ hasResult NOTIFY hasResultChanged)
    /// Повідомлення про помилку валідації або неможливість розрахунку
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

    // --- Результати для виведення в UI та відмалювання на QML Canvas ---
    /// Результати розрахунку (точка влучання, точка скиду, боєприпас, виграш, радіус)
    Q_PROPERTY(QVariantMap calculationResult READ calculationResult NOTIFY resultChanged)
    /// Список введених цілей для малювання на Canvas
    Q_PROPERTY(QVariantList targetList READ targetList NOTIFY targetListChanged)

public:
    /**
     * @brief Конструктор адаптера
     * @param parent Батьківський об'єкт QObject
     */
    explicit CoreTestAdapter(QObject *parent = nullptr);

    // --- Q_INVOKABLE методи, які можна викликати напряму з обробників QML (кнопок) ---

    /**
     * @brief Додати нову ціль до списку сцени
     * @param x Координата X цілі у метрах
     * @param y Координата Y цілі у метрах
     * @param hp Міцність цілі (> 0)
     * @param typeStr Назва типу цілі ("PERSONNEL", "LOGISTICS", "APC", "TANK", "RADAR")
     * @return true, якщо ціль успішно валідована й додана
     */
    Q_INVOKABLE bool addTarget(double x, double y, double hp, const QString &typeStr);

    /**
     * @brief Очистити весь список цілей та скинути результат
     */
    Q_INVOKABLE void clearTargets();

    /**
     * @brief Запустити розрахунок оптимального рішення через бібліотеку ядра
     * @return true при успішному розрахунку
     */
    Q_INVOKABLE bool calculate();

    // --- Геттери властивостей ---
    double altitude() const;
    double windX() const;
    double windY() const;
    QString trajectoryModel() const;
    bool hasResult() const;
    QString errorMessage() const;
    QVariantMap calculationResult() const;
    QVariantList targetList() const;

    // --- Сетери властивостей із валідацією ---
    void setAltitude(double val);
    void setWindX(double val);
    void setWindY(double val);
    void setTrajectoryModel(const QString &model);

signals:
    /// Сигнал про зміну вхідних параметрів польоту
    void inputDataChanged();
    /// Сигнал про зміну наявності результату (true/false)
    void hasResultChanged();
    /// Сигнал про зміну тексту помилки
    void errorMessageChanged();
    /// Сигнал про оновлення результатів розрахунку
    void resultChanged();
    /// Сигнал про зміну списку цілей
    void targetListChanged();

private:
    /// Скинути застарілий результат при зміні параметрів
    void resetCalculationResult();
    /// Установити текст помилки та відправити сигнал
    void setErrorMessage(const QString &msg);

    // Внутрішні змінні-члени стану
    double m_altitude{100.0};              ///< Поточна висота скиду
    double m_windX{0.0};                   ///< Швидкість вітру X
    double m_windY{0.0};                   ///< Швидкість вітру Y
    QString m_trajectoryModel{"hover"};    ///< Модель траєкторії

    bool m_hasResult{false};               ///< Статус наявності результату
    QString m_errorMessage;                ///< Текст помилки
    QVariantMap m_calculationResult;      ///< Кобінація результатів у форматі Qt

    std::vector<Target> m_targets;         ///< Масив цілей у типах бібліотеки ядра
};
