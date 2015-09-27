#include "ip6tablescommand.h"

#include <QtNetwork/QHostAddress>

Ip6tablesCommand Ip6tablesCommand::commandForTable( const QString &table )
{
    Ip6tablesCommand cmd;
    cmd.setTable( table );
    return cmd;
}

Ip6tablesCommand Ip6tablesCommand::flushCommand( const QString &table )
{
    Ip6tablesCommand cmd = commandForTable( table );
    cmd.addArgument( QStringLiteral( "--flush" ) );
    return cmd;
}

Ip6tablesCommand Ip6tablesCommand::listCommand( const QString &table )
{
    Ip6tablesCommand cmd = commandForTable( table );
    cmd.addArgument( QStringLiteral( "--list" ) );
    return cmd;
}

Ip6tablesCommand Ip6tablesCommand::masqueradeCommand(
    const QString &table, const QString &outInterface )
{
    Ip6tablesCommand cmd = commandForTable( table );
    cmd.addArgument( QStringLiteral( "--append" ) );
    cmd.addArgument( QStringLiteral( "POSTROUTING" ) );
    cmd.addArgument( QStringLiteral( "--out-interface" ) );
    cmd.addArgument( outInterface );
    cmd.addArgument( QStringLiteral( "--jump" ) );
    cmd.addArgument( QStringLiteral( "MASQUERADE" ) );
    return cmd;
}

Ip6tablesCommand Ip6tablesCommand::appendSNATCommand(
    const QString &table,
    const Ip6tablesCommand::Protocol protocol,
    const QHostAddress &destination,
    const QHostAddress &to )
{
    return snatCommand( table, true, protocol, destination, to );
}

Ip6tablesCommand Ip6tablesCommand::deleteSNATCommand(
    const QString &table,
    const Ip6tablesCommand::Protocol protocol,
    const QHostAddress &destination,
    const QHostAddress &to )
{
    return snatCommand( table, false, protocol, destination, to );
}

Ip6tablesCommand::Ip6tablesCommand( const QStringList &arguments )
    : Command( QStringLiteral( "ip6tables" ), arguments )
{
}

Ip6tablesCommand::~Ip6tablesCommand()
{
}

Ip6tablesCommand Ip6tablesCommand::snatCommand(
    const QString &table,
    const bool append,
    const Ip6tablesCommand::Protocol protocol,
    const QHostAddress &destination,
    const QHostAddress &to )
{
    Ip6tablesCommand cmd = commandForTable( table );
    cmd.addArgument( append ? QStringLiteral( "--append" )
                            : QStringLiteral( "--delete" ) );
    cmd.addArgument( QStringLiteral( "POSTROUTING" ) );
    cmd.addArgument( QStringLiteral( "--protocol" ) );
    switch ( protocol ) {
        case TCP:
            cmd.addArgument( QStringLiteral( "tcp" ) );
            break;
        case UDP:
            cmd.addArgument( QStringLiteral( "udp" ) );
            break;
        case UnknownProtocol:
            Q_ASSERT( false );
    }
    // Don't set '--source' here, since the SOCKS proxy is connecting to the
    // destination and not the client itself.
    cmd.addArgument( QStringLiteral( "--destination" ) );
    cmd.addArgument( destination.toString() );
    cmd.addArgument( QStringLiteral( "--jump" ) );
    cmd.addArgument( QStringLiteral( "SNAT" ) );
    cmd.addArgument( QStringLiteral( "--to-source" ) );
    cmd.addArgument( QString( QStringLiteral( "[%1]" ) ).arg( to.toString() ) );
    return cmd;
}

void Ip6tablesCommand::setTable( const QString &table )
{
    addArgument( QStringLiteral( "--table" ) );
    addArgument( table );
}
