#pragma once
#include <QObject>
#include <QVector>
#include "Instance.h"

class InstanceManager : public QObject {
    Q_OBJECT
public:
    explicit InstanceManager(QObject *parent = nullptr);

    const QVector<Instance> &instances() const { return m_instances; }
    Instance *find(const QString &id);

    Instance &create(const QString &name, const QString &mcVersion, ModLoader loader,
                      const QString &loaderVersion = QString());
    void remove(const QString &id);
    void save();
    void touchLastPlayed(const QString &id);

signals:
    void instancesChanged();

private:
    void load();
    QVector<Instance> m_instances;
};
