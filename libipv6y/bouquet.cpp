#include "bouquet.h"

Bouquet::Bouquet()
{
}

Bouquet::~Bouquet()
{
}

bool Bouquet::addAddress( const QHostAddress &address )
{
    if ( address.isNull() )
        return false;
    if ( address.isLoopback() )
        return false;
    if ( address.protocol() != QAbstractSocket::IPv6Protocol)
        return false;
    if ( contains( address ) )
        return false;
    m_addresses.insert( address );
    Q_ASSERT( contains( address ) );
    return true;
}

bool Bouquet::contains( const QHostAddress &address ) const
{
    return m_addresses.contains( address );
}

bool Bouquet::isEmpty() const
{
    return m_addresses.isEmpty();
}

int Bouquet::size() const
{
    return m_addresses.size();
}

QHostAddress Bouquet::takeAddress()
{
    if ( isEmpty() )
        return QHostAddress();
    const QHostAddress address =
        m_addresses.values().takeAt( qrand() % size() );
    m_addresses.remove( address );
    Q_ASSERT( !contains( address ) );
    return address;
}
