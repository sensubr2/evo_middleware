#ifndef DOWNLOAD_PROGRESS_DEFINES_H
#define DOWNLOAD_PROGRESS_DEFINES_H

namespace DownloadProgress
{
    static const int GET_DOWNLOAD_PERCENTAGE_FREQUENCY = 1000;
    static const QString DOWNLOAD_SERVICE_IN_PROGRESS = " in progress.. ";
    static const QString DOWNLOAD_SERVICE_STARTED = " started ";
    static const QString DOWNLOAD_SERVICE_COMPLETED = " completed ";
    static const QString DOWNLOAD_SERVICE_TIMED_OUT = " time out ";
    static const QString DOWNLOAD_SERVICE_FAILED = " failed ";
    static const QString DOWNLOAD_SERVICE_WELCOME_MESSAGE = " Please wait updating system services ";

    typedef enum 
    {
        CRITICAL_SERVICE_DOWNLOAD_SUCCESS,
                            /*!< 0. Download successful */
        CRITICAL_SERVICE_DOWNLOAD_IN_PROGRESS,
                            /*!< 1. Download in progress */
        CRITICAL_SERVICE_DOWNLOAD_TIMEOUT,
                            /*!< 2. Download timed out. */
        CRITICAL_SERVICE_DOWNLOAD_FAILED,
                            /*!< 3. Download failed */
        CRITICAL_SERVICE_DOWNLOAD_NOT_STARTED,
                            /*!< 4. Download not requested */
        CRITICAL_SERVICE_DOWNLOAD_STOPPED,
                            /*!< 5. Stopped download  */
        CRITICAL_SERVICE_DOWNLOAD_UNKNOWN,
                            /*!< 6. Download state Unknown */
        CRITICAL_SERVICE_DOWNLOAD_STARTED,
                            /*!< 7. Download state started . */
        CRITICAL_SERVICE_DOWNLOAD_LASTVALUE  /*!< It's only to validate the user input. */
    }CRITICAL_SERVICE_DOWNLOAD_TAG;

}

#endif

