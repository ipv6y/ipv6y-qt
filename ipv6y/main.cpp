#include <libipv6y/bouquet.h>
#include <libipv6y/ip6tablescommandfactory.h>
#include <libipv6y/ipv6yfactory.h>

#include <SocksLib/SocksServer.h>

#include <QtCore/QCommandLineParser>
#include <QtCore/QCoreApplication>
#include <QtNetwork/QNetworkInterface>

#include <unistd.h>
#include <sys/types.h>

enum OS { UnsupportedOS, Linux, OSX };

static OS thisOS()
{
#ifdef Q_OS_LINUX
    return Linux;
#elif defined( Q_OS_OSX )
    return OSX;
#else
#error Unsupported OS
    return UnsupportedOS;
#endif
}

static QHostAddress randomIPv6Address()
{
    const QList<QNetworkInterface> &interfaces =
        QNetworkInterface::allInterfaces();
    foreach ( const QNetworkInterface &interface, interfaces ) {
        const QList<QNetworkAddressEntry> addresses =
            interface.addressEntries();
        foreach ( const QNetworkAddressEntry &address, addresses ) {
            const QHostAddress &ipAddress = address.ip();
            if ( !ipAddress.isNull() && !ipAddress.isLoopback() &&
                 ipAddress.scopeId().isEmpty() &&
                 ( ipAddress.protocol() == QAbstractSocket::IPv6Protocol ) ) {
                QIPv6Address ipv6 = ipAddress.toIPv6Address();
                ipv6.c[ 14 ] = ( quint8 )( qrand() );
                ipv6.c[ 15 ] = ( quint8 )( qrand() );
                return QHostAddress( ipv6 );
            }
        }
    }
    return QHostAddress();
}

static QString defaultInterface( const OS os = thisOS() )
{
    switch ( os ) {
        case Linux:
            return QStringLiteral( "eth0" );
        case OSX:
            return QStringLiteral( "en0" );
        case UnsupportedOS:
            Q_ASSERT( false );
    }
}

static Command addIPv6AddressCommand( const QString &interface,
                                      const QHostAddress &addr,
                                      const OS os = thisOS() )
{
    Q_ASSERT( !addr.isNull() );
    switch ( os ) {
        case Linux: {
            // Requires root privileges
            Command cmd( QStringLiteral( "ip" ) );
            cmd.addArgument( QStringLiteral( "address" ) );
            cmd.addArgument( QStringLiteral( "add" ) );
            cmd.addArgument( addr.toString() );
            cmd.addArgument( QStringLiteral( "dev" ) );
            cmd.addArgument( interface );
            return cmd;
        }
        case OSX: {
            // Requires root privileges
            // I'm not sure if this works well, since it looks like OS X
            // deprecates additional interfaces and uses the most recently
            // added. Consider it experimental.
            Command cmd( QStringLiteral( "ifconfig" ) );
            cmd.addArgument( interface );
            cmd.addArgument( QStringLiteral( "inet6" ) );
            cmd.addArgument( addr.toString() );
            cmd.addArgument( QStringLiteral( "alias" ) );
            return cmd;
        }
        case UnsupportedOS:
            Q_ASSERT( false );
    }
}

int main( int argc, char *argv[] )
{
    QCoreApplication app( argc, argv );

    app.setApplicationName( QStringLiteral( "ipv6y" ) );
    app.setApplicationVersion( QStringLiteral( "1.0.0" ) );
    app.setOrganizationName( QStringLiteral( "Universit\u00E4t Hamburg" ) );
    app.setOrganizationDomain(
        QStringLiteral( "de.uni-hamburg.informatik.svs" ) );

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption sshOpt(
        QStringLiteral( "ssh" ),
        QCoreApplication::translate(
            "main",
            "Execute routing commands on remote machine. If not set the local "
            "machine is used. The used machine needs to be Linux with Kernel "
            "3.7 or later and configured for IPv6 SNAT. See README for "
            "details. Password authentication is not supported, use public key "
            "authentication instead." ),
        QCoreApplication::translate( "main", "user@host" ) );
    parser.addOption( sshOpt );

    QCommandLineOption clientInterfaceOpt(
        QStringLiteral( "client-interface" ),
        QCoreApplication::translate(
            "main", "The interface of the client. (Default: %1)" )
            .arg( defaultInterface() ),
        QCoreApplication::translate( "main", "interface" ) );
    clientInterfaceOpt.setDefaultValue( defaultInterface() );
    parser.addOption( clientInterfaceOpt );

    QCommandLineOption routerInterfaceOpt(
        QStringLiteral( "router-interface" ),
        QCoreApplication::translate( "main",
                                     "The network interface where the "
                                     "masquerading is applied. If SSH is used, "
                                     "this will be the outgoing interface of "
                                     "the remote host. (Default: %1)" )
            .arg( defaultInterface( Linux ) ),
        QCoreApplication::translate( "main", "interface" ) );
    routerInterfaceOpt.setDefaultValue( defaultInterface( Linux ) );
    parser.addOption( routerInterfaceOpt );

    parser.process( app );

    const bool withSsh = parser.isSet( sshOpt );
    QString sshUser;
    QString sshHost;
    if ( withSsh ) {
        const QStringList sshArgument =
            parser.value( sshOpt )
                .split( QStringLiteral( "@" ), QString::SkipEmptyParts );

        if ( sshArgument.count() != 2 ) {
            qFatal( "Invalid ssh argument, please use the format: user@host" );
            return 1;
        }

        sshUser = sshArgument[ 0 ];
        sshHost = sshArgument[ 1 ];
    }

    if ( getuid() != 0 && geteuid() != 0 ) {
        qFatal( "You need to be root to run this." );
        return 1;
    }

    const QString table = QStringLiteral( "nat" );
    const QString clientInterface = parser.value( clientInterfaceOpt );
    const QString routerInterface = parser.value( routerInterfaceOpt );

    Ip6tablesCommandFactory commandFactory( table, sshUser, sshHost );

    Command flushCmd = commandFactory.getFlushCommand();
    if ( !flushCmd.execute() ) {
        qFatal( "Failed to flush table '%s': %s",
                qPrintable( table ),
                qPrintable( flushCmd.errorString() ) );
        return 1;
    } else {
        qDebug( "Flushed table '%s'", qPrintable( table ) );
    }

    Command masquerdeCmd =
        commandFactory.getMasqueradeCommand( routerInterface );
    if ( !masquerdeCmd.execute() ) {
        qFatal(
            "Failed to enable masquerading for interface '%s' in table '%s'",
            qPrintable( routerInterface ),
            qPrintable( table ) );
        return 1;
    } else {
        qDebug( "Enabled masquerading for interface '%s' in table '%s'",
                qPrintable( routerInterface ),
                qPrintable( table ) );
    }

    Bouquet bouquet;

    // FIXME: Initialize bouquet from different source.
    // Until we have a real source, lets just take an address of one of our
    // network interfaces and change the last byte randomly.
    for ( int i = 0; i < 10; ++i ) {
        const QHostAddress addr = randomIPv6Address();

        // We need to add the address to the interface, else we will not receive
        // traffic that is send back from the real server (not the SOCKS server)
        // See: http://www.netfilter.org/documentation/HOWTO/NAT-HOWTO-9.html
        Command cmd = addIPv6AddressCommand( clientInterface, addr );
        if ( !cmd.execute() ) {
            qWarning( "Failed to add address '%s' to interface '%s'",
                      qPrintable( addr.toString() ),
                      qPrintable( clientInterface ) );
            i--;
            continue;
        }
        qDebug() << "Added address" << addr << "to interface"
                 << clientInterface;

        bouquet.addAddress( addr );
    }

    if ( bouquet.isEmpty() ) {
        qFatal( "Failed to initialize bouquet." );
        return 1;
    }

    IPv6yFactory factory( &commandFactory, &bouquet );

    SocksServer server;
    server.setConnectionFilterFactory( &factory );

    server.start();

    if ( !server.isStarted() ) {
        qWarning() << QObject::tr(
            "Failed to start server, maybe the port is in use?. Shutting "
            "down." );
        app.exit( 1 );
    }

    return app.exec();
}
