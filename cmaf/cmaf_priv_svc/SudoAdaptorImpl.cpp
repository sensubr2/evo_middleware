/*
 * Copyright Synamedia, All rights reserved
 */

#include <QJsonDocument>
#include <QJsonObject>
#include <QVariant>
#include <QDebug>
#include "privsvc.h"
#include "SudoAdaptorImpl.h"

SudoAdaptorImpl::SudoAdaptorImpl(QObject *parent) : QObject(parent)
{

}

QString SudoAdaptorImpl::exec_cmd(const QString &cmd)
{
    QJsonDocument doc;
    QJsonObject jsObj;
    bool gracefulExit = false;

    QProcess *process = new QProcess(this);

    process->start(cmd);
    gracefulExit = process->waitForFinished(EXEC_TIMEOUT_MS);

    if (gracefulExit)
    {
        /* process greacefully exited, no errors */
        jsObj.insert("Error", QJsonValue::fromVariant(false));
    }
    else
    {
        /* process abnormally exited, read errorString */
        jsObj.insert("Error", QJsonValue::fromVariant(true));
        jsObj.insert("ErrorString", QJsonValue::fromVariant(process->errorString()));
    }

    jsObj.insert("Command", QJsonValue::fromVariant(cmd));
    jsObj.insert("ExitCode", QJsonValue::fromVariant(process->exitCode()));
    jsObj.insert("Output", QJsonValue::fromVariant(process->readAll()));

    doc.setObject(jsObj);

    process->deleteLater();
    QString js = doc.toJson(QJsonDocument::Compact);
#ifdef _DEBUG
    qDebug("%s", doc.toJson(QJsonDocument::Indented).data());
#endif
    return js;
}
