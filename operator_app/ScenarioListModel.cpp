#include "ScenarioListModel.h"

#include <QHash>
#include <QByteArray>
#include <QVariantMap>
#include <QString>

ScenarioListModel::ScenarioListModel(QObject *parent) 
    : QAbstractListModel(parent) {
}

int ScenarioListModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_scenarios.size());
}

QVariant ScenarioListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(m_scenarios.size())) {
        return QVariant();
    }

    const auto &scen = m_scenarios[index.row()];
    switch (role) {
        case IdRole:
            return scen.id;
        case TrajectoryModelRole:
            return QString::fromStdString(scen.trajectoryModel);
        case AmmoNameRole:
            return QString::fromStdString(scen.ammoName);
        default:
            return QVariant();
    }
}

QHash<int, QByteArray> ScenarioListModel::roleNames() const {
    QHash<int, QByteArray> roles;
    roles[IdRole] = "scenarioId";
    roles[TrajectoryModelRole] = "trajectoryModel";
    roles[AmmoNameRole] = "ammoName";
    return roles;
}

void ScenarioListModel::addScenario(const ScenarioData &scenario) {
    // 1. Сповіщаємо QML про вставку нового рядка на індекс 0
    beginInsertRows(QModelIndex(), 0, 0);
    m_scenarios.insert(m_scenarios.begin(), scenario);
    endInsertRows();

    // 2. Якщо сценаріїв більше 16, вилучаємо найстаріший (останній)
    if (m_scenarios.size() > MAX_SCENARIOS) {
        int lastRow = static_cast<int>(m_scenarios.size()) - 1;
        beginRemoveRows(QModelIndex(), lastRow, lastRow);
        m_scenarios.pop_back();
        endRemoveRows();
    }

    emit countChanged();
}


QVariantMap ScenarioListModel::getScenario(int row) const {
    if (row < 0 || row >= static_cast<int>(m_scenarios.size())) {
        return QVariantMap();
    }

    const ScenarioData &scen = m_scenarios.at(row);
    QVariantMap map;
    map["id"] = scen.id;
    map["trajectoryModel"] = QString::fromStdString(scen.trajectoryModel);
    map["altitude"] = scen.altitude;
    map["windX"] = scen.windX;
    map["windY"] = scen.windY;
    map["dropX"] = scen.dropX;
    map["dropY"] = scen.dropY;
    map["hitX"] = scen.hitX;
    map["hitY"] = scen.hitY;
    map["ammoName"] = QString::fromStdString(scen.ammoName);
    map["destroyedCount"] = scen.destroyedCount;
    map["valueSum"] = scen.valueSum;
    map["price"] = scen.price;
    map["net"] = scen.net;
    map["blastRadius"] = scen.blastRadius;

    QVariantList targetList;
    for (const auto &t : scen.targets) {
        QVariantMap tMap;
        tMap["x"] = t.x;
        tMap["y"] = t.y;
        tMap["hp"] = t.hp;
        tMap["type"] = QString::fromStdString(t.type);
        targetList.append(tMap);
    }
    map["targets"] = targetList;

    return map;
}

