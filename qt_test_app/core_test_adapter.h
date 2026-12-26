#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QString>
#include <vector>

#include "core.h"
#include "types.h"
#include "trajectory.h"


class CoreTestAdapter : public QObject
{
    Q_OBJECT

   // Властивості вхідних даних для QML
    Q_PROPERTY(double altitude READ altitude WRITE setAltitude NOTIFY inputDataChanged)
    Q_PROPERTY(double windX READ windX WRITE setWindX NOTIFY inputDataChanged)
    Q_PROPERTY(double windY READ windY WRITE setWindY NOTIFY inputDataChanged)
    Q_PROPERTY(QString trajectoryModel READ trajectoryModel WRITE setTrajectoryModel NOTIFY inputDataChanged)

    // Властивості стану розрахунку та помилок
    Q_PROPERTY(bool hasResult READ hasResult NOTIFY hasResultChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage  NOTIFY errorMessageChanged)

     // Результати для виведення в UI та відмалювання на Canvas
    Q_PROPERTY(QVariantMap calculationResult READ calculationResult NOTIFY resultChanged)
    Q_PROPERTY(QVariantList targetList READ targetList NOTIFY targetListChanged)


public:
    explicit CoreTestAdapter(QObject *parent = nullptr);


    // Q_INVOKABLE методи, які можна викликати безпосередньо з QML
    Q_INVOKABLE bool addTarget( double x, double y, double hp, const QString &typeStr);
    Q_INVOKABLE void clearTargets();
    Q_INVOKABLE bool calculate();

    // Геттери та сетери.
    double altitude() const;
    double windX() const;
    double windY() const;
    QString trajectoryModel() const;
    bool hasResult() const;
    QString errorMessage() const;
    QVariantMap calculationResult() const;
    QVariantList targetList() const;

    //Cетери.

    void setAltitude(double val);
    void setWindX(double val);
    void setWindY(double val);
    void setTrajectoryModel(const QString &model);
    

    
    signals:
    void inputDataChanged();
    void hasResultChanged();
    void errorMessageChanged();
    void resultChanged();
    void targetListChanged();


    private:
    void resetCalculationResult();
    void setErrorMessage(const QString &msg);

    double m_altitude{100.0};
    double m_windX{0.0};
    double m_windY{0.0};
    QString m_trajectoryModel{"hover"};

    bool m_hasResult{false};
    QString m_errorMessage;
    QVariantMap m_calculationResult;

    std::vector<Target> m_targets;
    
};