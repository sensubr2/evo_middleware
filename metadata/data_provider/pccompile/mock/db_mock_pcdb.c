/* Std includes */
#include "type.h"
#include "stdint.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* General includes */
#include "system_common.h"
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemconfig.h"
#include "systemlocator.h"
#include "systemlang.h"
#include "memman_api.h"
#include "diag_log.h"

/* API includes */
#include "cmdc_api_pb.h"
#include "cmdc_api_util.h"


/* API includes */
#include "pcdbif.h"
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa_common.h"
#include "gs_common.h"

#include "pcdbif.h"

#include "system_common.h"
#include "dp_api.h"
#include "apitype.h"
#include "locator.h"
#include "dbo_pvr_log.h"
#include "dbo_plugin_if.h"
#include "dbo_pvr_db.h"
#include "dbo_pvr_events.h"
#include "dbo_pvr_internal.h"
#include "dbo_pvr_pcdb.h"
#include "dbo_pvr_search.h"


/*=======================================================================*/
/*===============Static Global Defines & Structures =====================*/
/*=======================================================================*/

static PCDB_CLIENT_HANDLE      f_pcdb_client_handle            = 0xC00;

static PCDB_SESSION_HANDLE     f_pcdb_session_handle           = 0x500;
static PCDB_SESSION_HANDLE     f_pcdb_update_session_handle    = 0x1000;
static PCDB_UPDATE_SEQ_NO      f_sequence_no                   = 31;

static PCDB_CLIENT_USER_DATA   f_user_data                     = 0;

static XPROGRAM_ID             f_prog_id                       = 100;
static XPROGRAM_ID             f_update_prog_id                = 200;
static XPROGRAM_ID             f_delete_prog_id                = 100;
static XPROGRAM_ID             f_update_prop_prog_id           = 105;


static unsigned short          f_network_id                    = 1;
static unsigned short          f_ts_id                         = 10;
static unsigned short          f_service_id                    = 100;
static unsigned short          f_event_id                      = 3000;

static SYSTEMUTIL_DLIST_List_t f_add_node_list                 = NULL;
static SYSTEMUTIL_DLIST_List_t f_delete_node_list              = NULL;
static SYSTEMUTIL_DLIST_List_t f_update_node_list              = NULL;
static SYSTEMUTIL_DLIST_List_t f_update_prop_node_list         = NULL;

static SYSTEMSTRING_Handle     pcdb_sys_string                 = SYSTEMSTRING_NULL_HANDLE;

static XBOOL                    f_Is_db_ready                  = XTRUE;

static SYSTEMUTIL_CTX_Context f_mda_mock_pcdb_helper_context;

/*=======================================================================*/
/*===================Static Function Prototypes =========================*/
/*=======================================================================*/

void MDA_MOCK_InvokeSearchCallback(void);

void MDA_MOCK_InvokeBatchUpdateCallback(void);

static void MDA_MOCK_CreatePCDB_AddDlist(SYSTEMUTIL_DLIST_List_t * f_add_node_list);

static void MDA_MOCK_CreatePCDB_DeleteDlist(SYSTEMUTIL_DLIST_List_t * f_add_node_list);

static void MDA_MOCK_CreatePCDB_UpdateDlist(SYSTEMUTIL_DLIST_List_t * update_node_list);

static void MDA_MOCK_CreatePCDB_UpdatePropertyDlist(SYSTEMUTIL_DLIST_List_t * update_prop_node_list);

typedef XSTATUS ( *MDA_MOCK_PCDB_SEARCH_STATUS_NOTIFY) (
                                            _in_ PCDB_SESSION_HANDLE session_handle,
                                            _in_ PCDB_SEARCH_STATUS search_status,
                                            _in_ XULONG num_results,
                                            _in_ PCDB_CLIENT_USER_DATA user_data);

typedef XSTATUS ( *MDA_MOCK_PCDB_NOTIFY_BATCH_UPDATE) (
                                        _in_ PCDB_SESSION_HANDLE session_handle,
                                        _in_ PCDB_UPDATE_SEQ_NO update_seq_no);

typedef XSTATUS ( *MDA_MOCK_PCDB_DB_STATUS_UPDATE) (
                                        _in_ PCDB_DB_STATUS db_status);

MDA_MOCK_PCDB_SEARCH_STATUS_NOTIFY  mda_mock_search_cb       = NULL;

MDA_MOCK_PCDB_NOTIFY_BATCH_UPDATE   mda_mock_batch_update_cb = NULL;

MDA_MOCK_PCDB_DB_STATUS_UPDATE      mda_mock_db_status_cb    = NULL;



/*=======================================================================*/
/*============================= Function Definitions ====================*/
/*=======================================================================*/

SYSTEMUTIL_CTX_Context * MDA_MOCK_PCDB_HelperContextPTR(void)
{
    return &f_mda_mock_pcdb_helper_context;
}

SYSTEMUTIL_CTX_Context MDA_MOCK_PCDB_GetHelperContext(void)
{
    return f_mda_mock_pcdb_helper_context;
}


/*******************************************************************************
*
*  Function Name : PCDB_Init
*
*******************************************************************************/
/*!
    \brief Initialize PCDB

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    Called after all modules of XTV are initialized.
*/
XSTATUS PCDB_Init ( void )
{
	return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_Term
*
*******************************************************************************/
/*!
    \brief Shuts down PCDB

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

*/
XSTATUS PCDB_Term ( void )
{
	return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_Run
*
*******************************************************************************/
/*!
    \brief Starts PCDB configuration. Called after catalog is running.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

*/
XSTATUS PCDB_Run ( void )
{
	return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_RegisterClient
*
*******************************************************************************/
/*!
    \brief Registers a client with PCDB

    \param[in]   p_client The client to register, The client name should be unique.
    \param[out]  p_clientHandle Handle to the client.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    An error may occur when maximum supported clients are already registered. If more than one
    client registers with same name then error could happen.
*/
XSTATUS PCDB_RegisterClient(PCDB_CLIENT *pClient,PCDB_CLIENT_HANDLE *pClient_handle )
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    mda_mock_search_cb          = pClient->pCb_notify_search_stat;
    mda_mock_batch_update_cb    = pClient->pCb_notify_batch_update;
    mda_mock_db_status_cb       = pClient->pCb_notify_db_status;

	*pClient_handle = f_pcdb_client_handle;

	return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_UnRegisterClient
*
*******************************************************************************/
/*!
    \brief Removes client from PCDB

    \param[in]   client_handle Handle to the client.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    All associated session will be released abruptly. Any more calls with this client handle will fail.
*/
XSTATUS PCDB_UnRegisterClient (const PCDB_CLIENT_HANDLE client_handle )
{
    f_pcdb_client_handle            = 0xC00;
    f_pcdb_session_handle           = 0x500;
    f_pcdb_update_session_handle    = 0x1000;
    f_sequence_no                   = 31;
    f_user_data                     = 0;
    f_prog_id                       = 100;
    f_update_prog_id                = 200;
    f_delete_prog_id                = 100;
    f_update_prop_prog_id           = 105;
    f_network_id                    = 1;
    f_ts_id                         = 10;
    f_service_id                    = 100;
    f_event_id                      = 3000;
    f_pcdb_client_handle            = 0xC00;
    f_add_node_list                 = NULL;
    f_delete_node_list              = NULL;
    f_update_node_list              = NULL;
    f_update_prop_node_list         = NULL;
    pcdb_sys_string                 = SYSTEMSTRING_NULL_HANDLE;
    mda_mock_search_cb              = NULL;
    mda_mock_batch_update_cb        = NULL;
    mda_mock_db_status_cb           = NULL;
    f_Is_db_ready                   = XFALSE;

return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_EnterMode
*
*******************************************************************************/
/*!
    \brief Start specific mode in PCDB.

    \param[in] mode The required mode to start.
    \param[in] action The required action.
    \param[in] cb callback function to call at completetion, in case this EnterMode function is asynchronous.
    \param[in] tag Should be sent as a parameter to the above cb. For the caller-use.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_EnterMode( XSYSTEM_MODE_BITMASK       mode,
                        XSYSTEM_MODE_ACTION        action,
                        XINIT_CHANGE_MODE_CALLBACK cb,
                        XULONG                     tag)
{
	return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_IsDBReady
*
*******************************************************************************/
/*!
    \brief Checks whether the DB is loaded into db manager and PCDB is ready to perform
      search operations.

    \param[out] pIs_db_ready XTRUE is stored if the DB is ready, XFALSE otherwise .

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_IsDBReady (XBOOL *pIs_db_ready)
{
	*pIs_db_ready = f_Is_db_ready;
	return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_ReleaseSession
*
*******************************************************************************/
/*!
    \brief Releases the session allocated for a client.

    \param[in] session_handle .

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_ReleaseSession (PCDB_SESSION_HANDLE session_handle)
{
	return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_DBO_PVR_PCDB_StartSearch
*
*******************************************************************************/
/*!
    \brief This functions starts search based on the search param passed.

    \param[in] session_handle Handle to the client.
    \param[in] p_searchParam The parameter bag that stores the search criteria for that session.
    \param[in] user_data the data to be passed when the callback function is called.

    \return XSTATUS_OK on successful execution.
	\return XSTATUS_INVALID_PARAMS if PCDB_SESSION_TYPE is not PCDB_SESSION_TYPE_SEARCH
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_StartSearch ( _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ PCDB_SEARCH_PARAM* pSearch_param,
                                _in_ PCDB_CLIENT_USER_DATA user_data )
{

    f_user_data = user_data;
	return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_ValidateParam
*
*******************************************************************************/
/*!
    \brief This function validates the search param passed.

    \param[in] p_searchParam The parameter bag that has to be validated.

    \return XSTATUS_OK if the pram bag is valid.
    \return other XSTATUS_INVALID_PARAMS in case of an invalid param bag.
*/
XSTATUS PCDB_ValidateParam(PCDB_SEARCH_PARAM*  p_searchParam)
{
	return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_CloseSearch
*
*******************************************************************************/
/*!
    \brief This function is used to destroy all previous search results using the corresponding handle.
     If the same handle is passed to fetch any result will fail.

    \param[in] session_handle Handle to the session which should be closed.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_CloseSearch (const PCDB_SESSION_HANDLE session_handle )
{
	return XSTATUS_OK;
}

XSTATUS PCDB_CreateSession (const PCDB_CLIENT_HANDLE client_handle,
							PCDB_SESSION_HANDLE *pSession_handle )
{
    *pSession_handle = f_pcdb_session_handle;
	return XSTATUS_OK;
}

XSTATUS PCDB_CreateSessionEx ( _in_ const PCDB_CLIENT_HANDLE client_handle,
                                        _in_  PCDB_SESSION_DATA  session_data,
                                        _out_ PCDB_SESSION_HANDLE *pSession_handle )

{

    if(PCDB_SESSION_TYPE_SEARCH == session_data.session_type)
    {
        *pSession_handle = f_pcdb_session_handle;
    }
    else if(PCDB_SESSION_TYPE_UPDATE == session_data.session_type)
    {
        *pSession_handle = f_pcdb_update_session_handle;
    }
	return XSTATUS_OK;
}


XSTATUS PCDB_StopSearch (const PCDB_SESSION_HANDLE session_handle,
                               PCDB_CLIENT_USER_DATA user_data )
{
	return XSTATUS_OK;
}

XSTATUS PCDB_GetResultProgramIds ( _in_ const PCDB_SESSION_HANDLE session_handle,
                                   _in_ XULONG             retrivel_index,
                                   _in_out_ XULONG*        pNum_elems,
                                   _in_out_ XPROGRAM_ID*   pProgram_ids,
                                   _in_ PCDB_CALLBACK_TYPE eCallBk_type)
{
    printf("retrivel_index: %d\n",retrivel_index);
    *pProgram_ids = f_prog_id++;
	return XSTATUS_OK;
}

XSTATUS PCDB_StopRetriveResultForProgId (
                                 const PCDB_SESSION_HANDLE session_handle,
                                 const XPROGRAM_ID         program_id,
                                 PCDB_CALLBACK_TYPE        eCallBk_type)
{
	return XSTATUS_OK;
}


XSTATUS PCDB_GetPropData (   const PCDB_SESSION_HANDLE session_handle,
                             XPROGRAM_ID program_id,
                             PCDB_PROP prop_num,
                             XDATA *pData)
{
	return XSTATUS_OK;
}

XSTATUS PCDB_GetPropString (
                             const PCDB_SESSION_HANDLE session_handle,
                             XPROGRAM_ID program_id,
                             PCDB_PROP prop_num,
                             PCDB_STRING_DATA *pStr)
{
    char                string[100] = {0};
    SYSTEM_STATUS       sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    static  uint32_t    name_index = 0;
    static  uint32_t    url_index = 0;
    static  uint32_t    count = 0;
    bool                b_create_sys_string = true;

    memset(&string, 0, sizeof(string));

    if(E_PCDB_PROP_LOCATOR_EVENT == prop_num)
    {
        /* Create DVB Event String as : AA,BB,CC,DD */
        sprintf((char *)string,"%lu,%lu,%lu,%lu",
                                      f_network_id,
                                      f_ts_id,
                                      f_service_id,
                                      f_event_id++);
    }
    else if(E_PCDB_PROP_EVENT_NAME == prop_num)
    {

       /* Create DVB Event String as : AA,BB,CC,DD */
       sprintf((char *)string,"%c",'A'+ name_index++);

    }
    else if(E_PCDB_PROP_CONTENT_SRC_URL == prop_num)
    {
        /* Create DVB Event String as : AA,BB,CC,DD */
        sprintf((char *)string,"pvr://dvr/%c",'a'+ url_index++);
    }
    else if(E_PCDB_PROP_CHANNEL_NAME == prop_num)
    {
        /* Create DVB Event String as : AA,BB,CC,DD */
        sprintf((char *)string,"Start TV %d",count++);
    }
    else
    {
        b_create_sys_string = false;
    }


    if(b_create_sys_string)
    {
        /* get system string handle from system string create */
        sys_status = SYSTEMSTRING_Create((const uint8_t *)&string,
                                        (uint8_t)strlen((const char *)string),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        SYSTEMLANG_ISO639_english,
                                        (bool)true,
                                        (SYSTEMSTRING_Handle *)&pcdb_sys_string);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            printf("SYSTEMSTRING_Create failed");
        }
        else
        {
             pStr->string.system_string = pcdb_sys_string;
        }
    }

    return XSTATUS_OK;
}

PUBFUNC XSTATUS PCDB_GetPropLong (
                             const PCDB_SESSION_HANDLE session_handle,
                             XPROGRAM_ID program_id,
                             PCDB_PROP prop_num,
                             XULONG *pVal )
{
	return XSTATUS_OK;
}

PUBFUNC XSTATUS PCDB_GetPropShort (
                             const PCDB_SESSION_HANDLE session_handle,
                             XPROGRAM_ID program_id,
                             PCDB_PROP prop_num,
                             XUSHORT *pVal )
{
	return XSTATUS_OK;
}

XSTATUS PCDB_GetPropChar (const PCDB_SESSION_HANDLE session_handle,
                            XPROGRAM_ID program_id,
                            PCDB_PROP prop_num,
                            XUCHAR *pVal )
{
	return XSTATUS_OK;
}


XSTATUS PCDB_GetPropBool ( const PCDB_SESSION_HANDLE session_handle,
                           XPROGRAM_ID program_id,
                           PCDB_PROP prop_num,
                           XBOOL *pVal )
{
	return XSTATUS_OK;
}

XSTATUS PCDB_StartRetriveResultForProgId (
                                 const PCDB_SESSION_HANDLE session_handle,
                                 const XPROGRAM_ID         program_id,
                                 PCDB_CALLBACK_TYPE        eCallBk_type)
{
	return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_GetResultCount
*
*******************************************************************************/
/*!
    \brief This api is called by the clients when count of updated objects are to be retrieved.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] retrieve_count Structure specifying the data of retrieve count.
	\param[out] count gived the count of updated objects.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

*/

XSTATUS PCDB_GetResultCount(_in_  const PCDB_SESSION_HANDLE session_handle,
                        	         _in_  PCDB_RETRIEVE_COUNT retrieve_count,
                                     _out_ XUSHORT* count)
{
    if(PCDB_RESULT_TYPE_PROGRAM_ID == retrieve_count.retrieve_data.update_data.result_type)
    {
        *count = 0;

        if((PCDB_EVENT_TYPE_ADDED == retrieve_count.retrieve_data.update_data.event_type) ||
           (PCDB_EVENT_TYPE_DELETED == retrieve_count.retrieve_data.update_data.event_type))
        {
            *count = 2;
        }
        else if (PCDB_EVENT_TYPE_UPDATED == retrieve_count.retrieve_data.update_data.event_type)
        {
            *count = 1;
        }
    }
    if(PCDB_RESULT_TYPE_PROP_ID == retrieve_count.retrieve_data.update_data.result_type)
    {
        *count = 1;

    }

    return XSTATUS_OK;
}


/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
void MDA_MOCK_InvokeSearchCallback(void)
{

    if(mda_mock_search_cb)
        (*mda_mock_search_cb)(f_pcdb_session_handle, PCDB_SEARCH_STATUS_COMPLETED,15,f_user_data);

}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
void MDA_MOCK_InvokeBatchUpdateCallback(void)
{

    if(mda_mock_batch_update_cb)
        (*mda_mock_batch_update_cb)(f_pcdb_update_session_handle, f_sequence_no);

}


/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
void MDA_MOCK_InvokeDBStatusUpdateCallback(void)
{

    if(mda_mock_db_status_cb)
        (*mda_mock_db_status_cb)(PCDB_DB_STATUS_POPULATED_PVR_DB);

}

/*******************************************************************************
*
*  Function Name : PCDB_IsDBReady
*
*******************************************************************************/
/*!
    \brief Checks whether the DB is loaded into db manager and PCDB is ready to perform
      search operations.

    \param[out] pIs_db_ready XTRUE is stored if the DB is ready, XFALSE otherwise .

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
void MAG_MOCK_Set_PCDB_DBState (XBOOL db_ready)
{
    f_Is_db_ready = db_ready;
}


/* NAGU: Please remove it */
/*******************************************************************************
 *
 *  Function Name :
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_SearchPluginAsyncNotifyCallback(
                                    DBO_SEARCH_PLUGIN_ASYNC_EVENT   event,
                                    DBO_SEARCH_PLUGIN_INFO          *plugin_info)
{
    return DP_API_STATUS_OK;
}


