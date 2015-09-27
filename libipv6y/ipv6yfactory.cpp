#include "ipv6yfactory.h"

#include "ipv6y.h"

IPv6yFactory::IPv6yFactory( Bouquet *bouquet, QObject *parent )
    : ConnectionFilterFactory( parent ), m_bouquet( bouquet )
{
}

IPv6yFactory::~IPv6yFactory()
{
}

ConnectionFilter *IPv6yFactory::newConnectionFilter(
    const QHostAddress &address, const quint16 port ) const
{
    return new IPv6y( m_bouquet, address, port );
}
