#ifndef DOWNLOAD_PROGRESS_APP_H
#define DOWNLOAD_PROGRESS_APP_H

#include <QObject>
#include <QString>
#include <QTimer>
#include "cmaf/UserInterface.h"
#include "DownloadProgressView.h"
#include "sdlm_service_interface.h"
#include <map>

class DownloadProgressApp: public cmaf::UserInterface
{
        Q_OBJECT

private:
        ComCiscoVssSDLM_ServiceInterface *m_interface;
        QTimer *m_DownloadTimer;
        DownloadProgressView * m_DownloadProgressView;

private slots:
    /*******************************************************************************
    *  Function Name : notifyDownloadStatusChangedSlot
    ******************************************************************************/
    /*!
    *  \brief      This API is a signal from SDLM for changed state for a package
    *  \param[out]  signal will come with the status for a package ID
    ******************************************************************************/
        void notifyDownloadStatusChangedSlot(const QString &packageId, int status);

public:
         DownloadProgressApp();
        ~DownloadProgressApp();

        /**
         * @brief UserInterface declaration
            Overloaded functions
         */
         cmaf::View* buildView();
        Q_INVOKABLE void onCreate();
        Q_INVOKABLE void onStart();
        Q_INVOKABLE void onStop();
        Q_INVOKABLE void onDestroy();
        void parsePackageInfo(const QString &packageInfo, QString &packageId, qint8 &downloadPercent);

public slots:
    /*******************************************************************************
    *  Function Name : getDownloadProgressSlot
    ******************************************************************************/
    /*!
    *  \brief      This API is a slot for timer which is called every second
    *              to get the download information from SDLM
    *  \return     json string containing package ID and download percentage.
    ******************************************************************************/
    void getDownloadProgressSlot();

};
#endif

