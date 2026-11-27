// Instância única: uma segunda execução entrega os argumentos à janela que já está aberta e sai.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QLocalServer>
#include <QObject>
#include <QString>
#include <QStringList>

namespace SingleInstance {

// Nome do canal desta pessoa (um por usuário do sistema).
QString defaultName();

// Entrega os argumentos à instância que escuta em `name`. Falso se não há nenhuma (ou ela não respondeu).
bool sendToRunning(const QString& name, const QStringList& arguments, int timeoutMs = 500);

// Escuta as entregas das outras execuções.
class Listener : public QObject {
    Q_OBJECT
public:
    explicit Listener(const QString& name, QObject* parent = nullptr);
    bool listen();  // falso se não deu para abrir o canal

signals:
    void received(const QStringList& arguments);

private:
    QString name_;
    QLocalServer server_;
};

}  // namespace SingleInstance
