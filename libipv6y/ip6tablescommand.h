#ifndef IP6TABLESCOMMAND_H
#define IP6TABLESCOMMAND_H

#include "command.h"

class QHostAddress;

class IPV6YSHARED_EXPORT Ip6tablesCommand : public Command
{
public:
    enum Protocol { UnknownProtocol, TCP, UDP };

    static Ip6tablesCommand commandForTable( const QString &table );

    static Ip6tablesCommand flushCommand( const QString &table );

    static Ip6tablesCommand listCommand( const QString &table );

    static Ip6tablesCommand masqueradeCommand( const QString &table,
                                               const QString &outInterface );

    static Ip6tablesCommand appendSNATCommand( const QString &table,
                                               const Protocol protocol,
                                               const QHostAddress &destination,
                                               const QHostAddress &to );

    static Ip6tablesCommand deleteSNATCommand( const QString &table,
                                               const Protocol protocol,
                                               const QHostAddress &destination,
                                               const QHostAddress &to );

    explicit Ip6tablesCommand( const QStringList &arguments = QStringList() );

    virtual ~Ip6tablesCommand();

protected:
    static Ip6tablesCommand snatCommand( const QString &table,
                                         const bool append,
                                         const Protocol protocol,
                                         const QHostAddress &destination,
                                         const QHostAddress &to );

    void setTable( const QString &table );
};

#endif // IP6TABLESCOMMAND_H
