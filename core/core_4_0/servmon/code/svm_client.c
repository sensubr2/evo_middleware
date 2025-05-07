/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 4.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svm_client_device.c
*  Author              :  Content Streaming
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdinvram.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdiusrio.h"
#include "hdisys.h"
#include "hdiipstr.h"
#ifdef CDI
#include "hdishim_av.h"
#include "shimip.h"
#endif


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidev.h"
#include "apigui.h"
#include "apigfx.h"
#include "apihdtv.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apierror.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apicc.h"
#include "apicontext.h"
#ifdef ENABLE_CONFIG_DOC_SUPPORT    /* ULive01481504 */
#include "apievent.h"
#include "apidbm.h"
#endif
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apirtc.h"


/* Intermodule includes*/
#include "xt_t048.h"
#include "coretask.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "dldevent.h"
#include "dvb.h"
#include "core_cfg.h"
#include "coredbg.h"
#include "strlib.h"
#include "cmi_cmm.h"
#include "netutils.h"
#include "ip_util.h"
#include "power_mgr.h"
#include "dbm_svm.h"

/* Intramodule includes*/
#include "svmar.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "context.h"
#include "svm_remote_device.h"
#include "svm_client.h"

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY)


#define SVM_CLIENT_ID_PREFIX                0x40 /* PRB - TBD */
#define SVM_CLIENT_INDX_TO_ID(__INDX__)     ((__INDX__) + SVM_CLIENT_ID_PREFIX)
#define SVM_CLIENT_ID_TO_INDX(__ID__)       ((__ID__) - SVM_CLIENT_ID_PREFIX)

typedef struct SVM_STREAM_TO_HORIZONTAL_DEVICE_INFO
{
    SVM_REMOTE_DEVICE_ID    remote_device_id;
    char                    content_uri[SVM_CLIENT_CONTENT_URI_MAX_LENGTH];
    ULONG                   drm_session_id;
    void                    *ms_cookie;
}SVM_STREAM_TO_HORIZONTAL_DEVICE_INFO;

typedef struct SVM_STREAM_TO_VERTICAL_DEVICE_INFO
{
     SVM_REMOTE_DEVICE_ID   remote_device_id;
     LONG                   cm_id;
     ULONG                  http_request_identifier;
     ULONG                  drm_session_id;
} SVM_STREAM_TO_VERTICAL_DEVICE_INFO;

typedef struct SVM_CLIENT_INFO
{
    SVM_CLIENT_INFO_TYPE client_info_type; /* */

    union info
    {
        SVM_STREAM_TO_HORIZONTAL_DEVICE_INFO    hor_dev_info;
        SVM_STREAM_TO_VERTICAL_DEVICE_INFO      ver_dev_info;
    } info;
} SVM_CLIENT_INFO;

/* Global and Static Variables */
static SVM_CLIENT_INFO  f_clients_info[SVM_CLIENT_MAX_NUMBER_OF_CLIENTS];

static void ClientInitializeSlot(int client_slot_index);


/*******************************************************************************
 *
 *  Function Name : SVM_ClientGetFreeSlot
 *  Description   : This function gets a client
 *
 *  Parameters     : in - client_info_type, out - client_id
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_ClientGetFreeSlot(SVM_CLIENT_INFO_TYPE client_info_type,
                             ULONG *client_id)
{
    int i;
    STATUS  status = NOT_OK;

    XCGetLock();
    for (i=0; i<SVM_CLIENT_MAX_NUMBER_OF_CLIENTS; i++)
    {
        if (f_clients_info[i].client_info_type == SVM_CLIENT_INFO_TYPE_UNDEF)
        {
            f_clients_info[i].client_info_type = client_info_type;
            *client_id = SVM_CLIENT_INDX_TO_ID(i);
            status = OK;
            break;
        }
    }
    XCFreeLock();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_RemoveRemoteDevice
 *  Description   : This function removes a client from the list
 *
 *
 *
 *  Parameters     : client_dev_id
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_ClientFreeSlot(ULONG client_id)
{
    STATUS  status = NOT_OK;
    int indx;

    indx = SVM_CLIENT_ID_TO_INDX(client_id);

    XCGetLock();

    if ((0<=indx) && (indx<SVM_CLIENT_MAX_NUMBER_OF_CLIENTS))
    {
        ClientInitializeSlot(indx);
        status = OK;
    }

    XCFreeLock();

    return status;
}


/*******************************************************************************
 *
 *  Function Name : SVM_ClientSetInfo
 *  Description   : This function sets the information in client
 *
 *  Parameters     : in - client_id, in - client_params
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_ClientSetInfo(ULONG client_id, SVM_CLIENT_PARAMS *client_params)
{
    STATUS  status = OK;
    int indx;

    if(client_params != NULL)
    {
        indx = SVM_CLIENT_ID_TO_INDX(client_id);

        if ((0<=indx) && (indx<SVM_CLIENT_MAX_NUMBER_OF_CLIENTS))
        {
            switch(client_params->client_params_type)
            {
                case SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID:
                {
                    f_clients_info[indx].info.hor_dev_info.remote_device_id =
                                        client_params->params.remote_device_id;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_CONTENT_URI:
                {
                    strncpy(f_clients_info[indx].info.hor_dev_info.content_uri,
                            client_params->params.content_uri, SVM_CLIENT_CONTENT_URI_MAX_LENGTH);
                    f_clients_info[indx].info.hor_dev_info.content_uri[SVM_CLIENT_CONTENT_URI_MAX_LENGTH - 1 ] = 0;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_DRM_SESSION_ID:
                {
                    f_clients_info[indx].info.hor_dev_info.drm_session_id =
                                        client_params->params.drm_session_id;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_MS_COOKIE:
                {
                    f_clients_info[indx].info.hor_dev_info.ms_cookie =
                                        client_params->params.ms_cookie;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_REMOTE_DEVICE_ID:
                {
                    f_clients_info[indx].info.ver_dev_info.remote_device_id =
                                        client_params->params.remote_device_id;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_CM_ID:
                {
                    f_clients_info[indx].info.ver_dev_info.cm_id =
                                        client_params->params.cm_id;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_HTTP_REQ_IDENTIFIER:
                {
                    f_clients_info[indx].info.ver_dev_info.http_request_identifier =
                                    client_params->params.http_request_identifier;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_DRM_SESSION_ID:
                {
                    f_clients_info[indx].info.ver_dev_info.drm_session_id =
                                        client_params->params.drm_session_id;
                }
                break;

                default:
                    status = NOT_OK;
                    break;

            }
        }
        else
        {
            status = NOT_OK;
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : SVM_ClientGetInfo
 *  Description   : This function returns the client info
 *
 *  Parameters     : client_id, client_params
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_ClientGetInfo(ULONG client_id, SVM_CLIENT_PARAMS *client_params)
{
    STATUS  status = OK;
    int indx = 0;

    if(client_params != NULL)
    {
        indx = SVM_CLIENT_ID_TO_INDX(client_id);

        if ((0<=indx) && (indx<SVM_CLIENT_MAX_NUMBER_OF_CLIENTS))
        {
            switch(client_params->client_params_type)
            {
                case SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID:
                {
                    client_params->params.remote_device_id =
                        f_clients_info[indx].info.hor_dev_info.remote_device_id;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_CONTENT_URI:
                {
                    client_params->params.content_uri =
                        &f_clients_info[indx].info.hor_dev_info.content_uri[0];
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_DRM_SESSION_ID:
                {
                    client_params->params.drm_session_id =
                        f_clients_info[indx].info.hor_dev_info.drm_session_id;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_MS_COOKIE:
                {
                    client_params->params.ms_cookie =
                        f_clients_info[indx].info.hor_dev_info.ms_cookie;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_REMOTE_DEVICE_ID:
                {
                    client_params->params.remote_device_id =
                        f_clients_info[indx].info.ver_dev_info.remote_device_id;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_CM_ID:
                {
                    client_params->params.cm_id =
                        f_clients_info[indx].info.ver_dev_info.cm_id;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_HTTP_REQ_IDENTIFIER:
                {
                    client_params->params.http_request_identifier =
                        f_clients_info[indx].info.ver_dev_info.http_request_identifier;
                }
                break;

                case SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_DRM_SESSION_ID:
                {
                    client_params->params.drm_session_id =
                        f_clients_info[indx].info.ver_dev_info.drm_session_id;
                }
                break;

                default:
                    status = NOT_OK;
                    break;
            }
        }
        else
        {
            status = NOT_OK;
        }
    }

    return status;
}

static void ClientInitializeSlot(int client_slot_index)
{
    memset (&f_clients_info[client_slot_index], 0, sizeof (SVM_CLIENT_INFO));
    f_clients_info[client_slot_index].client_info_type = SVM_CLIENT_INFO_TYPE_UNDEF;
}


/*******************************************************************************
 *
 *  Function Name : SVM_ClientGetIdByRemoteDeviceId
 *  Description   : This function returns the client id by given remote device id
 *
 *  Parameters     : remote_device_id, client_id
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_ClientGetIdByRemoteDeviceId(SVM_REMOTE_DEVICE_ID remote_device_id, ULONG *client_id)
{
    STATUS  status = NOT_OK;
    ULONG indx;

    for(indx = 0; indx < SVM_CLIENT_MAX_NUMBER_OF_CLIENTS; indx++)
    {
    	if(f_clients_info[indx].info.ver_dev_info.remote_device_id == remote_device_id)
    	{
    		*client_id = SVM_CLIENT_INDX_TO_ID(indx);
   		status = OK;
    		break;
    	}
    }

    return status;    	
}

#endif

