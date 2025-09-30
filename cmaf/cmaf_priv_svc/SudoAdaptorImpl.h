/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef SUDOADAPTOR_H
#define SUDOADAPTOR_H

#include <QObject>
#include <QProcess>

class SudoAdaptorImpl : public QObject
{
    Q_OBJECT
public:
    explicit SudoAdaptorImpl(QObject *parent = 0);

public slots:
    QString exec_cmd(const QString &cmd);
};

#endif // SUDOADAPTOR_H
