#include "stdafx.h"

#include "impexp_verifier.h"
#include "meta_srv.h"
#include "meta_pdl_prj.h"
#include "meta_def_nds.h"

#include "index_converter_common.h"

#include <windows.h>

static void* clientInfo;
//static IMPEXP_VERIFIER_CB_pecm cb;
META_FN_CONTROL_FUNC_NOTIFY pecmCb;
static IMPEXP_VER_SESSION_ID session;
static META_SESSION mdiSession;
static XULONG last_request_id;
XBOOL iv_dataAvailiable = XFALSE;
XBOOL iv_isSessionReady = XFALSE;
HANDLE threadHandle;
DWORD dwThreadId;

DWORD WINAPI ThreadProc( LPVOID lpParam ) 
{

	while (true) {
		Sleep(1);
		if (iv_isSessionReady == XTRUE) {
			INDEX_CONVERTER_MESSAGE msg;
			msg.type = E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_DONE;
			msg.payload1 = X_OK;
			IndexConverterSendMessage(&msg);

			iv_isSessionReady = XFALSE;
		}		
		if (iv_dataAvailiable == XTRUE) {
/*		
			XDATA pecm;
			XUCHAR pecmBuff[100];
			pecm.data = pecmBuff;
			strcpy((char*)pecm.data, "pecm");
			pecm.length = 5;
			

			IMPEXP_VERIFIER_PECM_DATA data = {last_request_id,123,123,5,(XUCHAR*)"pecm",4,(XUCHAR*)"tag",10,(XUCHAR*)"indexinfo"};
												


			cb(session, &data, clientInfo,X_OK);

			

*/

/*			
			PRVFUNC void IndexConverterMdiPecmCb(
							META_SESSION			sessionHandle,
							META_STATUS				status,
							META_SRV_USER_COOKIE	cookie,
							META_REQUEST_TYPE		requestType,
							XULONG					requestParamsLen,
							void				   *pRequestParams,
							XULONG					additionalDescriptorsLen,
							XUCHAR				   *pAdditionalDescriptors);
*/			
			META_XECM_DATA pecmData = {last_request_id, 0, 1, 4, "pecm"};

			pecmCb(mdiSession, META_SUCCESS, 0, META_REQ_CONVERTED_CP, sizeof(pecmData), (void*)&pecmData, 0, 0);

			iv_dataAvailiable = XFALSE;
		}		
	}

	return 5;
}
/* ===========================================================================*/
PUBFUNC XSTATUS		IMPEXP_VERIFIER_Init(void)
{
	threadHandle  = CreateThread( 
            NULL,              // default security attributes
            0,                 // use default stack size  
            ThreadProc,        // thread function 
            0,             // argument to thread function 
            0,                 // use default creation flags 
            &dwThreadId);   // returns the thread identifier 

	return X_OK;
}
/*!<
	\Description: Init the IMPEXP interface verifier. Set the IMPEXP notify function.

	\Parameters:

	\Returns: XSTATUS_OK or XSTATUS_ERROR
  ===========================================================================*/




/*===========================================================================*/
PUBFUNC XSTATUS		IMPEXP_VERIFIER_StartNewSession(SESSION_DATA_CONFIG         session_config,
													IMPEXP_VER_SESSION_ID*	    session_id,
													XCONNECTION 			    x_connection,
                                                    //IMPEXP_VERIFIER_CB_pecm     callback_func,
                                                    void*                       client_info)
{
    session = *session_id = 7;
	clientInfo = client_info;
//	cb = callback_func;
	iv_isSessionReady = XTRUE;
	return X_OK;
}
/*!<
	\Description: 1) Allocate a new session.
				     This session_id is used to identify subsequent calls of the same session. 
				  2) Obtain CA-related data from the XTV Server for each new progressive download session.
				  3) The verifier will respond by calling function NDS_IPTV_CaSessionDataNotify.

	\Parameters:
		\- session_data  - purchase data, aset_id, url.
		\- session_id    - Identifier of a session for subsequent calls. 
        \- x_connection  - connection
        \- callback_func - A response to returning the PECM.
        \- client_info   - client info

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS  IMPEXP_VERIFIER_RecordGetFixedData(IMPEXP_VER_SESSION_ID   session_id,
                                                    XCONNECTION             x_connection,
                                                    XUCHAR*                 data,
                                                    int*                    data_length)
{
	data[0] = 'a';
	data[1] = 'b';
	*data_length = 2;
	return X_OK;
}
/*!<
    \Description: Get data from the verifier this data will be stored in the MDI files for playback time. 

    \Parameters:
        \- session_id   - Identifier of a session for subsequent calls.
        \- x_connection - x_connection 
        \- data         - data control pointer { XUCHAR data[CONTROL_PACKET_MAX] }
        \- dataLength   - data  length { CONTROL_PACKET_MAX- 1024 }

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/




/*===========================================================================*/
//PUBFUNC XSTATUS  IMPEXP_VERIFIER_RECM_2_PECM(IMPEXP_VER_SESSION_ID              session_id,
  //                                           const IMPEXP_VERIFIER_RECM_DATA*	recm_data)
//{
//	last_request_id = recm_data->request_id;
//	iv_dataAvailiable = XTRUE;
//	return X_OK;
//}
/*!<
	\Description: Convert a single RECM payload to PECM payload using the OECM file.
				  Once the pecm payload will be ready an appropriate callback function
                  which registered in the start session function will be called.

	\Parameters:
		\- session_id - Identifier of a session for subsequent calls.
		\- recm_data  - recm data.

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/



/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_VERIFIER_ReleaseSession(IMPEXP_VER_SESSION_ID   session_id)
{
	return X_OK;
}
/*!<
	\Description: Deallocate a session. all resources associated with this session will be freed. 

	\Parameters:
		
	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PKGFUNC  XSTATUS    ConvertNumToMsbString(const void      *pInt,
                                          XUCHAR          *pMsbBuffer,
                                          unsigned int     length)
{
    XSTATUS     status;
    XLONG       intHigh;
    XULONG      intValue;

    /* First convert the integer to a known fixed length. */
	switch (length)
	{
	    case sizeof(XUCHAR):
		    intValue = (XULONG) *((XUCHAR *) pInt);
		    break;

	    case sizeof(XUSHORT):
		    intValue = (XULONG) *((XUSHORT *) pInt);
		    break;

	    case sizeof(XULONG):
		    intValue = *((XULONG *) pInt);
		    break;

	    case sizeof(XI64):
		    /*
		    For XI64, recursively call this function to convert the most
		    significant part, and then continue below to convert the least
		    significant.
		    */
		    XI64GetLong((XI64 *) pInt, &intHigh, &intValue); 
		    if ((status = ConvertNumToMsbString(&intHigh, pMsbBuffer, sizeof(intHigh))) != XSTATUS_OK)
		    {
			    return(status);
		    }
		    pMsbBuffer	+= sizeof(intHigh);
		    length		-= sizeof(intHigh);
		    break;

	    default:
		   // XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR | XDEBUG_LABU_MSG_FLAG , "ConvertNumToMsbString: invalid integer length %u!", length);
		    return  XSTATUS_ERROR;

	}

	/*
	  Now copy the integer into the string, starting from the *least* signficant
	  byte and from the *end* of the string.
	 */
	pMsbBuffer += length;
	while (length-- > 0)
	{
		*(--pMsbBuffer)	= (XUCHAR) (intValue & 0xFF);
		intValue	= intValue >> 8;
	}

	return  XSTATUS_OK;
}

#define IMPEXP_DESCRIPTOR_TAG_INDEX      0
#define IMPEXP_DESCRIPTOR_LENGTH_INDEX   1
#define IMPEXP_DESCRIPTOR_PAYLOAD_INDEX  2

#define IPTV_SESSION_ID_TAG 0x12


PKGFUNC    XSTATUS  BuildSessionIdDescriptor(XUCHAR*                   session_data_desc,
                                              IMPEXP_VER_SESSION_ID     session_id,
                                              unsigned int*             size_of_desc)
{
    XUCHAR  session_id_len = sizeof(session_id);

    /* Create session_id descriptor. */
    session_data_desc[IMPEXP_DESCRIPTOR_TAG_INDEX]      = IPTV_SESSION_ID_TAG;
    session_data_desc[IMPEXP_DESCRIPTOR_LENGTH_INDEX] = session_id_len;
    ConvertNumToMsbString(&session_id, &(session_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]) , session_id_len);
    (*size_of_desc) = IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + session_id_len;

    //XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG ,"Build session id descriptor success, desc_length='%d'", (*size_of_desc));

    return    XSTATUS_OK;
}

META_STATUS MetaSrvOpenSession(META_SESSION	     *pSessionHandle) {
	*pSessionHandle = mdiSession = 0x12;
	return META_SUCCESS;
}

META_STATUS MetaSrvCloseSession(META_SESSION    sessionHandle) {
	return META_SUCCESS;
}

META_STATUS MetaSrvBindPdlSession(META_SESSION	sessionHandle,
								  META_CONTEXT	contextHandle) {
	return META_SUCCESS;
								  }

META_STATUS MetaSrvRegControlFunctionNotify(
						META_SESSION					sessionHandle,
						META_FN_CONTROL_FUNC_NOTIFY		fnControlNotify,
						META_SRV_USER_COOKIE			cookie) {
	pecmCb = fnControlNotify;
	return META_SUCCESS;
}

META_STATUS MetaSrvControlFunction (
							META_SESSION		sessionHandle,
							META_REQUEST_TYPE	requestType,
							XULONG				requestParamsLength,
							void			   *pRequestParams,
							XULONG				additionalDescriptorsLen,
							XUCHAR			   *pAdditionalDescriptors) {


	META_XECM_DATA *recmData = (META_XECM_DATA*)pRequestParams;
	last_request_id = recmData->requestId;
	iv_dataAvailiable = XTRUE;
	return META_SUCCESS;						
							
}