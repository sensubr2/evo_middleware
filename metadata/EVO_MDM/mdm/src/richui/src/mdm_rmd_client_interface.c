/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : MDM - RMD Client APIs
*  File Name            : mdm_rmd_client_interface.c
*  Author               : Mahind PG
*  Originated           : 29/01/13
*
*  Description          : This file will have all the interface MDM implementation
*                         for Rich MetaData.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"
#include "dbengine_api.h"

/* MDM API Includes */
#include "apitype.h"
#include "apiofs.h"
#include "apimdm.h"

/* MDM External Includes */
#include "content_util.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_rmd_client_internal.h"
#include "mdm_utils.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*===========================================================================*/
/*========================== Extern Variable =================================*/
/*===========================================================================*/

/* store request info given by APP during configure  */
extern MDM_RMD_REQUEST_INFO*            g_mdm_request_info;

/* MetaData Handle request structure */
extern MDM_CLIENT_METADATA_SET_INFO*    g_mdm_metadata_set_info;

/* Response Info Structure */
extern MDM_RMD_RESPONSE_INFO *          g_mdm_response_info;


/*===========================================================================*/
/*========================== Static Function =================================*/
/*===========================================================================*/


/*===========================================================================*/
/*========================== Functions Definitions ==========================*/
/*===========================================================================*/


/*****************************************************************************
 *  Function Name : MDM_RMD_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          Action handler for RMD events. This api will call
 *                  corresponding function based on given  received message event
 *
 *  \param[in]      event           - message event value.
 *  \param[in]      event_payload   - event payload.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

MDM_INT_STATUS MDM_RMD_ProcessMsg(
                                uint32_t    event,
                                void *      event_payload,
                                uint32_t    payload_size)
{
    uint32_t         mdm_event = 0;
    MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_RMD_ProcessMsg");
    MDM_LOG_FN_ENTRY();


    if(NULL == event_payload)
    {
        MDM_LOG_FATAL(("event_payload is NULL, event=0x%X, payload_size=0x%X",
                                event, payload_size));
        mdm_status = MDM_INT_STATUS_NOT_OK;        
    }    
    else
    {
        mdm_event = MDM_GET_EVENT(event);
        
        MDM_LOG_INFO1(("mdm_event:0x%x",mdm_event));
        
        switch (mdm_event)
        {
            case MDM_INT_EV_METADATA_CANCEL_REQUEST:             
                  mdm_status = MDM_RMD_CancelRequest(
                                    ((MDM_PL_EV_METADATA_CANCEL_REQUEST*)event_payload)->request_handle);    
            break;
            
            case MDM_INT_EV_METADATA_DESTROY_REQUEST:
                  mdm_status = MDM_RMD_DestroyRequest(
                                    ((MDM_PL_EV_METADATA_DESTROY_REQUEST*)event_payload)->request_handle);

            break;

              case MDM_INT_EV_METADATA_DESTROY_RESPONSE:
                  mdm_status = MDM_RMD_ClearResponse(
                                    ((MDM_PL_EV_METADATA_DESTROY_RESPONSE*)event_payload)->response_handle);
            break;


            case MDM_INT_EV_METADATA_SELF_DESTROY_RESPONSE:
                 mdm_status = MDM_MDA_DestroyResponse(((MDM_PL_EV_METADATA_SELF_DESTROY_RESPONE*)event_payload)->source,
                                                      ((MDM_PL_EV_METADATA_SELF_DESTROY_RESPONE*)event_payload)->response_handle);
                 
            break;
            default: break;
        }
    }
    return mdm_status;
}


/*****************************************************************************
 *  Function Name : MDM_RMD_CreateDatasetHandle
 *****************************************************************************/
 /*!
 *  \brief          This function creates the Dummy DataSet Handle for the
 *                  Applcation.
 *                  While create DataSet Request, MDM doesn't know about
 *                  the Retrieval Type. So, MDM gives the Address of the
 *                  metadata_set_info's metadata_handle.
 *                  MDM will knows the proper Retrieval type in Configaring
 *                  Filter Parameters after parsing the Content_id.
 *
 *  \param[in]        num_of_items                 -  Number Of Items in the Metadata List
 *  \param[in]        p_metadata_list              -  List Of Defined Properties
 *  \param[in]        num_strings                  -  Num Of strings
 *  \param[in]        p_metadata_property_name     -  String Property OR any new property
 *  \param[out]       p_metadata_handle            -  Handle To the Metadata Set Created
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_CreateDatasetHandle(
                        uint32_t                     num_of_items,
                        API_MDM_METADATA_PROPERTIES  *p_metadata_list,
                        uint32_t                     num_strings,
                        uint8_t                      **p_metadata_property_name,
                        API_MDM_MetadataSet_Handle   *p_metadata_handle)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CLIENT_METADATA_SET_INFO * new_metadata_set_info = NULL;
    uint32_t                    metadata_index, property_index, arr_index, temp_metadeat_index;

    MDM_DECLARE_FUNCTION("MDM_RMD_CreateDatasetHandle");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    p_metadata_property_name = p_metadata_property_name;
    num_strings              = num_strings;

    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    do
    {
        /*
         * Allocate a Memory for New MetaData Info Structure
         */
        mdm_status = MDM_CTRL_AllocateMemory(
                        sizeof(MDM_CLIENT_METADATA_SET_INFO),
                        (void **) &new_metadata_set_info);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Allocate memory for metadata_set_info"));
            break;
        }

        /* Memset the Structure */
        memset(new_metadata_set_info, 0, sizeof(MDM_CLIENT_METADATA_SET_INFO));

        new_metadata_set_info->num_of_metadata_properties = num_of_items;
        new_metadata_set_info->next                       = NULL;
        new_metadata_set_info->metadata_handle[0]         = API_MDM_INVALID_HANDLE;
        new_metadata_set_info->mdm_ret_src                = API_MDM_RETRIEVAL_SOURCE_UNDEF;

        /* Store metadata properties */
        for(metadata_index = 0; metadata_index < num_of_items; metadata_index++)
        {
            property_index = arr_index = 0U;

            /* Check for MetaData Index */
            if(p_metadata_list[metadata_index] < (API_MDM_METADATA_PROPERTIES)MDM_MRDVR_OFFSET)
            {
                arr_index = (uint32_t)((int32_t)(p_metadata_list[metadata_index])/MDM_BITS_IN_UINT);
                property_index = (uint32_t)((int32_t)(p_metadata_list[metadata_index])%MDM_BITS_IN_UINT);

                new_metadata_set_info->metadata_property_list[arr_index] |= 1 << property_index;
            }
            else
            {
                temp_metadeat_index = (uint32_t)((int32_t)p_metadata_list[metadata_index] -
                                            (int32_t)MDM_MRDVR_OFFSET);

                arr_index = (uint32_t)((int32_t)(temp_metadeat_index)/MDM_BITS_IN_UINT);
                property_index = (uint32_t)((int32_t)(temp_metadeat_index)%MDM_BITS_IN_UINT);

                new_metadata_set_info->metadata_property_list[arr_index + MDM_MRDVR_ARRAY_INDEX_OFFSET] |=
                                        1 << property_index;
            }
        }

        /*lint -save -e545 */
        *p_metadata_handle =
                (API_MDM_MetadataSet_Handle)&new_metadata_set_info->metadata_handle;
        /*lint -restore*/

        /*
         * Add the New MetaData Info Structure in the
         * Head of the Main Node
         */
        /*lint -save -e740 */
        mdm_status = MDM_Utils_AddNode(
                                (MDM_NODE **)&g_mdm_metadata_set_info,
                                (MDM_NODE *)new_metadata_set_info);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Add metadata_set_info"));
            break;
        }
        /*lint -restore*/

    } while(false);

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_RMD_DestroyMetadataSet
 *****************************************************************************/
 /*!
 *  \brief            This function destroys the set of metadata created by MDM
 *
 *  \param[in]        metadata_handle  -  Handle To the Metadata Set
 *                                        that has to be destroyed
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_DestroyMetadataSet(API_MDM_MetadataSet_Handle metadata_handle)
{
    MDM_INT_STATUS                  mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO*           request_info;
    MDM_CLIENT_METADATA_SET_INFO*   metadata_set_info = NULL;
    uint32_t                        max_requests = 0;
    uint32_t                        pool_index;

    MDM_DECLARE_FUNCTION("MDM_RMD_DestroyMetadataSet");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    MDM_RMD_GetMaxRequest(&max_requests);

    request_info    = g_mdm_request_info;

    do
    {
       /*
        * Some times After Creation of MetaData Handle, Client can call
        * Destroy before doing Configuration. So, Below loop may not find
        * the MetaData handle into the Request Info Structure
        */
        for(pool_index = 0; pool_index < max_requests; pool_index++)
        {
           if((NULL != request_info->metadata_set_info) &&
              (metadata_handle == (API_MDM_MetadataSet_Handle)&request_info->metadata_set_info->metadata_handle[0]))
           {
                request_info->metadata_set_info = NULL;
           }
           request_info++;
        }

        /* Find the MetaData Info Node by given metadata_handle */
        mdm_status = MDM_RMD_GetMetaDataSetInfoStruct(
                      metadata_handle,
                      &metadata_set_info);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get MetaDataReqInfoStruct"));
            break;
        }

        /* Destroy the MetaData Handle for CMDC */
        if(API_MDM_RETRIEVAL_SOURCE_CMDC == metadata_set_info->mdm_ret_src)
        {

            mdm_status = MDM_CM_DestroyMetadataSet(
                            metadata_set_info->metadata_handle[0],
                            metadata_set_info->mdm_ret_src);
        }

        /*
         * Remove MetaData Info Structure from the Main Node
         *//*lint -save -e740 */
        mdm_status = MDM_Utils_RemoveNode(
                                (MDM_NODE **)&g_mdm_metadata_set_info,
                                (MDM_NODE *)metadata_set_info);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Remove metadata_set_info"));
            break;
        }
        /*lint -restore */

    } while(false);

   (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

   MDM_LOG_FN_EXIT(mdm_status);

   return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_RMD_CreateRequestHandle
 *****************************************************************************/
 /*!
 *  \brief          This function creates the Dummy Request Handle for the
 *                  Applcation.
 *                  While create Request Request, MDM doesn't know about
 *                  the Retrieval Type. So, MDM gives the Address of the
 *                  request_info's request_info.
 *                  MDM will knows the proper Retrieval type in Configuring
 *                  Filter Parameters after parsing the Content_id.
 *
 *  \param[out]        p_request_handle  -  Request Handle To the Metadata Set
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_CreateRequestHandle(API_MDM_Request_Handle *p_request_handle)
{
    static uint32_t             mdm_unique_request_handle  = MDM_RMD_UNIQUE_HANDLE_COUNT_MIN_VALUE;
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO*       request_info;
    uint32_t                    max_requests = 0;
    uint32_t                    pool_index;

    MDM_DECLARE_FUNCTION("MDM_RMD_CreateRequestHandle");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    MDM_RMD_GetMaxRequest(&max_requests);

    request_info = g_mdm_request_info;

   /* Get valid handle entry point */
    for(pool_index = 0; pool_index < max_requests; pool_index++)
    {
        MDM_LOG_INFO1(("mdm_rmd_request_handle 0x%X", request_info->mdm_rmd_request_handle));

        if(!(MDM_IS_FLAG_SET(request_info->config_flag, MDM_MDA_FLAG_REQUEST_IN_USE)))
        {
            /* Create CM Session for RMD */
            mdm_status = MDM_CM_CreateSession(
                                    MDM_CM_CLIENT_TYPE_METADATA,
                                    MDM_CM_SESSION_TYPE_METADATA,
                                    &request_info->cm_session_handle);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("MDM_CM_CreateSession Failed for pool_index: 0x%X",
                                    pool_index));
                break;
            }

            /* Create Unique Request Handle */
            request_info->mdm_rmd_request_handle =
                            MDM_RMD_CREATE_REQ_HANDLE(
                                        pool_index,
                                        mdm_unique_request_handle);

            /* Increment unique number to next level */
            MDM_RMD_GET_NEXT_UNIQUE_REQ_HANDLE (mdm_unique_request_handle);

            /* return Unique Request Handle to the MDM Client */
            *p_request_handle = request_info->mdm_rmd_request_handle;

            /* Set the config_flag with REQUEST_IN_USE . In should be after creating
             * session with CM. Because some time CM session will not be there as because
             * there may be delay of calling APIMdmFreeResponse from application. In this
             * case we should not create request handle as well */
            MDM_SET_FLAG(request_info->config_flag, MDM_MDA_FLAG_REQUEST_IN_USE);

            request_info->client_src_handle = API_MDM_INVALID_HANDLE;

            MDM_LOG_INFO1(("Unique request handle 0x%X", request_info->mdm_rmd_request_handle));

            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
        request_info++;
    }

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_RMD_DestroyRequest
 *****************************************************************************/
 /*!
 *  \brief            This fuction destroys the acquisition request that is
 *                    already placed.
 *
 *  \param[in]       request_handle  -  Request Handle that is already created
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_DestroyRequest(API_MDM_Request_Handle request_handle)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO*       request_info;
    MDM_RMD_RESPONSE_INFO*      response_info = NULL;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t                    client_src_handle = 0;
#else
    uint32_t                    client_src_handle = 0;
#endif /* ENABLE_LP64_SUPPORT */
    bool                        is_response_available= false;

    MDM_DECLARE_FUNCTION("MDM_RMD_DestroyRequest");
    MDM_LOG_FN_ENTRY();
    MDM_LOG_PARAMS(("destroy request_handle:0x%x",request_handle));

    do
    {
        /* Lock the Request Info Mutex */
        (void)MDM_CTRL_LockRMDRequestInfoMutex();
       
        mdm_status = MDM_RMD_VerifyRequestHandle(request_handle);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Verify Request Handle Failed"));
            break;
        }

        /* Get the request_info slot */
        request_info = g_mdm_request_info + MDM_RMD_GET_ARRAY_INDEX(request_handle);

        if(API_MDM_RETRIEVAL_SOURCE_CMDC == request_info->mdm_ret_src)
        {
            MDM_CMDC_ASSET_INFO *asset_info_ptr = NULL;

            /*If the callback has received, the CMDC request has to be destroyed*/
            if(request_info->client_src_handle == API_MDM_INVALID_HANDLE)
            {
                mdm_status = MDM_MDA_CMDC_RetrieveDataPtrForSessionHandle(request_info->cm_session_handle, &asset_info_ptr);

                if(mdm_status != MDM_INT_STATUS_SLOT_ALREADY_EXISTS)
                {
                   MDM_LOG_ERROR(("Invalid Session Handle[)0x%x] request_handle[0x%x] mdm_status[0x%x]", request_info->cm_session_handle, request_handle, mdm_status)); 
                }
            }
            else
            {
#ifdef ENABLE_LP64_SUPPORT
                asset_info_ptr = (MDM_CMDC_ASSET_INFO *)request_info->client_src_handle;
#else
                asset_info_ptr = request_info->client_src_handle;
#endif /* ENABLE_LP64_SUPPORT */
            }
        
            MDM_LOG_INFO1(("cm_session_handle[0x%x] asset_info_ptr[%p]", request_info->cm_session_handle, asset_info_ptr));


            /* Destroy the Metadata */
            mdm_status = MDM_CM_ClearMetadata(
                            request_info->cm_session_handle,
                            asset_info_ptr,
                            MDM_MDA_DESTROY_TYPE_REQUEST);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("MDM_CM_ClearMetadata Failed"));
                /* Should not break, need to Reset Request Info Slot */
            }
        }
        else if(API_MDM_RETRIEVAL_SOURCE_MRDVR == request_info->mdm_ret_src)
        {
            /* release the lock because of the below scenerio
             * MDM took the RMD mutex and going to destory the NAVIGATOR session. In this case,
             * NAVIGATOR task doing self sync message posting and that message is there in mail box(as second message).
             * Already some Response message is there in NAVIGATOR mail box and it is giving callback to MDM.
             * In this case, NAVIGATOR is waiting for RMD mutex and which is already taken by MDM before calling NAV destory
             * and this is leading deadlock. so, we are releasing the RMD mutex */
            (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

            /* Navigator need user_tag to destroy the Request */
#ifdef ENABLE_LP64_SUPPORT
            client_src_handle = (uintptr_t)request_info->req_info.mrdvr_req_info->nav_usr_tag;
#else
            client_src_handle = (uint32_t)request_info->req_info.mrdvr_req_info->nav_usr_tag;
#endif /* ENABLE_LP64_SUPPORT */

            /* Destroy the Metadata */
            mdm_status = MDM_CM_ClearMetadata(
                            request_info->cm_session_handle,
                            client_src_handle,
                            MDM_MDA_DESTROY_TYPE_REQUEST);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("MDM_CM_ClearMetadata Failed"));
                /* Should not break, need to Reset Request Info Slot */
            }

            /* Lock the Request Info Mutex */
            (void)MDM_CTRL_LockRMDRequestInfoMutex();
        }
        /*
         * If client destroying the request_handle before doing configuration request
         * Need to reset the request_info struct
         */
        else if((API_MDM_RETRIEVAL_SOURCE_UNDEF == request_info->mdm_ret_src) ||
                (API_MDM_RETRIEVAL_SOURCE_PCDB == request_info->mdm_ret_src))
        {
            mdm_status = MDM_INT_STATUS_OK;
        }
        else
        {
            /* nop */
        }

        /*
         * If already Response got Cleared then Free the cm_metadata_params &
         * CMDC Parameters required for requesting MetaData
         */
        response_info = MDM_RMD_GetResponseInfoFromRequestHandle(
                                            request_handle,
                                            &is_response_available);
       if(NULL == response_info)
       {
           MDM_LOG_INFO1(("Reponse is Already Freed or Not available "));

           /* Free CMDC Memory stored in the Cache Manager */
           MDM_RMD_FreeCM_CMDCMemory(
                   request_info->mdm_ret_src,
                   request_info->cmdc_req_params);

           request_info->cmdc_req_params = NULL;

           /* Destroy CM Session for RMD */
           mdm_status = MDM_CM_DestroySession(request_info->cm_session_handle);
           if(MDM_INT_STATUS_OK != mdm_status)
           {
               MDM_LOG_FATAL(("MDM_CM_DestroySession Failed for session_handle: 0x%X",
                                   request_info->cm_session_handle));
           }
       }
       else
        {
            /* Check whether response already given to EPGE */
            if(!is_response_available)
            {
                /* Free CMDC Memory stored in the Cache Manager */
                if(request_info->cmdc_req_params != NULL)
                {
                    MDM_RMD_FreeCM_CMDCMemory(
                            request_info->mdm_ret_src,
                            request_info->cmdc_req_params);

                    request_info->cmdc_req_params = NULL;
                }

                /* Destroy CM Session for RMD */
                mdm_status = MDM_CM_DestroySession(request_info->cm_session_handle);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_FATAL(("MDM_CM_DestroySession Failed for session_handle: 0x%X",
                                        request_info->cm_session_handle));
                }
                MDM_RMD_RemoveResponseHandle(response_info);
            }         
        }

       /* Reset Request Info Slot */
       MDM_RMD_ResetRequestInfoSlot(request_info);

    } while(false);

    /* release the Mutex lock */
    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_RMD_ConfigureRequest
 *****************************************************************************/
 /*!
 *  \brief            This is to store request cofigure Parameter to
 *                    MDM MDA Structure to reuse it after API configure Perform
 *                    request.
 *
 *                    This function Copy Client Config Parameters into the
 *                    Local request_info structure, so that
 *                    in ConfigureFilterParams() these values used to
 *                    resume the ConfigRequest call.
 *
 *                    Also, need to Set the source type to
 *                    API_MDM_RETRIEVAL_SOURCE_UNDEF so that, if client
 *                    request to destroy the Metadata or Reqest handle, before
 *                    ConfigureFilterParams() no need to call any retrival
 *                    source function.
 *
 *  \param[in]        request_handle   -   request handle
 *  \param[in]        *p_config_params    - configuration parameters
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_ConfigureRequest(
                        API_MDM_Request_Handle              request_handle,
                        API_MDM_REQUEST_CONFIG_PARAMS_INFO  *p_config_params)
{
    MDM_INT_STATUS                      mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO*               request_info;
    MDM_CLIENT_METADATA_SET_INFO *      meta_req_info = NULL;
    API_MDM_REQUEST_CONFIG_PARAMS *     req_config_param = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_ConfigureRequest");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    /*
     * Copy the address to the local variables for better Optimisation of code
     */
    req_config_param    = &p_config_params->config_details.config_params;

    do
    {
        mdm_status = MDM_RMD_VerifyRequestHandle(request_handle);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Verify Request Handle Failed"));
            break;
        }

        /* Get the request_info slot */
        request_info = g_mdm_request_info + MDM_RMD_GET_ARRAY_INDEX(request_handle);

        mdm_status = MDM_RMD_GetMetaDataSetInfoStruct(
                      req_config_param->metadata_handle,
                      &meta_req_info);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get MetaDataReqInfoStruct"));
            break;
        }

        MDM_LOG_INFO1(("Metadata Handle 0x%X 0x%X Request handle 0x%X 0x%X",
            req_config_param->metadata_handle,
            meta_req_info->metadata_handle,
            request_handle,
            request_info->mdm_rmd_request_handle));

        /*
         *Store request cofigure Parameter to MDM MDA Structure to reuse it
         * after API configure Perform Request
         */

        MDM_LOG_INFO1(("Store request cofigure Parameter"));

        /*
         * Set the config_flag with CHANGE_CONFIG_PARAM so that in config Filter Param
         * Need to Configure
         */
        MDM_SET_FLAG(request_info->config_flag, MDM_MDA_FLAG_CHANGE_CONFIG_PARAM);

        /*
         * Copy Client Config Parameters into the Local request_info structure, so that
         * in PerformRequest() these values used to resume the ConfigRequest call
         */

        request_info->metadata_set_info = meta_req_info;
        request_info->mdm_ret_type      = req_config_param->retrieval_type;
        request_info->p_dataset_id      = req_config_param->p_dataset_id;
        request_info->mdm_calback       = req_config_param->res_callback;
        request_info->user_tag          = req_config_param->user_tag;

        /* All is Well */
        mdm_status = MDM_INT_STATUS_OK;

    } while (false);

   (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

   MDM_LOG_FN_EXIT(mdm_status);
   return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_RMD_ConfigureFilterParams
 *****************************************************************************/
 /*!
 *  \brief          This function Parse the p_filter_params to get the
 *                  Retrieval Type.
 *                  This functio Check for Retrive type from the
 *                  Content ID Filter Type & Read Content ID System Locator
 *                  & get the URL.
 *                  If URL appended with mrdvr:// then Retrieval Type is MRDVR
 *                  or else its CMDC.
 *                  If MRDVR, need to store UDN and Object ID
 *                  into MRDVR Request Info Strcture.
 *
 *                  In this function, if retrieval source type found as CMDC,
 *                  all CMDC call will be resumes, which are blocked while creating
 *                  RequestHandle, MetaDataHandle & ConfigureRequest.
 *                  If Retrieval source type is MRDVR, stores Discovery_handle,
 *                  UDN and Object ID into MRDVR Request Info Strcture.
 *                  Actual Browse functionality happens in Perform Request.
 *
 *  \param[in]       request_handle    -  Request Handle To the Metadata Set that
 *                                      is already created
 *  \param[in]       num_filters       -  number of filters to be configured
 *  \param[in]       p_filter_params   -  filter parameters for configuration
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_ConfigureFilterParams(
                            API_MDM_Request_Handle       request_handle,
                            uint32_t                     num_filters,
                            API_MDM_FILTER_CONFIG_PARAMS *p_filter_params)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO*       request_info = NULL;
    uint32_t                    filter_index = 0;
    uint8_t                     temp_lang[SYSTEMLANG_BYTES_IN_ISO639_CODE + 1] = {0};
    bool                        b_content_identifier = false;

    MDM_DECLARE_FUNCTION("MDM_RMD_ConfigureFilterParams");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    do
    {
        mdm_status = MDM_RMD_VerifyRequestHandle(request_handle);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Verify Request Handle Failed"));
            break;
        }

        /* Get the request_info slot */
        request_info = g_mdm_request_info + MDM_RMD_GET_ARRAY_INDEX(request_handle);

        MDM_LOG_INFO1(("Request handle 0x%X 0x%X",
                request_handle, request_info->mdm_rmd_request_handle));

        if(NULL == request_info->metadata_set_info)
        {
            MDM_LOG_ERROR(("metadata_set_info is NULL"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Free the Internal memory if its recofiguration of Request */
        MDM_RMD_FreeReconfigureMemory(request_info);

        /* Check for Retrive type from the Content ID Filter Type */
        for(filter_index = 0;
            filter_index < num_filters;
            filter_index++)
        {
            /* Check for Content ID Filter type to get Retrival Source type */
            if(API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER == p_filter_params[filter_index].filter_type)
            {
                /* Parse Content ID System Locator */
                mdm_status = MDM_RMD_ParseContentIdentifier(
                                            (uint8_t *)p_filter_params[filter_index].config_info.p_config_value,
                                            request_info);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("Parse Content Identifier Failed"));
                    break;
                }

                b_content_identifier = true;
            }

            /*
             * If retrival source type is CMDC, no need to check for
             * Language filter type. Also, for Filter Type OFFER_ID, CLASSIFICAION ID
             * PARENTALRATING, CLASSIFICATION_KEY, VERSION, CATALOGUE_ID, REGION_ID & CA_SYSTEMID
             * Application wont pass Content_id .
             * TBD: Currently of for MRDVR OFFER_ID wont come as a Individual Filter, but in
             *      Future it will come, NEED TO HANDLE
             */
            else if ((!b_content_identifier) &&
               ((API_MDM_FILTER_TYPE_OFFER_ID == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_CLASSIFICATION_ID == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_PARENTALRATING == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_CLASSIFICATION_KEY == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_VERSION == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_CATALOGUE_ID == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_REGION_ID == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_CA_SYSTEMID == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_STRING == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_FIELD == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_PREFIX == p_filter_params[filter_index].filter_type) ||
               (API_MDM_FILTER_TYPE_CLASSIFICATION_TYPE == p_filter_params[filter_index].filter_type)))
            {
                /*
                 * For Filter Type OFFER_ID, CLASSIFICAION ID, PARENTALRATING,
                 * CLASSIFICATION_KEY, VERSION, CATALOGUE_ID, REGION_ID & CA_SYSTEMID,
                 * need to set default Source type as CMDC.
                 */
                request_info->mdm_ret_src = API_MDM_RETRIEVAL_SOURCE_CMDC;
            }
            /*
             * If retrival source type is MRDVR, parse the System Language String.
             */
            else if(API_MDM_FILTER_TYPE_LANGUAGE == p_filter_params[filter_index].filter_type)
            {
                /* Prase System Language String */
                mdm_status = MDM_RMD_ParseSystemLangString(
                                *(SYSTEMLANG_ISO639 *)p_filter_params[filter_index].config_info.p_config_value,
                                (uint8_t *)temp_lang);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("Parse System Language String Failed"));
                    break;
                }
            }
        }

        /*
         * Fill the mdm_ret_src in the metadata_set_info, so that, if destroy
         * request call before Destroy MetaData Handle, need to handle the
         * respective agents
         */
        request_info->metadata_set_info->mdm_ret_src = request_info->mdm_ret_src;

        /* If retrival source type is MRDVR, copy the temp_lang into the mrdvr_req_info */
        if(API_MDM_RETRIEVAL_SOURCE_MRDVR == request_info->mdm_ret_src)
        {
            strncpy(
                (char *)request_info->req_info.mrdvr_req_info->language,
                (const char *)temp_lang,
                (SYSTEMLANG_BYTES_IN_ISO639_CODE + 1));

            MDM_LOG_INFO1(("MRDVR language: '%s'",request_info->req_info.mrdvr_req_info->language));
        }

    } while(false);

    /* Copy the Filter parameters in to request Info structure */
    if((MDM_INT_STATUS_OK == mdm_status) && (NULL != request_info))
    {
        /*
         * Set the config_flag with CHANGE_FILTER_PARAM so that in config Filter Param
         * Need to Configure again
         */
        MDM_SET_FLAG(request_info->config_flag, MDM_MDA_FLAG_CHANGE_FILTER_PARAM);

        /* Allocate memory for Filter Config Structure */
        mdm_status = MDM_CTRL_AllocateMemory(
                        (sizeof(API_MDM_FILTER_CONFIG_PARAMS) * num_filters),
                        (void **)&request_info->filter_sort_params.p_filter_params);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to allocate Memory for Filter Structure"));
        }
        else
        {
            /* Copy Filter params into Request info Structure */
            request_info->filter_sort_params.num_filters = num_filters;

            memcpy(request_info->filter_sort_params.p_filter_params,
                   p_filter_params,
                   (sizeof(API_MDM_FILTER_CONFIG_PARAMS) * num_filters));
        }
    }

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

//TOBE DONE

/******************************************************************************
 *  Function Name : MDM_RMD_ConfigureSortParams
 *****************************************************************************/
 /*!
 *  \brief            This function is used to configure the sort params to request
 *                    that is to be placed for each metadata handle/ dataset id
 *                    for the specified request handle .
 *                    An already created request handle can be re-configured with
 *                    new sotr params, if required..
 *
 *  \param[in]        request_handle   -  Request handle
 *  \param[in]        num_filters      -  number of filters to be configured
 *  \param[in]        p_sort_params    -  Sort configuration parameters
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_ConfigureSortParams(
                        API_MDM_Request_Handle       request_handle,
                        uint32_t                     num_sort_params,
                        API_MDM_SORT_CONFIG_PARAMS   *p_sort_params)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO*       request_info;

    MDM_DECLARE_FUNCTION("MDM_RMD_ConfigureSortParams");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    mdm_status = MDM_RMD_VerifyRequestHandle(request_handle);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Verify Request Handle Failed"));
    }
    else
    {
        /* Get the request_info slot */
        request_info = g_mdm_request_info + MDM_RMD_GET_ARRAY_INDEX(request_handle);

        MDM_LOG_INFO1(("Request handle 0x%X 0x%X",
            request_handle,request_info->mdm_rmd_request_handle));

        if(API_MDM_RETRIEVAL_SOURCE_CMDC == request_info->mdm_ret_src)
        {
            /* Copy the Sort parameters in to request Info structure */

            /*
             * Free already allocated memory if present due to Continuous
             * Configure Sort Request
             */
            if(NULL != request_info->filter_sort_params.p_sort_params)
            {
                MDM_CTRL_FreeMemory(request_info->filter_sort_params.p_sort_params);
                request_info->filter_sort_params.p_sort_params = NULL;
            }

            /* Allocate memory for Sort Structure */
            mdm_status = MDM_CTRL_AllocateMemory(
                            (sizeof(API_MDM_SORT_CONFIG_PARAMS) * num_sort_params),
                            (void **)&request_info->filter_sort_params.p_sort_params);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to allocate Memory for Filter Structure"));
            }
            else
            {
                /* Copy Sort params into Request info Structure */
                request_info->filter_sort_params.num_sort_params = num_sort_params;

                memcpy(request_info->filter_sort_params.p_sort_params,
                       p_sort_params,
                       (sizeof(API_MDM_SORT_CONFIG_PARAMS) * num_sort_params));

                /*
                 * Set the config_flag with CHANGE_SORT_PARAM so that in config Sort Param
                 * Need to Configure again
                 */
                MDM_SET_FLAG(request_info->config_flag, MDM_MDA_FLAG_CHANGE_SORT_PARAM);

            }
        }
        else if((API_MDM_RETRIEVAL_SOURCE_MRDVR == request_info->mdm_ret_src) ||
                (API_MDM_RETRIEVAL_SOURCE_PCDB == request_info->mdm_ret_src))
        {
            MDM_LOG_ERROR(("MRDVR/PCDB Sort is Not Supported"));
        }
        else
        {
            MDM_LOG_ERROR(("Invalid Retrieval Source Type."));
        }
    }

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}



/*****************************************************************************
 *  Function Name : MDM_RMD_PerformRequest
 *****************************************************************************/
 /*!
 *  \brief            This fucntion is used to data acquisition for the data set
 *                    created and configured to the server.
 *
 *  \param[in]       request_handle  -  Request Handle To the Metadata Set that
 *                                      is already created
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_PerformRequest(API_MDM_Request_Handle request_handle)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO*   request_info;
    MDM_RMD_RESPONSE_INFO*  response_info = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_PerformRequest");
    MDM_LOG_FN_ENTRY();

    do
    {
        mdm_status = MDM_RMD_VerifyRequestHandle(request_handle);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Verify Request Handle Failed"));
            break;
        }

        /* Get the request_info slot */
        request_info = g_mdm_request_info + MDM_RMD_GET_ARRAY_INDEX(request_handle);

        /* Allocate memory for Response Info Structure */
        mdm_status = MDM_CTRL_AllocateMemory(
                        sizeof(MDM_RMD_RESPONSE_INFO),
                        (void **)&response_info);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to allocate Memory for response_info"));
            break;
        }

        /* Memset the Allocated memory */
        memset(response_info, 0, sizeof(MDM_RMD_RESPONSE_INFO));

        /* Add Data into Response info */
        MDM_RMD_AddDataInResponseInfo(
                                   request_info,
                                   response_info);

        MDM_LOG_INFO1(("Request handle 0x%X 0x%X",
            request_handle,
            request_info->mdm_rmd_request_handle));

        if((API_MDM_RETRIEVAL_SOURCE_CMDC == request_info->mdm_ret_src) ||
         (API_MDM_RETRIEVAL_SOURCE_MRDVR == request_info->mdm_ret_src) ||
         (API_MDM_RETRIEVAL_SOURCE_PCDB == request_info->mdm_ret_src))
        {
            mdm_status = MDM_RMD_CreateMetadataParamsForRMD(request_info);
        }
        else
        {
            MDM_LOG_ERROR(("Source type not supported. src_type: 0x%X",
                request_info->mdm_ret_src));
        }

    } while(false);

    if(MDM_INT_STATUS_OK != mdm_status)
    {
        /*
         * Add the New Response Info Structure in the
         * Head of the Main Node
         *//*lint -save -e740 */

        /* Lock the Request Info Mutex */
        (void)MDM_CTRL_LockRMDRequestInfoMutex();

        (void)MDM_Utils_RemoveNode(
            (MDM_NODE **)&g_mdm_response_info,
            (MDM_NODE *)response_info);

        /*lint -restore*/

        (void)MDM_CTRL_UnlockRMDRequestInfoMutex();
    }


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_RMD_CancelRequest
 *****************************************************************************/
 /*!
 *  \brief        This function cancels the data acquisition initiated already.
 *
 *  \param[in]       request_handle  -  Request Handle that is already created
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_CancelRequest(API_MDM_Request_Handle request_handle)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO*   request_info;
    MDM_RMD_RESPONSE_INFO * mdm_response_info;
    bool                    is_response_available = false;

    MDM_DECLARE_FUNCTION("MDM_RMD_CancelRequest");
    MDM_LOG_FN_ENTRY();

    /* Lock the Request Info Mutex */
    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    /* To avoid the PCLint Warning */
    is_response_available = is_response_available;

    mdm_status = MDM_RMD_VerifyRequestHandle(request_handle);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Verify Request Handle Failed"));
    }
    else
    {
        /* Get the request_info slot */
        request_info = g_mdm_request_info + MDM_RMD_GET_ARRAY_INDEX(request_handle);

        if(API_MDM_RETRIEVAL_SOURCE_CMDC == request_info->mdm_ret_src)
        {
            mdm_status = MDM_CM_CancelMetadata(request_info->cm_session_handle);

            if(MDM_INT_STATUS_OK == mdm_status)
            {
                 mdm_response_info = MDM_RMD_GetResponseInfoFromRequestHandle(
                                                     request_handle,
                                                     &is_response_available);
                if(NULL == mdm_response_info)
                {
                    MDM_LOG_ERROR(("SUSPECIOUS: Response Info not Found "));
                    mdm_status  = MDM_INT_STATUS_NOT_OK;
                }
                else if (!is_response_available)
                {
                    /* TBD: Need to Implement same for MRDVR case. Currently Navigator
                     * has not provided the API for Cancel & Destroy Request */
                    /* Remove the Response Handle from Response Info Structure */
                    MDM_RMD_RemoveResponseHandle(mdm_response_info);
                }
            }
        }
        else if((API_MDM_RETRIEVAL_SOURCE_UNDEF == request_info->mdm_ret_src) ||
                (API_MDM_RETRIEVAL_SOURCE_MRDVR == request_info->mdm_ret_src) ||
                (API_MDM_RETRIEVAL_SOURCE_PCDB == request_info->mdm_ret_src))
        {
            mdm_status  = MDM_INT_STATUS_OK;
        }
    }
    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

   MDM_LOG_FN_EXIT(mdm_status);
   return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_RMD_GetNumberOfPropertyObjects
 *****************************************************************************/
 /*!
 *  \brief          This funtion can be used to get the Number of properties
 *                  for the given generic_handle.
 *
 *  \param[in]       generic_handle      -  handle to get the info
 *  \param[in]       metadat_retrieval_type - Metadata retrieval type
 *  \param[in]       metadata_prop_type  -  Metadata property
 *  \param[out]      p_num_objects       -  Num of objects for "metadata_prop_type"
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS  MDM_RMD_GetNumberOfPropertyObjects(
                  API_MDM_Object_Handle         generic_handle,
                  API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                  API_MDM_METADATA_PROPERTIES   metadata_prop_type,
                  uint32_t                      *p_num_objects)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO *      mdm_request_info = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_GetNumberOfPropertyObjects");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    /* Get Request info by using Response Handle */
    mdm_status = MDM_RMD_GetRequestResponseInfoFromResponseHandle(
                                        &generic_handle,
                                        &mdm_request_info,
                                        NULL,
                                        MDM_RMD_RETRIEVAL_MODE_REQ_INFO);
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        if((API_MDM_RETRIEVAL_SOURCE_CMDC == mdm_request_info->mdm_ret_src) ||
           (API_MDM_RETRIEVAL_SOURCE_MRDVR == mdm_request_info->mdm_ret_src) ||
           (API_MDM_RETRIEVAL_SOURCE_PCDB == mdm_request_info->mdm_ret_src))
        {
            mdm_status = MDM_RMD_RequestNumberOfPropertyObject(
                                                generic_handle,
                                                mdm_request_info,
                                                metadata_retrieval_type,
                                                metadata_prop_type,
                                                p_num_objects);
            if(MDM_INT_STATUS_OK == mdm_status)
            {
               MDM_LOG_INFO1(("Number of objects for handle 0x%X is 0x%X",
                                             generic_handle,*p_num_objects));
            }
        }
        else
        {
            MDM_LOG_ERROR(("Invalid mdm_ret_src 0x%X",
                                  mdm_request_info->mdm_ret_src));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_RMD_GetDataSetSubHandles
 *****************************************************************************/
 /*!
 *  \brief          This function get the number of dataset handles related to
 *                  given Parent handle for metadata_sub_property property.
 *
 *  \param[in]       parent_handle           -  Parent handle
 *  \param[in]       metadata_sub_property   -  Sub Metadata property
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in]       metadata_retrieval_type -  Retrieval Type
 *  \param[in/out]   *p_num_handle_requested -  total handles required
 *  \param[out]      p_metadata_sub_handle   -  metadata_sub_handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_GetDataSetSubHandles(
                    API_MDM_Object_Handle         parent_handle,
                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                    API_MDM_METADATA_PROPERTIES   metadata_sub_property,
                    uint32_t                      start_index,
                    uint32_t                      *p_num_handle_requested,
                    API_MDM_Object_Handle         *p_metadata_sub_handle)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO *      mdm_request_info = NULL;
    MDM_RMD_RESPONSE_INFO *     mdm_response_info = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_GetDataSetSubHandles");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    do
    {
        /* Get Request & Response info by using Response Handle */
        mdm_status = MDM_RMD_GetRequestResponseInfoFromResponseHandle(
                                            &parent_handle,
                                            &mdm_request_info,
                                            &mdm_response_info,
                                            MDM_RMD_RETRIEVAL_MODE_BOTH);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Get RequestInfo From ResponseHandle Failed for "
                           "Reponse Handle : 0x%X", parent_handle));
            break;
        }

        if((API_MDM_RETRIEVAL_SOURCE_CMDC == mdm_request_info->mdm_ret_src) ||
           (API_MDM_RETRIEVAL_SOURCE_MRDVR == mdm_request_info->mdm_ret_src) ||
           (API_MDM_RETRIEVAL_SOURCE_PCDB == mdm_request_info->mdm_ret_src))
        {
            mdm_status = MDM_RMD_RequestDataSubHandles(
                                            parent_handle,
                                            mdm_request_info,
                                            metadata_retrieval_type,
                                            metadata_sub_property,
                                            start_index,
                                            p_num_handle_requested,
                                            p_metadata_sub_handle);
            if(MDM_INT_STATUS_OK == mdm_status)
            {
               MDM_LOG_INFO1(("Number of handles for parent handle 0x%X is 0x%X",
                                             parent_handle,*p_num_handle_requested));
            }
            else
            {
                MDM_LOG_ERROR(("MDM_RMD_RequestDataSubHandles() Failed"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }
        else
        {
            /* Invalid Source Type */
            MDM_LOG_ERROR(("Invalid Source Type. ret_src_type: 0x%X",
                                mdm_request_info->mdm_ret_src));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Cache Object Handles into Response Info structure */
        mdm_status = MDM_RMD_CacheResponseObjectHandles(
                                    mdm_response_info,
                                    *p_num_handle_requested,
                                    p_metadata_sub_handle);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Cache Object Handles into "
                            "Response Info structure"));
            break;
        }

    } while(false);

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_RMD_RetrieveMetadata
 *****************************************************************************/
 /*!
 *  \brief          This function will request request the MDM agent to
 *                  to retieve the Metadata for given Property in p_data.
 *
 *  \param[in]       p_object_handle   -  object handle
 *  \param[in]       start_index       -  start index
 *  \param[in/out    p_num_elements    -  num of elemebts to be retrieved
 *  \param[out]      *start_index      -  total handles required
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_RetrieveMetadata(
                          API_MDM_Object_Handle  *p_object_handle,
                          uint32_t                start_index,
                          uint32_t                *p_num_elements,
                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO *      mdm_request_info = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_RetrieveMetadata");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    /* Get Request info by using Response Handle */
    mdm_status = MDM_RMD_GetRequestResponseInfoFromResponseHandle(
                                        p_object_handle,
                                        &mdm_request_info,
                                        NULL,
                                        MDM_RMD_RETRIEVAL_MODE_REQ_INFO);
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        if((API_MDM_RETRIEVAL_SOURCE_CMDC == mdm_request_info->mdm_ret_src) ||
           (API_MDM_RETRIEVAL_SOURCE_MRDVR == mdm_request_info->mdm_ret_src) ||
           (API_MDM_RETRIEVAL_SOURCE_PCDB == mdm_request_info->mdm_ret_src))
        {
            mdm_status = MDM_RMD_RequestRetrieveMetadata(
                                             p_object_handle,
                                             mdm_request_info,
                                             start_index,
                                             p_num_elements,
                                             p_data);
            if(MDM_INT_STATUS_OK == mdm_status)
            {
               MDM_LOG_INFO1(("start_index 0x%X p_num_elements 0x%X",
                                         start_index, *p_num_elements));
            }
        }
        else
        {
            MDM_LOG_ERROR(("Invalid Retrival Type"));
        }
    }

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_RMD_RetrieveMetadataByName
 *****************************************************************************/
 /*!
 *  \brief          This function will Request MDM Agent to retrieve the
 *                  Metadata for given Property name.
 *
 *  \param[in]       object_handle     -  object handle
 *  \param[in]       p_property_name   -  Property Name
 *  \param[in]       property_type   -  Property type
 *  \param[out]      *p_data       -  total handles required
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_RetrieveMetadataByName(
                      API_MDM_Object_Handle   object_handle,
                      uint8_t                 *p_property_name,
                      API_MDM_DATA_TYPE       property_type,
                      void                    *p_data)
{
    MDM_INT_STATUS                  mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO *          mdm_request_info = NULL;
    MDM_MDA_NAME_METADATA_RETRIEVAL name_medata_param;

    MDM_DECLARE_FUNCTION("MDM_RMD_RetrieveMetadataByName");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    /* Get Request info by using Response Handle */
    mdm_status = MDM_RMD_GetRequestResponseInfoFromResponseHandle(
                                        &object_handle,
                                        &mdm_request_info,
                                        NULL,
                                        MDM_RMD_RETRIEVAL_MODE_REQ_INFO);
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        if(API_MDM_RETRIEVAL_SOURCE_CMDC == mdm_request_info->mdm_ret_src)
        {

            name_medata_param.object_handle     = object_handle;
            name_medata_param.p_property_name   = p_property_name;
            name_medata_param.property_type     = property_type;
            name_medata_param.p_data            = p_data;

            /* Request Cache Manager to Retrieve the Metadata for Given Client Name */
            mdm_status = MDM_CM_RetrieveMetadataByName(
                                           mdm_request_info->cm_session_handle,
                                           mdm_request_info->client_src_handle,
                                           &name_medata_param);
            if(MDM_INT_STATUS_OK == mdm_status)
            {
               MDM_LOG_INFO1(("object_handle 0x%X p_property_name %s",
                                         object_handle, p_property_name));
            }
        }
        else
        {
            /* TBD: Need to handle MRDVR/PCDB functionality */
            MDM_LOG_WARN(("MRDVR/PCDB Functionality Not Supported"));
        }
    }

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_RMD_ClearResponse
 *****************************************************************************/
 /*!
 *  \brief          This function check whether given response_handle is for CMDC
 *                  or MRDVR. As per the the Feature is will call respective
 *                  agent.

 *  \param[in]       response_handle     -  response handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_ClearResponse(API_MDM_Response_Handle response_handle)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO *      mdm_request_info = NULL;
    MDM_RMD_RESPONSE_INFO *     mdm_response_info = NULL;
    API_MDM_Response_Handle     client_src_handle = 0;

    MDM_DECLARE_FUNCTION("MDM_RMD_ClearResponse");
    MDM_LOG_FN_ENTRY();

    /* Lock the Request Info Mutex */
    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    /* Get Request & Response info by using Response Handle */
    mdm_status = MDM_RMD_GetRequestResponseInfoFromResponseHandle(
                                        &response_handle,
                                        &mdm_request_info,
                                        &mdm_response_info,
                                        MDM_RMD_RETRIEVAL_MODE_BOTH);
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        if(API_MDM_RETRIEVAL_SOURCE_CMDC == mdm_response_info->mdm_ret_src)
        {
            /* Destroy the Metadata */
            mdm_status = MDM_CM_ClearMetadata(
                            mdm_response_info->cm_session_handle,
                            mdm_response_info->client_src_handle,
                            MDM_MDA_DESTROY_TYPE_RESPONSE);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("MDM_CM_ClearMetadata Failed"));
                /* Should not break, need to Reset Request Info Slot */
            }

        }
        else if(API_MDM_RETRIEVAL_SOURCE_MRDVR == mdm_response_info->mdm_ret_src)
        {
            client_src_handle = (API_MDM_Response_Handle)response_handle;

            mdm_status = MDM_CM_ClearMetadata(
                            mdm_response_info->cm_session_handle,
                            client_src_handle,
                            MDM_MDA_DESTROY_TYPE_RESPONSE);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("MDM_CM_ClearMetadata Failed"));
                /* Should not break, need to Reset Request Info Slot */
            }
        }
        else if(API_MDM_RETRIEVAL_SOURCE_PCDB == mdm_response_info->mdm_ret_src)
        {
            /* Nothing To Be Done */
            mdm_status = MDM_INT_STATUS_OK;
        }
        else
        {
            MDM_LOG_ERROR(("Invalid Retrival Type"));
        }

        /*
         * If ClearResponse comes before Destroy Request, no need to Free the
         * cm_metadata_params & CMDC Parameters required for requesting MetaData
         */
        if(mdm_request_info->mdm_rmd_request_handle ==
                        mdm_response_info->mdm_rmd_request_handle)
        {
            /*
             * Destroy Request still not done for mdm_rmd_request_handle, so
             * no need to free cm_metadata_params & cmdc_req_params
             */
        }
        else
        {
            /* Free CMDC Memory stored in the Cache Manager */
            MDM_RMD_FreeCM_CMDCMemory(
                    mdm_response_info->mdm_ret_src,
                    mdm_response_info->cmdc_req_params);

            mdm_response_info->cmdc_req_params = NULL;

            /* Destroy CM Session for RMD */
            mdm_status = MDM_CM_DestroySession(
                            mdm_response_info->cm_session_handle);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("MDM_CM_DestroySession Failed for session_handle: 0x%X",
                                    mdm_response_info->cm_session_handle));
            }
        }

        /* Remove the Response Handle from Response Info Structure */
        MDM_RMD_RemoveResponseHandle(mdm_response_info);
    }

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_RMD_Callback
 *****************************************************************************/
 /*!
 *  \brief          This callback will fill the required data which need to
 *                  pass the Engine.
 *
 *  \param[in] session_handle       - session_handle
 *
 *  \param[in] client_src_handle    - client_src_handle
 *
 *  \param[in] app_response         - Pointer to Application Response Struct.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *
 *****************************************************************************/
void MDM_RMD_Callback(
                uint32_t                    session_handle,
                uint32_t                    client_src_handle,
                API_MDM_NOTIFY_RESPONSE*    app_response)
{
    MDM_RMD_REQUEST_INFO *      request_info    = NULL;
    MDM_RMD_RESPONSE_INFO *     mdm_response_info = NULL;
    bool                        b_free_response = false;

    MDM_DECLARE_FUNCTION("MDM_RMD_Callback");
    MDM_LOG_FN_ENTRY();

    /* Lock the Request Info Mutex */
    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    do
    {
        if(NULL == app_response)
        {
            MDM_LOG_FATAL(("SUSPECIOUS: app_response is NULL"));
            break;
        }

        mdm_response_info = MDM_RMD_GetResponseInfoFromSessionHandle(session_handle);
        if(NULL == mdm_response_info)
        {
            MDM_LOG_FATAL(("SUSPECIOUS: session_handle 0x%X not found "
                            "in Response Node", session_handle));
            break;
        }

         /* Get the Request Info From cm_session_handle */
        request_info = MDM_RMD_GetRequestInfoFromSessionHandle(session_handle);
        if(NULL != request_info)
        {
            /* Fill client_src_handle into Request & Response Structure */
            request_info->client_src_handle         = client_src_handle;

            mdm_response_info->client_src_handle    = client_src_handle;

            app_response->user_tag       = mdm_response_info->user_tag;
            app_response->request_handle = mdm_response_info->mdm_rmd_request_handle;

            /*
             * For CMDC metadata retrieval, cmdc_req_params has to free
             * Properly. Meaning, if Destroy Request comes before Clear response
             * or vise-versa first time cmdc_req_params should not be freeed
             */
            if(API_MDM_RETRIEVAL_SOURCE_CMDC == request_info->mdm_ret_src)
            {
                /* Copy the CMDC Request Params into Request Info Structure */
                mdm_response_info->cmdc_req_params = request_info->cmdc_req_params;
            }

            if (API_MDM_INVALID_HANDLE != app_response->response_handle)
            {
                MDM_RMD_CacheResponseObjectHandles(
                                mdm_response_info,
                                1, /* Only one Response Handle */
                                &app_response->response_handle);
            }
            else
            {
                /* Free the Internal Reponse Info Memory */
                b_free_response = true;
            }

            MDM_LOG_INFO1(("session_handle 0x%X request_handle: 0x%X response_handle: 0x%X",
                                session_handle,
                                app_response->request_handle,
                                app_response->response_handle));

            /* Call Application Callback */
            if(NULL != mdm_response_info->mdm_calback)
            {
                mdm_response_info->mdm_calback(app_response);
            }
            else
            {
                /* Free the Internal Reponse Info Memory */
                b_free_response = true;
            }
            break;
        }
        /*
        * If cm_session_handle not found in the Request Info Node, then
        * request is already cancelled by Application, so give callback
        * to appliation with INVALID request handle to destroy the
        * Response Handle given by the Agents
        */
        else
        {
            MDM_LOG_WARN(("session_handle 0x%X not found in Request Node",
                                session_handle));

            app_response->request_handle     = API_MDM_INVALID_HANDLE;
            app_response->status             = API_MDM_STATUS_NOT_OK;
            app_response->error_response     = NULL;
            app_response->user_tag           = mdm_response_info->user_tag; /* Give back Appl user tag */

            if (API_MDM_INVALID_HANDLE != app_response->response_handle)
            {
                MDM_RMD_CacheResponseObjectHandles(
                                mdm_response_info,
                                1, /* Only one Response Handle */
                                &app_response->response_handle);
            }

            /* Call Application Callback */
            if(mdm_response_info->mdm_calback)
            {
                mdm_response_info->mdm_calback(app_response);
            }
            else
            {
                /* Free the Internal Reponse Info Memory */
                b_free_response = true;
            }
        }

    } while(false);

    /* In failure Case need to Remove the Response Handle from Internal
     * Response Info Structure */
    if((b_free_response) && (NULL != mdm_response_info))
    {
        MDM_RMD_RemoveResponseHandle(mdm_response_info);
    }

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(API_MDM_STATUS_OK);
}


