#pragma once

#include <QAbstractListModel>
#include <QVariantMap>
#include <vector>
#include "ScenarioData.h"

class ScenarioListModel : public QAbstractListModel {
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum ScenarioRoles {
        IdRole = Qt::UserRole + 1,
        TrajectoryModelRole,
        AmmoNameRole
    };

    explicit ScenarioListModel(QObject *parent = nullptr);

    int count() const { return static_cast<int>(m_scenarios.size()); }

    // Перевизначені методи QAbstractListModel:
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Метод додавання нового сценарію (макс 16)
    void addScenario(const ScenarioData &scenario);

    // Метод для QML: отримати повний сценарій за індексом рядка для відображення на Canvas
    Q_INVOKABLE QVariantMap getScenario(int row) const;

signals:
    void countChanged();

private:
    static constexpr size_t MAX_SCENARIOS = 16;
    std::vector<ScenarioData> m_scenarios;
};

