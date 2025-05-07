

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"
    
    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"


#include "stdint.h"
#include "ssm_upnp.h" /*for hnsm_client.h*/
#include "systemutil_xml.h"
#include "apitype.h"
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"
#include "content_util.h"

#include "coredbg.h"

#include "ssm_upnp_client.h"

#include "systemalarm.h"
#include "hnsm_api.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_client.h"
#include "hnsm_log.h"

extern LONG g_instanceid;

typedef void (*Event_ListenerCB)(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload);

void Listner_dummy(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload);

void Listner_SessionCreated(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload);

void Listner_SessionStarted(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload);



void test_Event_ListenerCB(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload);

void Listner_SessionPlaying(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload);


void Listner_SessionStopped(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload);
void Listner_SessionDestroyed(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload);


//Event_ListenerCB test_Event_ListenerCB;

Event_ListenerCB Listener[] = 	{
									Listner_dummy,
									Listner_SessionCreated, 	
									Listner_SessionStarted, 	
									Listner_SessionPlaying,		
									Listner_SessionStopped, 	
								    Listner_SessionDestroyed,								
									Listner_dummy
								};
							


HNSMC_SSN_CREATE_PARAMS test_create_params;
HNSMC_SESSION_HANDLE test_session_handle;

#define HNSMC_TEST_USER_TAG 10
#define CONTENT_ID_LEN 255
#define CONTENT_URL "LSH:udn~DVB://a023.ffdd.65"
#define SPEED_NORMAL 1U


void IPC_SessionCreate()
{
	HNSM_STATUS status;
	HNSMC_STREAM_FROM_HTTP_SSN_CREATE_PARAMS* create_params;
	CU_SERVICE_REF service_ref;
	CU_LS_CONTENT_REF content_ref;
	unsigned char udn[60] = "uuid:444D5376-3247-4576-6F6C-0202deadbeef";
	
	content_ref.service_ref = &service_ref;
	content_ref.udn = udn;

	printf("TEST STARTED: IPC_SessionCreate enmtry\n");
	
	test_create_params.job_type = HNSMC_JOB_STREAM_FROM_HTTP;
	create_params = &test_create_params.ssn_create_params.stream_from_http_ssn_create_params;

	create_params->content_id = APIPseudoMalloc(CONTENT_ID_LEN);
	
	//strncpy(create_params->content_id, CONTENT_URL, CONTENT_ID_LEN);
	
	CU_CreateContentIdentifier(CU_CONTENT_SOURCE_HN, CU_CONTENT_TYPE_SERVICE, &content_ref, create_params->content_id, CONTENT_ID_LEN);

	printf("Content identifier formed is: [%s]\n", create_params->content_id);
	
	create_params->listener_cb_func = test_Event_ListenerCB;
	create_params->user_tag = HNSMC_TEST_USER_TAG;
		
	status = XMW_HNSMC_SessionCreate(&test_create_params,&test_session_handle);
	printf("IPC_SessionCreate, status after XMW_HNSMC_SessionCreate is %u, handle[%x]\n", status, test_session_handle);
	
}

void test_Event_ListenerCB(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload)
{
	if(hnsmc_session_handle != test_session_handle)
	{
		printf("IPC: session handle do not match, hence not proceeding further\n");
	}
	else
	{
	Listener[payload->event](hnsmc_session_handle, payload);
		
	}
	
}

void Listner_dummy(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload)
{

	printf("IPC: Dummy Listner handler\n");
}

void Listner_SessionCreated(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload)
{

	printf("IPC: Listner_SessionCreated\n");
	if(test_session_handle != payload->user_tag)
	{
		printf("IPC: User tag mismatch\n");
	}
	else
	{
		printf("IPC: Listner_SessionCreated status is %u \n",payload->hnsm_status);
		printf("IPC: Listner_SessionCreated gateway_content_uri is %s\n", payload->event_payload.hnsmc_ssn_created_pl.gateway_content_URI);
		printf("IPC: Listner_SessionCreated connectionID is %u\n", payload->event_payload.hnsmc_ssn_created_pl.connectionID);					

		IPC_SessionStart();
	}
}

void IPC_SessionStart()
{
	HNSM_STATUS status;
	HNSMC_SSN_START_PARAMS ssn_start_params;

	ssn_start_params.job_type = HNSMC_JOB_STREAM_FROM_HTTP;
	ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed = SPEED_NORMAL;
	
	status = XMW_HNSMC_SessionStart(test_session_handle,
										&ssn_start_params);
	printf("IPC_SessionCreate, status after XMW_HNSMC_SessionCreate is %u\n", status);
}
void Listner_SessionDestroyed(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload)
{
	printf("IPC: Listner_SessionDestroyed\n");
	if(test_session_handle != payload->user_tag)
	{
		printf("IPC: User tag mismatch\n");
	}
	else
	{
		printf("IPC: Listner_SessionDestroyed status is %u \n",payload->hnsm_status);
		//printf("IPC: Listner_SessionStarted gateway_content_uri is %s\n", payload->hnsmc_ssn_created_pl.gateway_content_URI);
		//printf("IPC: Listner_SessionStarted connectionID is %u\n", payload->hnsmc_ssn_created_pl.connectionID);					

		//IPC_SessionStart();

		printf("HURRAH:*********************HNSM TEST COPLETED**************************\n");

		//XMW_HNSMC_SessionDestroy(test_session_handle);
	}

}


void Listner_SessionStopped(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload)
{
	printf("IPC: Listner_SessionStopped\n");
	if(test_session_handle != payload->user_tag)
	{
		printf("IPC: User tag mismatch\n");
	}
	else
	{
		printf("IPC: Listner_SessionStopped status is %u \n",payload->hnsm_status);
		//printf("IPC: Listner_SessionStarted gateway_content_uri is %s\n", payload->hnsmc_ssn_created_pl.gateway_content_URI);
		//printf("IPC: Listner_SessionStarted connectionID is %u\n", payload->hnsmc_ssn_created_pl.connectionID);					

		//IPC_SessionStart();

		XMW_HNSMC_SessionDestroy(test_session_handle);
	}

}

void Listner_SessionPlaying(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload)
{
	printf("IPC: Listner_SessioPlaying\n");
	if(test_session_handle != payload->user_tag)
	{
		printf("IPC: User tag mismatch\n");
	}
	else
	{
		printf("IPC: Listner_SessioPlaying status is %u \n",payload->hnsm_status);
		//printf("IPC: Listner_SessionStarted gateway_content_uri is %s\n", payload->hnsmc_ssn_created_pl.gateway_content_URI);
		//printf("IPC: Listner_SessionStarted connectionID is %u\n", payload->hnsmc_ssn_created_pl.connectionID);					

		//IPC_SessionStart();

		XMW_HNSMC_SessionStop(test_session_handle);
	}
}

void Listner_SessionStarted(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload)
{

	printf("IPC: Listner_SessionStarted\n");
	if(test_session_handle != payload->user_tag)
	{
		printf("IPC: User tag mismatch\n");
	}
	else
	{
		printf("IPC: Listner_SessionStarted status is %u \n",payload->hnsm_status);
		//printf("IPC: Listner_SessionStarted gateway_content_uri is %s\n", payload->hnsmc_ssn_created_pl.gateway_content_URI);
		//printf("IPC: Listner_SessionStarted connectionID is %u\n", payload->hnsmc_ssn_created_pl.connectionID);					

		//IPC_SessionStart();
		//Test_HNSM_Statevariablechange(E_HNSM_XML_TRANSPORT_STATE_PLAYING);
	}
}


#ifdef TEST_PMT_LICENSE
typedef struct {

    CONTEXT_ID context_id;
    ULONG  pmt_size;
    UBYTE *pmt_data;
} HNSMS_SVM_SESSION_PMT_UPDATE_PAYLOAD;


void Test_PMTpassingtoClient()
{

	HNSMS_SVM_SESSION_PMT_UPDATE_PAYLOAD pl;
	UBYTE pmt_buf[] = {0x02, 0xB0, 0x28, 0x76, 0x5D, 0xC5, 0x00, 0x00, 0xE2, 0x00, 0xF0, 0x06, 0x09, 0x04, 0x09,
		0x92, 0xE5, 0x00, 0x02, 0xE2, 0x00, 0xF0, 0x05, 0x02, 0x03, 0x9A, 0x48, 0x5F, 0x03, 0xE2, 0x80, 0xF0, 0x06, 0x0A, 
		0x04, 0x65, 0x6E, 0x67, 0x00, 0x39, 0x47, 0x3C, 0xBC};
	
	pl.context_id = 1;
	pl.pmt_data = pmt_buf;
	pl.pmt_size = 43;
	HNSMS_HandleSVMEventPMTUpdate(&pl);
}


void Test_LicensepassingtoClient()
{
	HNSM_XML_VariableState variable_state_arr[5];
	
	variable_state_arr[0].InstanceID = g_instanceid;
	variable_state_arr[0].variable_type = E_HNSM_XML_VariableType_AVT_LicenseDataUpdate;


	variable_state_arr[0].specific.licenseData.license_blob = NULL;;
	variable_state_arr[0].specific.licenseData.license_blob_size = 0;
	variable_state_arr[0].specific.licenseData.license_id = NULL;
	variable_state_arr[0].specific.licenseData.license_id_size = 0;

	HNSMC_ProcessUPNPStateVariables(variable_state_arr, 1);
	
}

void TestPMT(void)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    uint32_t actualLength = 0U;
    SYSTEMSTRING_Handle pmt_handle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t ba_pmt_size = SYSTEMOBJECT_PSI_BA_MAX_BYTES;
    uint8_t *base64_buffer = NULL;
    uint32_t length = 0U;
    char buffer[100];
    char * ascii_buffer = NULL;

    strcpy(buffer,"Srikanta Agrawala is a good boy");
    ba_pmt_size = strlen(buffer);

    printf("Original Buffer = [%s] ba_pmt_size[%d]\n",buffer,ba_pmt_size);   
    
    /*convert the PMT into base64 encoding*/
    status =  SYSTEMSTRING_CreateLong((uint8_t *) buffer,
                                      (uint16_t) ba_pmt_size,
                                      SYSTEMSTRING_ENCODING_ASCII,
                                      SYSTEMLANG_ANY,
                                      true, 
                                      &pmt_handle);

    if(!SYSTEM_STATUS_IS_OK(status))
    printf("status 1 = [%x]\n",status);

    status = SYSTEMSTRING_GetByteLength(pmt_handle, SYSTEMSTRING_ENCODING_BASE64, &length);

    if(!SYSTEM_STATUS_IS_OK(status))
    printf("status 2 = [%x] length [%d] \n",status,length);

    base64_buffer = (uint8_t *) HNSM_Mem_Alloc(sizeof(uint8_t) * (length + 1U));

    status = SYSTEMSTRING_GetBytes(pmt_handle, SYSTEMSTRING_ENCODING_BASE64,
                                length, &actualLength, base64_buffer);

    if(!SYSTEM_STATUS_IS_OK(status))
    printf("status 3 = [%x] actualLength[%d]\n",status,actualLength);

    /* We do not need the handle any more */
    SYSTEMSTRING_Destroy(pmt_handle);
    pmt_handle = SYSTEMSTRING_NULL_HANDLE;

    base64_buffer[actualLength] = (uint8_t) '\0';

    printf("base64_buffer Buffer = [%s]\n",base64_buffer);

    memset(buffer,0x0,100);
    if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_CreateLong(
                                                                (const uint8_t*)base64_buffer,
                                                                (uint16_t)strlen((const char *)base64_buffer),
                                                                SYSTEMSTRING_ENCODING_BASE64,
                                                                SYSTEMLANG_ANY,
                                                                true,
                                                                &pmt_handle)))
    {
        printf("SYSTEMSTRING_CreateLong failure:string[%s]status[%x]", base64_buffer, status);
    }
    else if(SYSTEMSTRING_STATUS_OK !=   (status = SYSTEMSTRING_GetByteLength(pmt_handle, SYSTEMSTRING_ENCODING_ASCII, &length)))
    {
        printf("SYSTEMSTRING_GetByteLength failure:status[%x]", status);
    }
    else if(NULL == (ascii_buffer = (char*)HNSM_Mem_Alloc(sizeof(UBYTE) * length)))
    {
        printf("Mem allc failure for length[%x]", length);
    }
    else if(SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_GetBytes(pmt_handle,
                                                                SYSTEMSTRING_ENCODING_ASCII,
                                                                length,
                                                                &actualLength,
                                                                (uint8_t *)ascii_buffer)))
    {
        printf("SYSTEMSTRING_GetBytes failyre status[%x]", status);
    }
    else
    {
        printf("PMT data as converted top ASCII:[%s], length[%x]", ascii_buffer, length);
        

    }  
}

#endif


