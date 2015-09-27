#include "ipv6y.h"

#include "bouquet.h"
#include "ip6tablescommand.h"

IPv6y::IPv6y( Bouquet *bouquet,
              const QHostAddress &clientAddress,
              const quint16 clientPort,
              QObject *parent )
    : ConnectionFilter( clientAddress, clientPort, parent ),
      m_bouquet( bouquet ),
      m_undoCommand( nullptr )
{
    Q_ASSERT( bouquet );
}

IPv6y::~IPv6y()
{
    if ( m_undoCommand ) {
        if ( !m_undoCommand->execute() ) {
            qWarning( "Failed to revert rule: %s",
                      qPrintable( m_undoCommand->errorString() ) );
        }
        delete m_undoCommand;
    }
}

bool IPv6y::isConnectionToAddressAllowed( const QHostAddress &address,
                                          const quint16 port )
{
    Q_UNUSED( port );

    const QString table = QStringLiteral( "nat" );

    if ( m_bouquet->isEmpty() ) {
        qWarning( "Bouquet is empty." );
        return false;
    }

    // Disable non IPv6 traffic to avoid privacy leaks
    if ( address.protocol() != QAbstractSocket::IPv6Protocol )
        return false;

    // TODO: Handle ports, ie.
    // ip6tables [...] --jump SNAT --to-source [dead::beaf]:port # single port
    // ip6tablse [...] --jump SNAT --to-source [dead::beaf]:port1-port2 # range

    QHostAddress targetAddress = m_bouquet->takeAddress();

    // FIXME: The protocol is not stored yet...
    Ip6tablesCommand::Protocol protocol = Ip6tablesCommand::TCP;

    Command addRule = Ip6tablesCommand::appendSNATCommand( table,
                                                           protocol,
                                                           address,
                                                           targetAddress );
    Ip6tablesCommand deleteRule = Ip6tablesCommand::deleteSNATCommand(
        table, protocol, address, targetAddress );

    if ( !addRule.execute() ) {
        qWarning( "Failed to add rule to table '%s': %s",
                  qPrintable( table ),
                  qPrintable( addRule.errorString() ) );
    }

    m_undoCommand = new Ip6tablesCommand( deleteRule );
    return true;
}

bool IPv6y::isConnectionToDomainAllowed( const QString &domain,
                                         const quint16 port )
{
    Q_UNUSED( domain );
    Q_UNUSED( port );

    // There is no need to do anything here since isConnectionToAddressAllowed()
    // will be called after the domain got resolved.
    return true;
}
