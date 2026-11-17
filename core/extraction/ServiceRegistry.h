#pragma once

#include <QHash>
#include <QObject>

#include "services/ServiceInterface.h"

class ServiceRegistry : public QObject
{
    Q_OBJECT

public:
    explicit ServiceRegistry(QObject* parent = nullptr);

    void registerService(ServiceInterface* service);
    void unregisterService(const QString& serviceId);
    bool contains(const QString& serviceId) const;
    ServiceInterface* service(const QString& serviceId) const;
    QStringList serviceIds() const;

private:
    QHash<QString, ServiceInterface*> m_services;
};
