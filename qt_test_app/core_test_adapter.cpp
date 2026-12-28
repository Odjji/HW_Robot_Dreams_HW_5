#include "core_test_adapter.h"
#include <QtMath>
#include <QDebug>
#include <cmath>



// Допоміжна функція перетворення enum у рядок для UI
static QString targetTypeToString(TargetType type)
{
    switch (type) {
        case TargetType::PERSONNEL : return "PERSONNEL";
        case TargetType::LOGISTICS : return "LOGISTICS";
        case TargetType::APC       : return "APC";
        case TargetType::TANK      : return "TANK";
        case TargetType::RADAR     : return "RADAR";
        default                    : return "UNKNOW";
    }
}

// Допоміжна функція перетворення рядка у enum
static TargetType stringToTargetType(const QString &typeStr)
{
    if (typeStr == "PERSONNEL") return TargetType::PERSONNEL;
    if (typeStr == "LOGISTICS") return TargetType::LOGISTICS;
    if (typeStr == "APC")       return TargetType::APC;
    if (typeStr == "TANK")      return TargetType::TANK;
    if (typeStr == "RADAR")     return TargetType::RADAR;
    return TargetType::UNKNOW;
}

CoreTestAdapter::CoreTestAdapter(QObject *parent)
    : QObject(parent)
{
}

void CoreTestAdapter::resetCalculationResult()
{
    if(m_hasResult){
        m_hasResult = false;
        m_calculationResult.clear(); // Скидання результату обчислення
        emit hasResultChanged();
        emit resultChanged();
    }
}

void CoreTestAdapter::setErrorMessage(const QString &mesg)
{
    if (m_errorMessage != mesg) {
        m_errorMessage = mesg;
        emit errorMessageChanged();
    }
}

void CoreTestAdapter::setAltitude(double val){
    if (qFuzzyCompare(m_altitude, val))
        return;
    if (val <= 0.0) {
        setErrorMessage("Висота скиду має бути додатнім числом");
        return;
    }
    m_altitude = val;
    setErrorMessage(""); // Очистка повідомлення про помилку при успішному встановленні висоти
    resetCalculationResult();
    emit inputDataChanged();
}

void CoreTestAdapter::setWindX(double val){
    if (qFuzzyCompare(m_windX, val))
        return;
    m_windX = val;
    setErrorMessage(""); // Очистка повідомлення про помилку при успішному встановленні вітру X
    resetCalculationResult();
    emit inputDataChanged();
}
void CoreTestAdapter::setWindY(double val){
    if (qFuzzyCompare(m_windY, val))
        return;
    m_windY = val;
    setErrorMessage(""); // Очистка повідомлення про помилку при успішному встановленні вітру Y
    resetCalculationResult();
    emit inputDataChanged();
}

void CoreTestAdapter::setTrajectoryModel(const QString &model){
    if (m_trajectoryModel == model)
        return;
    m_trajectoryModel = model;
    setErrorMessage(""); // Очистка повідомлення про помилку при успішному встановленні моделі траєкторії
    resetCalculationResult();
    emit inputDataChanged();
}

bool CoreTestAdapter::addTarget(double x, double y, double hp, const QString &typeStr){
    // 1. Валідація міцності (HP)
    if (hp <= 0.0) {
        setErrorMessage("Міцність цілі (HP) має бути додатнім числом");
        return false;
    }

    // 2. Валідація типу цілі
    TargetType type = stringToTargetType(typeStr);
    if (type == TargetType::UNKNOW) {
        setErrorMessage("Невідомий тип цілі" + typeStr);
        return false;
    }

    // 3. Обчислення цінності та створення об'єкта Target з бібліотеки ядра
    double val = get_target_value(typeStr.toStdString());
    Target t (Position_2D{x, y}, hp, type, val);

    m_targets.push_back(t);

    // 4. Очищаємо повідомлення про помилки, скидаємо старий результат і сповіщаємо QML
    setErrorMessage(""); // Очистка повідомлення про помилку при успішному додаванні цілі
    resetCalculationResult();
    emit targetListChanged();
    emit inputDataChanged();
    
    return true;
}

void CoreTestAdapter::clearTargets(){
    m_targets.clear();
    setErrorMessage(""); // Очистка повідомлення про помилку при успішному очищенні списку цілей
    resetCalculationResult();
    emit targetListChanged();
    emit inputDataChanged();
}

QVariantList CoreTestAdapter::targetList() const {
    QVariantList list;
    for (const auto &t : m_targets) {
        QVariantMap map;
        map["x"] = t.getPos().x;
        map["y"] = t.getPos().y;
        map["hp"] = t.getHp();
        map["type"] = targetTypeToString(t.getType());
        map["value"] = t.getValue();
        list.append(map);
    }
    return list;
}


bool CoreTestAdapter::calculate() {

    // Перевірка умови: "Якщо розрахунок неможливий (немає жодної цілі)"
    if (m_targets.empty()) {
        setErrorMessage("Розрахунок неможливий: немає жодної цілі");
        resetCalculationResult();
        return false;
    }

    // 1. Створюємо список боєприпасів (стандартний набір із ДЗ 9/10)
    std::vector<Ammo> ammoList = {
        Ammo("Frag", 60.0, 15.0, 35.0),
        Ammo("HE",   30.0, 50.0, 20.0),
        Ammo("HEAT", 15.0, 100.0, 45.0)
    };

    // 2. Обираємо траєкторію
    Position_2D wind(m_windX, m_windY);
    Sol_Candidate sol;

    if (m_trajectoryModel == "forward") {
        ForwardTrajectory trajectory;
        sol = calculate_best_solution(m_targets, ammoList, wind, m_altitude, trajectory);
    } else {
        HoverTrajectory trajectory;
        sol = calculate_best_solution(m_targets, ammoList, wind, m_altitude, trajectory);
        
    }

    // 3. Формуємо результат для виведення в QML UI та малювання на Canvas
    m_calculationResult.clear();
    m_calculationResult["impactX"] = sol.impact.x;
    m_calculationResult["impactY"] = sol.impact.y;
    m_calculationResult["releaseX"] = sol.release.x;
    m_calculationResult["releaseY"] = sol.release.y;
    m_calculationResult["ammoName"] = QString::fromStdString(sol.ammo_name);
    m_calculationResult["destroyed"] = sol.destroyed;
    m_calculationResult["valueSum"] = sol.value_sum;
    m_calculationResult["price"] = sol.price_ammo;
    m_calculationResult["net"] = sol.max_netto;
    
    // Обираємо радіус ураження для малювання кола на Canvas
    double radius = 0.0;
    for (const auto &a : ammoList) {
        if (a.getNameAmmo() == sol.ammo_name) {
            radius = a.getDefetRad();
            break;
        }
    }
    m_calculationResult["radius"] = radius;

    m_hasResult = true;
    setErrorMessage(""); // Очистка повідомлення про помилку перед обчисленням
    
    emit hasResultChanged();
    emit resultChanged();


    return true;
}

// Геттери
double CoreTestAdapter::altitude() const {
    return m_altitude;
}
double CoreTestAdapter::windX() const {
    return m_windX;
}

double CoreTestAdapter::windY() const {
    return m_windY;
}

QString CoreTestAdapter::trajectoryModel() const {
    return m_trajectoryModel;
}

bool CoreTestAdapter::hasResult() const {
    return m_hasResult;
}

QString CoreTestAdapter::errorMessage() const {
    return m_errorMessage;
}
QVariantMap CoreTestAdapter::calculationResult() const {
    return m_calculationResult;
}



