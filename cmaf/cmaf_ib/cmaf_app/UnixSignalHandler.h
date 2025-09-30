/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef UNIXSIGNALHANDLER_H
#define UNIXSIGNALHANDLER_H

#include <QSocketNotifier>
#include <QCoreApplication>

/**
 * @brief UnixSignalHandler class definition
 * Handle the linux termination signals
 * @class UnixSignalHandler
 */
class UnixSignalHandler : public QObject
{
    Q_OBJECT

  public:
    UnixSignalHandler(QObject *parent = 0);
    ~UnixSignalHandler();

     /**
     * @brief intSignalHandler is called when a unix SIGHINT signal is issued (Ctrl-C)
     * @param int unused
     */
    static void intSignalHandler(int unused);

    /**
     * @brief termSignalHandler is called when a unix SIGTERM signal is issued (kill or killall)
     * @param int unused
     */
    static void termSignalHandler(int unused);

    /**
     * @brief segvSignalHandler is called when a unix SIGSEGV signal is issued after a SIGTERM (kill, killall or reboot)
     * @param int unused
     */
    static void segvSignalHandler(int unused);

   /**
     * @brief setup_unix_signal_handlers is called by app to set up unix termination signal handling
     */
    static int  setup_unix_signal_handlers();

   /**
     * @brief setTermSignalApp is called by app to set up the app reference when a term signal is received
     */
    void setTermSignalApp( QCoreApplication* app);

  public slots:
    // Qt signal handlers.
    void handleSigInt();
    void handleSigTerm();

  private:
    static int sighintFd[2];
    static int sigtermFd[2];
    static int sigsegvFd[2];

    QSocketNotifier *m_snInt;
    QSocketNotifier *m_snTerm;
    QCoreApplication *m_app;
};

#endif // UNIXSIGNALHANDLER_H
