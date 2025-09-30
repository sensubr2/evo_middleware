/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MDM
*  Task/Module Name    :Configuration
*  File Name           :mdm_mdxcim_interface.c
*  Author              :Shruthi GM
*  Originated          :6/12/2011
*
*  Description         :Image Engine
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

    /* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "apiofs.h"
#include "dbengine_api.h"
#include "systemutil_xml.h"

/* MDM API Includes */
#include "apimdm.h"

/* External includes */
/*lint -e760 */
#include "deviceman.h"
#include "content_util.h"
#include "sam.h"
/*lint +e760 */


/* Intermodule includes */

#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_mda_interface.h"
#include "mdm_log.h"
#include "mdm_storage.h"
#include "mdm_utils.h"
#include "mdm_mda_http.h"
#include "mdm_chl_cm_client.h"
#include "mdm_client_interface.h"
#include "mdm_tnl_cm_client.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/******************* Static Function Prototypes *******************/
typedef struct _TEMP_ASSET_PROP_TYPE_
{
    API_MDM_ASSET_PROP_TYPE    asset_prop_type;
}TEMP_ASSET_PROP_TYPE;

/******************************************************************************
 *  Function Name : MDM_MDXCIM_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief            This function process call respective property Message
 *                    handler as per the asset property type.
 *
 *  \param[in]      event - Message event.
 *  \param[in]      payload - Payload of the event. This is variable length
 *                  parameter size should be specified by payload_size parameter.
 *  \param[in]      payload_size - Size of the payload in bytes.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDXCIM_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload,
                            uint32_t    payload_size)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_OK;
    uint32_t        client_type = 0U;
    API_MDM_RETRIEVAL_SOURCE    retrieval_src = API_MDM_RETRIEVAL_SOURCE_UNDEF;
    uint32_t        cm_event = 0U;
    bool            event_processed = false;

    MDM_DECLARE_FUNCTION("MDM_MDXCIM_ProcessMsg");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == event_payload)
        {
            MDM_LOG_FATAL(("event_payload is NULL, event=0x%X, payload_size=0x%X",
                                    event, payload_size));
            status = MDM_INT_STATUS_NOT_OK;
            break;
        }    
        client_type = MDM_GET_CLIENT_TYPE_FROM_EVENT(event);

        MDM_LOG_INFO1(("client type:%u event:0x%X", client_type, event));
        switch(client_type)
        {
            case MDM_DBE_CLIENT_TYPE_TNL:
                MDM_TNL_ProcessMsg(
                                    event,
                                    event_payload);
                event_processed = true;
            break;

            case MDM_DBE_CLIENT_TYPE_CHL:
                MDM_CHL_ProcessMsg(event, event_payload);
                event_processed = true;
            break;

            default:
            break;
        }

        if(!event_processed)
        {
            cm_event = MDM_GET_EVENT(event);

            MDM_LOG_INFO1(("cm_event:0x%X", cm_event));

            switch(cm_event)
            {
                case MDM_INT_EV_TOC_ACQUIRED:
                case MDM_INT_EV_TOC_RETRY_ERROR:
                case MDM_INT_EV_FILE_DOWNLOAD_SUCCESS:
                case MDM_INT_EV_FILE_DOWNLOAD_FAILED:
                case MDM_INT_EV_PARTIAL_RECORDS_DELETED:
                case MDM_INT_EV_ALL_RECORDS_DELETED:
                case MDM_INT_EV_SOURCE_ACTIVE_STATUS:
                case MDM_INT_EV_FILE_ACQUIRED:
                case MDM_INT_EV_ALARM:
                case MDM_INT_EV_MEDIA_CHUNK_ACQUIRED:
                case MDM_INT_EV_TOC_FILE_ACQUIRED:
                case MDM_INT_EV_RESCUE_TIMER:
                case MDM_INT_EV_HEADER_DATA_ACQUIRED:
                {
                    MDM_CM_ProcessMsg(event, event_payload);
                    event_processed = true;
                }
                break;

                default:
                    break;
            }
        }

        if(!event_processed)
        {
            retrieval_src = (API_MDM_RETRIEVAL_SOURCE)MDM_GET_SRC_TYPE(event);

            MDM_LOG_INFO1(("retrieval_src:%u event:0x%X", retrieval_src, event));

            switch(retrieval_src)
            {
                case API_MDM_RETRIEVAL_SOURCE_CMDC:
                case API_MDM_RETRIEVAL_SOURCE_HTTP:
                {
                    status = MDM_MDA_ProcessMsg(
                                                retrieval_src,
                                                event,
                                                event_payload,
                                                payload_size);
                     event_processed = true;
                }
                break;

                default:
                break;
            }
        }
        
        if(!event_processed)
        {
            if (MDM_GET_STORAGE_TYPE(event))
            {
                MDM_SE_ProcessMsg(event,event_payload,payload_size);
            }
        }

        if(!event_processed)
        {
            cm_event = MDM_GET_EVENT(event);
            MDM_LOG_INFO1(("cm_event:0x%X", cm_event));

            switch(cm_event)
            {
                case MDM_INT_EV_RMDIR_ON_BOOTUP:
                {
                    MDM_CLIENT_Common_DeleteDirectory(event_payload);
                    event_processed = true;
                }
                break;

                case MDM_INT_EV_RMDIR_BOOTUP_DELETION_STATUS:
                {
                    MDM_CLIENT_Common_RemoveStorageClient();
                    event_processed = true;
                }
                break;

                default:
                    break;
            }
        }

    }while(false);

    MDM_LOG_FN_EXIT(status);
    return(status);
}


