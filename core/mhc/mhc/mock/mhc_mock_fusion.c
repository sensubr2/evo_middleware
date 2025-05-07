
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>

/* Intermodule includes */
#include "ucos.h"
#include <semaphore.h>
#include <pthread.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "storage_LongLong.h"
#include "memman_api.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"

/* Mock includes */
#include "mhc_mock_sfm.h"

typedef unsigned long XCONNECTION;

typedef enum _MHC_SECTION_COLLECTION_STATUS_
{
    MHC_SECTION_ACQUIRED,
    MHC_SECTION_VERSION_UNCHANGED

}MHC_SECTION_COLLECTION_STATUS;

/*! \brief Xconnection types */
typedef enum
{
    /* Basic xconnection types, to be opened through the PSC */
    XCONNTYPE_LIVE_VIEWING,
    XCONNTYPE_LIVE_PAUSE_RECORD,
    XCONNTYPE_SCHEDULED_RECORD,
    XCONNTYPE_PLAYBACK,
    /* xconnection used to keep tables updated when no other running with
    a frontend involved. opened automatically by the core when it is necessary */
    XCONNTYPE_NULL_CONSUMER,
    /* xconnection opened when application wants to check LNB-Cable-Tuner
    phisical connection with APIStartTuningMonitoring */
    XCONNTYPE_TUNING_MONITORING,
    XCONNTYPE_VOD_PLAYBACK,
    XCONNTYPE_SERVICE_GROUP_DISCOVERY,   /* Service Group Discovery*/
    XCONNTYPE_NETWORK_FILE_PLAYBACK     /* HTTP Streaming Player */
} XCONNTYPE;

typedef enum _XCONNSTATE
{
    XCONN_STATE_START,         /*!< 0. Not to be used by client, It's
                                   only to validate the user input. */
    XCONN_STATE_CREATED,       /*!< 1. Media connection created. */
    XCONN_STATE_OPENED,        /*!< 2. Media connection opened. */
    XCONN_STATE_PREPARED,      /*!< 3. Media connection prepared. */
    XCONN_STATE_RUNNING,       /*!< 4. Media connection enters running state. */
    XCONN_STATE_STOPPED,       /*!< 5. Media connection stopped. */
    XCONN_STATE_FREED,         /*!< 6. Media connection freed. */
    XCONN_STATE_CLOSED,        /*!< 7. Media connection closed. */
    XCONN_STATE_SERVICE_START, /*!< 8. Media connection service start. */
    XCONN_STATE_SERVICE_STOP,  /*!< 9. Media connection service stop.  */
    XCONN_STATE_END            /*!< 10. Not to be used by client, It's
                                    only to validate the user input. */
} XCONNSTATE;

typedef void (*MHC_SECTION_LISTENER)(
                    ULONG  request_handle,
                    MHC_SECTION_COLLECTION_STATUS mhc_section_collection_status,
                    ULONG  user_tag,
                    void*  section_data,
                    USHORT section_length );
typedef void (*MHC_PMT_UPDATE)(
                            XCONNECTION     xconnection,
                            XCONNTYPE       xconn_type,
                            uint16_t        pmt_data_length,
                            uint8_t *       pmt_data,
                            uint8_t         pmt_version );

typedef void (*MHC_XCONN_UPDATE)(
                            XCONNECTION     xconnection,
                            XCONNTYPE       xconn_type,
                            XCONNSTATE      new_state );

typedef struct _MHC_SECTION_ACQUISITION_PARAMS_
{
    MHC_SECTION_LISTENER    mhc_section_listener;
    ULONG                   xconnection;
    ULONG                   user_tag;
    USHORT                  module_id;
    USHORT                  pid;
    UBYTE                   table_id;
    UBYTE                   application_id;
    UBYTE                   version_number;

}MHC_SECTION_ACQUISITION_PARAMS;

typedef struct _MHC_LISTENER_STRUCT_
{
    MHC_SECTION_LISTENER   f_mhc_section_listener;
    ULONG                  request_handle;
    ULONG                  f_user_tag;
}MHC_LISTENER_STRUCT;

/* PMT and xconnection callback functions */
static MHC_PMT_UPDATE   g_pmt_update_callbk = NULL;
static MHC_XCONN_UPDATE g_xconn_update_callbk = NULL;

/******************************************************************************
*  Function Name : MHC_FreeSectionMemory
*****************************************************************************/
/*!
*  \brief        dummy function
*
*  \param[in]
*
*  \return
*
****************************************************************************/

void MHC_FreeSectionMemory(void* section_data)
{
    free(section_data);
}

/******************************************************************************
*  Function Name : MHC_RegisterPMTCallback
*****************************************************************************/
/*!
*  \brief      dummy function
*
*  \param[in]
*
*  \return
*
****************************************************************************/

STATUS MHC_RegisterPMTCallback (
            MHC_PMT_UPDATE mhc_pmt_update )
{
    STATUS  status = OK;

    g_pmt_update_callbk = mhc_pmt_update;

    return (status);
}

/******************************************************************************
*  Function Name : MHC_RegisterXconnCallback
*****************************************************************************/
/*!
*  \brief        dummy function
*
*  \param[in]
*
*  \return
*
****************************************************************************/

STATUS MHC_RegisterXconnCallback (
            MHC_XCONN_UPDATE mhc_xconn_update )
{
    STATUS  status = OK;

    g_xconn_update_callbk = mhc_xconn_update;

    return (status);
}

/******************************************************************************
*  Function Name : MHC_MOCK_PMT_SendUpdate
*****************************************************************************/
/*!
*  \brief      dummy function
*
*  \param[in]
*
*  \return
*
****************************************************************************/

STATUS MHC_MOCK_PMT_SendUpdate(
                ULONG           media_conn,
                ULONG           media_conn_type,
                uint16_t        pmt_data_length,
                uint8_t *       pmt_data,
                uint8_t         pmt_version)
{
    if (g_pmt_update_callbk != NULL)
    {
        g_pmt_update_callbk(
                    media_conn,
                    media_conn_type,
                    pmt_data_length,
                    pmt_data,
                    pmt_version);
        return OK;
    }
    return (NOT_OK);
}

/******************************************************************************
*  Function Name : MHC_MOCK_MC_SendUpdate
*****************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
****************************************************************************/

STATUS MHC_MOCK_MC_SendUpdate (
            ULONG   xconnection,
            ULONG   xconn_type,
            ULONG   new_state )
{
    MHC_MEDIA_CONN_STATE mediaconnstate;

    switch(new_state)
    {
        case XCONN_STATE_CREATED:
        case XCONN_STATE_OPENED:
        case XCONN_STATE_PREPARED:
        case XCONN_STATE_RUNNING:
        case XCONN_STATE_SERVICE_START:
                mediaconnstate = MHC_MEDIA_CONN_STATE_OK;
                break;

        case XCONN_STATE_SERVICE_STOP:
        case XCONN_STATE_STOPPED:
        case XCONN_STATE_FREED:
        case XCONN_STATE_CLOSED:
                mediaconnstate = MHC_MEDIA_CONN_STATE_NOT_OK;
                break;

        /* Incase of error state. */
        default:
                mediaconnstate = MHC_MEDIA_CONN_STATE_START;
                break;
    }

    if (g_xconn_update_callbk != NULL)
    {
        g_xconn_update_callbk(
                    xconnection,
                    xconn_type,
                    mediaconnstate);
        return OK;
    }
    return (NOT_OK);
}

/******************************************************************************
*  Function Name : MHCP_RegisterCallback
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to register the
*                  callback fnuctions with the middleware to get the required
*                  notification.
*                  Currently we have two types of registrations as:
*                  1. PMT notification: This should be used when there is a
*                     new pmt data or pmt update happens for the media
*                     connection.
*                  2. Media connection state: This shall be called when ever
*                     there is a change in the media connection state change.
*
*  \param[in]      register_info - Registeration information as per
*                    "MHC_REGISTER_INFO".
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                      MHC_API_STATUS_OK - Request executed successfully.
*                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            None.
*
*  \post           Given callback shall be registered with the middleware.
*
****************************************************************************/

MHC_API_STATUS MHCP_RegisterCallback (
                    MHC_REGISTER_INFO register_info )
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;

    switch (register_info.type)
    {
        case MHC_CALLBACK_TYPE_PMT_UPDATE:
            if (OK == MHC_RegisterPMTCallback((MHC_PMT_UPDATE)register_info.callback.pmt_update))
            {
                status = MHC_API_STATUS_OK;
            }
            break;

        case MHC_CALLBACK_TYPE_MEDIA_CONNECTION_UPDATE:
            if (OK == MHC_RegisterXconnCallback((MHC_XCONN_UPDATE)register_info.callback.media_connection_update))
            {
                status = MHC_API_STATUS_OK;
            }
            break;

        default:
            break;
    }

    return status;
}

/** @link MHC_MOCK_Init() MHC_MOCK_Init() @endlink */
void MHC_MOCK_Init(void)
{
    /* Initialise SFM mock */
    MHC_MOCK_SFM_THREAD_Init();
}

/** @link MHC_MOCK_Term() MHC_MOCK_Term() @endlink */
void MHC_MOCK_Term(void)
{
    /* Terminate SFM mock */
    MHC_MOCK_SFM_THREAD_Term();
}

