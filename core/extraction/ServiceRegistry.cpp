#include "ServiceRegistry.h"

ServiceRegistry::ServiceRegistry(QObject* parent)
    : QObject(parent)
{
}

void ServiceRegistry::registerService(ServiceInterface* service)
{
    if (!service) {
        return;
    }

    m_services.insert(service->serviceId(), service);
}

void ServiceRegistry::unregisterService(const QString& serviceId)
{
    m_services.remove(serviceId);
}

bool ServiceRegistry::contains(const QString& serviceId) const
{
    return m_services.contains(serviceId);
}

ServiceInterface* ServiceRegistry::service(const QString& serviceId) const
{
    return m_services.value(serviceId, nullptr);
}

QStringList ServiceRegistry::serviceIds() const
{
    return m_services.keys();
}
