/*
 * Copyright Synamedia, All rights reserved
 */

#include <sys/socket.h>
#include <signal.h>
#include <unistd.h>
#include <QDebug>
#include "UnixSignalHandler.h"
#include "cmaflogger.h"

int UnixSignalHandler::sighintFd[2];
int UnixSignalHandler::sigtermFd[2];
int UnixSignalHandler::sigsegvFd[2];

UnixSignalHandler::UnixSignalHandler(QObject *parent)
        : QObject(parent),m_app(NULL)
{
    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, sighintFd))
       qFatal("Couldn't create HUP socketpair");

    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, sigtermFd))
       qFatal("Couldn't create TERM socketpair");
    m_snInt = new QSocketNotifier(sighintFd[1], QSocketNotifier::Read, this);
    QObject::connect(m_snInt, SIGNAL(activated(int)), this, SLOT(handleSigInt()));
    m_snTerm = new QSocketNotifier(sigtermFd[1], QSocketNotifier::Read, this);
    QObject::connect(m_snTerm, SIGNAL(activated(int)), this, SLOT(handleSigTerm()));
}

UnixSignalHandler::~UnixSignalHandler(){
    QObject::disconnect( m_snInt, SIGNAL(activated(int)), this, SLOT(handleSigInt()));
    QObject::disconnect(m_snTerm, SIGNAL(activated(int)), this, SLOT(handleSigTerm()));

    if (m_snInt)
    {
        delete m_snInt;
        m_snInt = NULL;
    }
    if (m_snTerm)
    {
        delete m_snTerm;
        m_snTerm = NULL;
    }
}

void UnixSignalHandler::intSignalHandler(int)
{
    qDebug()<< "CMAF UnixSignalHandler received SIGINT event, pid " << getpid();
    char a = '1';
    ::write(sighintFd[0], &a, sizeof(a));
}

void UnixSignalHandler::termSignalHandler(int)
{
    qDebug()<< "CMAF UnixSignalHandler received SIGTERM event, pid " << getpid();
    char a = '2';
    ::write(sigtermFd[0], &a, sizeof(a));

#ifdef Q_OS_MAC
    struct sigaction segv = {NULL, 0, 0};
#else
    struct sigaction segv = {NULL, 0, 0, NULL};
#endif

    segv.sa_handler = segvSignalHandler;
    sigemptyset(&segv.sa_mask);
    segv.sa_flags |= SA_RESTART;

    // Set our custom signal handler
    sigaction(SIGSEGV, &segv, 0);
}

void UnixSignalHandler::segvSignalHandler(int sig)
{
    qDebug()<< "CMAF UnixSignalHandler received SIGSEGV event while terminating, aborting pid " << getpid();
    char a = '3';
    ::write(sigsegvFd[0], &a, sizeof(a));

    // Exit the process (without further clean-up)
    // The process is being terminated (i.e., "reboot" was invoked)
    _exit(sig);
}

void UnixSignalHandler::handleSigTerm()
{
    qDebug()<< "CMAF UnixSignalHandler received Qt signal for SIGTERM event";
    m_snTerm->setEnabled(false);
    char tmp;
    ::read(UnixSignalHandler::sigtermFd[1], &tmp, sizeof(tmp));

    if (m_app)
    {
        m_app->exit();
    }

    m_snTerm->setEnabled(true);
}

void UnixSignalHandler::handleSigInt()
{
    qDebug()<< "CMAF UnixSignalHandler received Qt signal for SIGINT event" ;
    m_snInt->setEnabled(false);
    char tmp;
    ::read(sighintFd[1], &tmp, sizeof(tmp));

    if (m_app)
    {
        m_app->exit();
    }

    m_snInt->setEnabled(true);
}

int UnixSignalHandler::setup_unix_signal_handlers()
{
    #ifdef Q_OS_MAC
        struct sigaction hup = {NULL, 0, 0};
        struct sigaction term = {NULL, 0, 0};
    #else
        struct sigaction hup = {NULL, 0, 0, NULL};
        struct sigaction term = {NULL, 0, 0, NULL};
    #endif

    hup.sa_handler = intSignalHandler;
    sigemptyset(&hup.sa_mask);
    hup.sa_flags |= SA_RESTART;

    if (sigaction(SIGINT, &hup, 0) > 0)
       return 1;

    term.sa_handler = termSignalHandler;
    sigemptyset(&term.sa_mask);
    term.sa_flags |= SA_RESTART;

    if (sigaction(SIGTERM, &term, 0) > 0)
       return 2;
    qDebug()<< " UnixSignalHandler::setup_unix_signal_handlers pid = " <<getpid();;
    return 0;
}

void UnixSignalHandler::setTermSignalApp(QCoreApplication* app)
{
    m_app = app;
}

