// Instância única.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SingleInstance.h"

#include <QByteArray>
#include <QDataStream>
#include <QLocalSocket>

#include <unistd.h>

namespace SingleInstance {

QString defaultName() { return QStringLiteral("quill-%1").arg(static_cast<unsigned>(getuid())); }

bool sendToRunning(const QString& name, const QStringList& arguments, int timeoutMs) {
    QLocalSocket socket;
    socket.connectToServer(name);
    if (!socket.waitForConnected(timeoutMs)) return false;
    QByteArray payload;
    QDataStream out(&payload, QIODevice::WriteOnly);
    out << arguments;
    socket.write(payload);
    socket.flush();
    if (socket.bytesToWrite() > 0 && !socket.waitForBytesWritten(timeoutMs)) return false;
    socket.disconnectFromServer();  // o que já foi escrito continua legível do outro lado
    return true;
}

Listener::Listener(const QString& name, QObject* parent) : QObject(parent), name_(name) {
    connect(&server_, &QLocalServer::newConnection, this, [this]() {
        while (QLocalSocket* socket = server_.nextPendingConnection()) {
            connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
            connect(socket, &QLocalSocket::readyRead, this, [this, socket]() {
                QDataStream in(socket->readAll());
                QStringList arguments;
                in >> arguments;
                if (in.status() == QDataStream::Ok) emit received(arguments);
                socket->disconnectFromServer();
            });
        }
    });
}

bool Listener::listen() {
    QLocalServer::removeServer(name_);  // sobra de uma execução que terminou sem limpar
    server_.setSocketOptions(QLocalServer::UserAccessOption);
    return server_.listen(name_);
}

}  // namespace SingleInstance
