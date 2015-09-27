#include <libipv6y/bouquet.h>
#include <libipv6y/ip6tablescommand.h>
#include <libipv6y/ipv6yfactory.h>

#include <SocksLib/SocksServer.h>

#include <QtCore/QCoreApplication>
#include <QtNetwork/QNetworkInterface>

#include <unistd.h>
#include <sys/types.h>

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

int main( int argc, char *argv[] )
{
    QCoreApplication app( argc, argv );

    if ( getuid() != 0 && geteuid() != 0 ) {
        qFatal( "You need to be root to run this." );
        return 1;
    }

    const QString table = QStringLiteral( "nat" );
    const QString outInterface = QStringLiteral( "eth0" );

    Ip6tablesCommand flushCmd = Ip6tablesCommand::flushCommand( table );
    if ( !flushCmd.execute() ) {
        qFatal( "Failed to flush table '%s': %s",
                qPrintable( table ),
                qPrintable( flushCmd.errorString() ) );
        return 1;
    } else {
        qDebug( "Flushed table '%s'", qPrintable( table ) );
    }

    Ip6tablesCommand masquerdeCmd =
        Ip6tablesCommand::masqueradeCommand( table, outInterface );
    if ( !masquerdeCmd.execute() ) {
        qFatal(
            "Failed to enable masquerading for interface '%s' in table '%s'",
            qPrintable( outInterface ),
            qPrintable( table ) );
        return 1;
    } else {
        qDebug( "Enabled masquerading for interface '%s' in table '%s'",
                qPrintable( outInterface ),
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
        QStringList ipArgs;
        ipArgs << QStringLiteral( "address" ) << QStringLiteral( "add" )
               << addr.toString() << QStringLiteral( "dev" ) << outInterface;
        Command cmd( QStringLiteral( "ip" ), ipArgs );
        if ( !cmd.execute() ) {
            qWarning( "Failed to add address '%s' to interface '%s'",
                      qPrintable( addr.toString() ),
                      qPrintable( outInterface ) );
            i--;
            continue;
        }
        qDebug() << "Added address" << addr << "to interface" << outInterface;

        bouquet.addAddress( addr );
    }

    if ( bouquet.isEmpty() ) {
        qFatal( "Failed to initialize bouquet." );
        return 1;
    }

    IPv6yFactory factory( &bouquet );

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
