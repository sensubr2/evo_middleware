#include <CUnit.h>
#ifdef CUNIT_USE_BASIC
#include "Basic.h"
#else   /* CUNIT_USE_BASIC */
#include "Automated.h"
#endif  /* CUNIT_USE_BASIC */


#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <ucos.h>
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

#include "rum.h"
#include "rum_common.h"
#include "rum_protocol.h"
#include "rum_vnc.h"
#include "rum_config.h"
#include "rum_task.h"
#include "rum_service.h"
#include "rum_ip.h"
#include "vnc_if.h"
#include <fcntl.h>
#include <unistd.h>
#include "rum_test.h"
#include <nds/xnet.h>



OS_EVENT* g_RUM_debug_sem;
extern SSM_UPNP_DeviceHdl my_device_handle;
extern SSM_UPNP_ServiceHdl my_service_handle;
extern SSM_UPNP_ServiceHdl my_listener_handle;

VNC_IF_SessionID vncifsessionId;
VNC_IF_KeyEvents vncKeyEventD = { 1, 0xAABB};
VNC_IF_KeyEvents vncKeyEventU = { 0, 0xAABB};


#define RUM_MAX_PAYLOAD_SIZE       (255)

static  MEMMAN_API_MemoryPoolHandle *xml_mempool_handle;
static  SYSTEMUTIL_CTX_Context       xml_context_handle;


extern void TEST_RUM_VNCKeyEventCallback(VNC_IF_SessionID *session_id, VNC_IF_KeyEvents *vnc_keyevents);
extern setMyVNCRetStatus(SYSTEM_STATUS my_stat);
extern setMyVNCServerStatus(VNC_STATUS my_stat);
extern setMyVNCServerStatusRet(SYSTEM_STATUS my_stat);

/*********************** Utility Test Functions *******************************/

void* xmlTest_Malloc(uint32_t size)
{
    uint32_t i = 0U;
    if (size > 4096U)
    {
        size /= i;  /* Core dump here to analyse the Call Stack */
    }
    return MEMMAN_API_AllocStaticP(xml_mempool_handle, size);
}


SYSTEM_STATUS xmlTest_Free(void *ptr)
{
    int i = 0;
    if (ptr == NULL)
    {
        ptr =(void *)(i/ i);  /* Core dump here to analyse the Call Stack */
    }
    return MEMMAN_API_FreeStaticP(xml_mempool_handle, ptr);
}


int xmlTest_PrintMsg(char *msg)
{
    printf("%s", msg);
    return 0;
}


int xmlTest_PrintErr(char *msg)
{
    printf("%s", msg);
    return 0;
}

SYSTEM_STATUS testStartService(void)
{
	SYSTEM_STATUS ret_status = 0;
	ret_status = RUM_HandleCreateService();
	CU_ASSERT_EQUAL(ret_status,RUM_SERVICE_STATUS_OK); 
	return ret_status;
}

SYSTEM_STATUS testStopService(void)
{
	SYSTEM_STATUS ret_status = 0;
	ret_status = RUM_HandleDestroyService();
	CU_ASSERT_EQUAL(ret_status,RUM_SERVICE_STATUS_OK);
	return ret_status;
}

int testHandleCreateService(bool successCase)
{
	int ret = 0;
	if (successCase)
	{
		setReturnStatus(SSM_STATUS_OK);
		CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK,RUM_HandleCreateService());
	}
	else
	{
		setReturnStatus(SSM_STATUS_OK + 10);
		CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_NOT_OK, RUM_HandleCreateService());
	}
	return ret;
}

int testHandleDestroyService(bool successCase)
{
	int ret = 0;
	if (successCase)
	{
		setReturnStatus(SSM_STATUS_OK);
		CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK ,RUM_HandleDestroyService());
	}
	else
	{
		setReturnStatus(SSM_STATUS_OK + 10);
		CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_NOT_OK,RUM_HandleDestroyService());
	}
	return ret;
}

int testHandleStartProtocol(bool successCase, VNC_IF_SERVER_STATUS sstat)
{
	int ret = 0;
	setMyVNCServerStatus(sstat);
	/*NOTE: THIS INTERNALLY TESTS RUM_VNCHandleStart */
	if (successCase)
	{
		setMyVNCRetStatus(VNC_IF_STATUS_OK);
		setMyVNCServerStatusRet(VNC_IF_STATUS_OK);
		switch(sstat)
		{
		
		case VNC_IF_SERVER_INITIALIZED :
		case VNC_IF_SERVER_STOPPED	  :
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_OK,RUM_HandleStartProtocol());
			break;
		case VNC_IF_SERVER_RUNNING :	  
		case VNC_IF_SERVER_CONNECTED :  
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_OK,RUM_HandleStartProtocol());
			break;
		case VNC_IF_SERVER_STATUS_UNDEF :
		case VNC_IF_SERVER_TERMINATED : 
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStartProtocol());
			break;
		}

	}
	else
	{
		setMyVNCServerStatusRet(VNC_IF_STATUS_OK); 
		setMyVNCRetStatus(VNC_IF_STATUS_NOT_OK); /*Only VNC_IF_START returns error*/
		switch(sstat)
		{
		
		case VNC_IF_SERVER_INITIALIZED :
		case VNC_IF_SERVER_STOPPED	  :
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStartProtocol());
			break;
		case VNC_IF_SERVER_RUNNING :	  
		case VNC_IF_SERVER_CONNECTED :  
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_OK,RUM_HandleStartProtocol());
			break;
		case VNC_IF_SERVER_STATUS_UNDEF :
		case VNC_IF_SERVER_TERMINATED : 
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStartProtocol());
			break;	
			
		}


		setMyVNCServerStatusRet(VNC_IF_STATUS_NOT_OK);  /*VNC_IF_GetServerStatus itself returns error*/
		setMyVNCRetStatus(VNC_IF_STATUS_OK); 
		switch(sstat)
		{
		
		case VNC_IF_SERVER_INITIALIZED :
		case VNC_IF_SERVER_STOPPED	  :
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStartProtocol());
			break;
		case VNC_IF_SERVER_RUNNING :	  
		case VNC_IF_SERVER_CONNECTED :  
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStartProtocol());
			break;
		case VNC_IF_SERVER_STATUS_UNDEF :
		case VNC_IF_SERVER_TERMINATED : 
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStartProtocol());
			break;
		}
	}
	return ret;
}

int testHandleStopProtocol(bool successCase, VNC_IF_SERVER_STATUS sstat)
{
	int ret = 0;
	/*NOTE: THIS INTERNALLY TESTS RUM_VNCHandleStop*/	
	setMyVNCServerStatus(sstat);
	setMyVNCServerStatusRet(VNC_IF_STATUS_OK);
	if (successCase)
	{
		setMyVNCRetStatus(VNC_IF_STATUS_OK);
		switch(sstat)
		{
		case VNC_IF_SERVER_INITIALIZED :
		case VNC_IF_SERVER_STOPPED	  :
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_OK,RUM_HandleStopProtocol());
			break;
		case VNC_IF_SERVER_RUNNING :	  
		case VNC_IF_SERVER_CONNECTED :  
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_OK,RUM_HandleStopProtocol());
			break;
		case VNC_IF_SERVER_STATUS_UNDEF :
		case VNC_IF_SERVER_TERMINATED : 
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStopProtocol());
			break;
		}
	}
	else
	{
		setMyVNCRetStatus(VNC_IF_STATUS_NOT_OK);
		setMyVNCServerStatusRet(VNC_IF_STATUS_OK);
		switch(sstat)
		{
		case VNC_IF_SERVER_INITIALIZED :
		case VNC_IF_SERVER_STOPPED	  :
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_OK,RUM_HandleStopProtocol());
			break;
		case VNC_IF_SERVER_RUNNING :	  
		case VNC_IF_SERVER_CONNECTED :  
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStopProtocol());
			break;		
		case VNC_IF_SERVER_STATUS_UNDEF :
		case VNC_IF_SERVER_TERMINATED : 
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStopProtocol());
			break;
		}

		setMyVNCRetStatus(VNC_IF_STATUS_OK);
		setMyVNCServerStatusRet(VNC_IF_STATUS_NOT_OK);
		switch(sstat)
		{
		case VNC_IF_SERVER_INITIALIZED :
		case VNC_IF_SERVER_STOPPED	  :
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStopProtocol());
			break;
		case VNC_IF_SERVER_RUNNING :	  
		case VNC_IF_SERVER_CONNECTED :  
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStopProtocol());
			break;		
		case VNC_IF_SERVER_STATUS_UNDEF :
		case VNC_IF_SERVER_TERMINATED : 
			CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK,RUM_HandleStopProtocol());
		}
					
	}
	return ret;
}


int testUPNPStartStatus(bool successCase)
{
	int ret = 0;
	if (successCase)
	{
		ret = testHandleCreateService(true);
		if ((ret != 0) && (RUM_SERVICE_STATUS_OK != RUM_UPNP_UpdateStatus(true)))
		{
			ret = 1;
		}
		else
		{
			ret = 0;
		}
	}
	else
	{
		if ((ret != 0) && (RUM_SERVICE_STATUS_NOT_OK != RUM_UPNP_UpdateStatus(true)))
		{
			ret = 1;
		}
		else
		{
			ret = 0;
		}	
	}
	return ret;
}


int testUPNPStopStatus(bool successCase)
{
	int ret = 0;
	if (successCase)
	{
		ret = testHandleDestroyService(true);
		if ((ret != 0) && (RUM_SERVICE_STATUS_OK != RUM_UPNP_UpdateStatus(true)))
		{
			ret = 1;
		}
		else
		{
			ret = 0;
		}
	}
	else
	{
		if ((ret != 0) && (RUM_SERVICE_STATUS_NOT_OK != RUM_UPNP_UpdateStatus(true)))
		{
			ret = 1;
		}
		else
		{
			ret = 0;
		}	
	}
	return ret;
}


int testcaseReadConfig(bool successCase)
{
	/*TEST CONFIG FILE READ  ALL VALUES POPULATED   rum.cfg*/
	int ret = 0;

	if (successCase)
	{
		CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK,RUM_ConfigRead());
	}
	else
	{
		printf("Cannot only check from code flow as name is defined in rum_common.h an we cannot override it\n");
	}
	return ret;

		
}


int testGetConfigValue(bool successCase)
{
	int ret_stat = 0;
	int *intVal = NULL;
	int *charVal = NULL;
	bool *boolVal = NULL;
	if (successCase)
	{
		ret_stat = testcaseReadConfig(true);
		CU_ASSERT_EQUAL(ret_stat,0)
		if (0 == ret_stat)
		{
			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_NOT_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_UNDEF,(void **)&intVal))
			CU_ASSERT_PTR_EQUAL(intVal,NULL);

			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_UIID,(void **)&charVal))
			CU_ASSERT_PTR_NOT_EQUAL(charVal,NULL);
			CU_ASSERT_STRING_EQUAL(charVal,"4560-9876-1265-8758");

			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_UINAME,(void **)&charVal))
			CU_ASSERT_PTR_NOT_EQUAL(charVal,NULL);
			CU_ASSERT_STRING_EQUAL(charVal,"UI");

			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_UIDESC,(void **)&charVal))
			CU_ASSERT_PTR_NOT_EQUAL(charVal,NULL);
			CU_ASSERT_STRING_EQUAL(charVal,"DESCRIPTION UI");

			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_UI_APP_ID,(void **)&charVal))
			CU_ASSERT_PTR_NOT_EQUAL(charVal,NULL);
			CU_ASSERT_STRING_EQUAL(charVal,"10");

			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_UIPROTO_NAME,(void **)&charVal))
			CU_ASSERT_PTR_NOT_EQUAL(charVal,NULL);
			CU_ASSERT_STRING_EQUAL(charVal,"VNC");

			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_FRAME_BUFFER_SUPPORT,(void **)&boolVal))
			CU_ASSERT_PTR_NOT_EQUAL(boolVal,NULL);
			CU_ASSERT_FALSE(*boolVal);

			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_KEY_SUPPORT,(void **)&boolVal))
			CU_ASSERT_PTR_NOT_EQUAL(boolVal,NULL);
			CU_ASSERT_TRUE(*boolVal);

			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_AUTH,(void **)&boolVal))
			CU_ASSERT_PTR_NOT_EQUAL(boolVal,NULL);
			CU_ASSERT_FALSE(*boolVal);

			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_MAX_CONN,(void **)&intVal))
			CU_ASSERT_PTR_NOT_EQUAL(intVal,NULL);
			CU_ASSERT_EQUAL(*intVal,2);


			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_TIMEOUT,(void **)&intVal))
			CU_ASSERT_PTR_NOT_EQUAL(intVal,NULL);
			CU_ASSERT_EQUAL(*intVal,-1);	
			ret_stat = 0;
		}
		else
		{
			ret_stat = 1;
		}
	}
	else
	{
		ret_stat = testcaseReadConfig(true);
		CU_ASSERT_EQUAL(ret_stat,0)
		if (0 == ret_stat)
		{
			/*One case is sufficient as it should return not ok irrespective of passed type*/
			CU_ASSERT_EQUAL(RUM_CONFIG_STATUS_NOT_OK ,RUM_ConfigGetValue(RUM_CONFIG_TYPE_UNDEF,(void **)&intVal))
			CU_ASSERT_PTR_EQUAL(intVal,NULL);
			ret_stat = 0;
		}
		else
		{
			ret_stat = 1;
		}
	}
	return ret_stat;
}

RUM_STATUS testStateHandler(RemoteUIState rstate, RemoteUIEvents rEvents, void *event_payload, uint32_t pLen)
{
	RUM_STATUS ret_status = 0;
	if (rstate == RUM_STATE_STOPPED)
	{
		ret_status = Test_StopStateHandler(rEvents,event_payload,pLen);
	}
	else if (rstate == RUM_STATE_RUNNING)
	{
		ret_status = Test_RunningStateHandler(rEvents,event_payload,pLen);
	}	
	return ret_status;
}

void testcase1(void)
{
	/*Simple start service*/
	RUM_STATUS ret_status = RUM_SERVICE_STATUS_NOT_OK;
	ret_status = testStartService();
	CU_ASSERT_EQUAL(ret_status, RUM_SERVICE_STATUS_OK)
	return;
}

void testcase2(void)
{
	/*Simple stop service*/
	
	RUM_STATUS ret_status = RUM_SERVICE_STATUS_NOT_OK;
	ret_status = testStopService();
	CU_ASSERT_EQUAL(ret_status, RUM_SERVICE_STATUS_OK)
	return;	
}



void testcase3(void)
{
	/*TEST READING CONFIG FILE  (file open only) */
	CU_ASSERT_EQUAL(testcaseReadConfig(true),0);
	return;		
		
}

void testcase4(void)
{
	/*TEST READING CONFIG FILE  - check config values  success case*/
	CU_ASSERT_EQUAL(testGetConfigValue(true),0);
	
	return;		
		
}

void testcase5(void)
{
	/*TEST READING CONFIG FILE  - check config values  fail case*/
	CU_ASSERT_EQUAL(testGetConfigValue(true),0);
	
	return;		
		
}

#if 0
void testcase5(void)
{
	/*TEST GETTING HANDLE START PROTOCOL WHEN VNC RETURNS SUCCESS*/
	CU_ASSERT_EQUAL(testHandleStartProtocol(true, VNC_IF_SERVER_STATUS_UNDEF),0);	
	CU_ASSERT_EQUAL(testHandleStartProtocol(true, VNC_IF_SERVER_INITIALIZED),0);	
	CU_ASSERT_EQUAL(testHandleStartProtocol(true, VNC_IF_SERVER_RUNNING),0);	
	CU_ASSERT_EQUAL(testHandleStartProtocol(true, VNC_IF_SERVER_CONNECTED),0);	
	CU_ASSERT_EQUAL(testHandleStartProtocol(true, VNC_IF_SERVER_STOPPED),0);	
	CU_ASSERT_EQUAL(testHandleStartProtocol(true, VNC_IF_SERVER_TERMINATED),0);	

	return;	
}	
#endif
void testcase6(void)
{
	/*TEST GETTING HANDLE START PROTOCOL WHEN VNC RETURNS FAIL*/
	CU_ASSERT_EQUAL(testHandleStartProtocol(false, VNC_IF_SERVER_STATUS_UNDEF),0);	
	CU_ASSERT_EQUAL(testHandleStartProtocol(false, VNC_IF_SERVER_INITIALIZED),0);	
	CU_ASSERT_EQUAL(testHandleStartProtocol(false, VNC_IF_SERVER_RUNNING),0);	
	CU_ASSERT_EQUAL(testHandleStartProtocol(false, VNC_IF_SERVER_CONNECTED),0);	
	CU_ASSERT_EQUAL(testHandleStartProtocol(false, VNC_IF_SERVER_STOPPED),0);	
	CU_ASSERT_EQUAL(testHandleStartProtocol(false, VNC_IF_SERVER_TERMINATED),0);	
	return;	
}	

void testcase7(void)
{
	/*TEST GETTING HANDLE STOP PROTOCOL WHEN VNC RETURNS SUCCESS*/
	CU_ASSERT_EQUAL(testHandleStopProtocol(true, VNC_IF_SERVER_STATUS_UNDEF),0);	
	CU_ASSERT_EQUAL(testHandleStopProtocol(true, VNC_IF_SERVER_INITIALIZED),0);	
	CU_ASSERT_EQUAL(testHandleStopProtocol(true, VNC_IF_SERVER_RUNNING),0);	
	CU_ASSERT_EQUAL(testHandleStopProtocol(true, VNC_IF_SERVER_CONNECTED),0);	
	CU_ASSERT_EQUAL(testHandleStopProtocol(true, VNC_IF_SERVER_STOPPED),0);	
	CU_ASSERT_EQUAL(testHandleStopProtocol(true, VNC_IF_SERVER_TERMINATED),0);
	return;	
}	

void testcase8(void)
{
	/*TEST GETTING HANDLE STOP PROTOCOL WHEN VNC RETURNS FAIL*/
	CU_ASSERT_EQUAL(testHandleStopProtocol(false, VNC_IF_SERVER_STATUS_UNDEF),0);	
	CU_ASSERT_EQUAL(testHandleStopProtocol(false, VNC_IF_SERVER_INITIALIZED),0);	
	CU_ASSERT_EQUAL(testHandleStopProtocol(false, VNC_IF_SERVER_RUNNING),0);	
	CU_ASSERT_EQUAL(testHandleStopProtocol(false, VNC_IF_SERVER_CONNECTED),0);	
	CU_ASSERT_EQUAL(testHandleStopProtocol(false, VNC_IF_SERVER_STOPPED),0);	
	CU_ASSERT_EQUAL(testHandleStopProtocol(false, VNC_IF_SERVER_TERMINATED),0);
	return;	

	return;	
}

void testcase9(void)
{
	/*TEST GETTING HANDLE START PROTOCOL WHEN SSM RETURNS SUCCESS*/
	CU_ASSERT_EQUAL(testHandleCreateService(true),0);
	return;	
}	

void testcase10(void)
{
	/*TEST GETTING HANDLE START SERVICE WHEN SSM RETURNS FAIL*/
	CU_ASSERT_EQUAL(testHandleCreateService(false),0);
	return;	
}

void testcase11(void)
{
	/*TEST GETTING HANDLE STOP SERVICE WHEN SSM RETURNS SUCCESS*/
	CU_ASSERT_EQUAL(testHandleDestroyService(true),0);
	return;	
}	

void testcase12(void)
{
	/*TEST GETTING HANDLE STOp SERVICE WHEN SSM RETURNS FAIL*/
	CU_ASSERT_EQUAL(testHandleDestroyService(false),0);
	return;	
}

void testcase13(void)
{
	/*TEST STOP STATE HADNLER  - ONLY RUM_EV_CREATE_SERVICE handled in stop state. */
	setReturnStatus(SSM_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_STOPPED,RUM_EV_CREATE_SERVICE,NULL,0));
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK ,testStateHandler(RUM_STATE_STOPPED,RUM_EV_SSM_UPNP_STATUS,NULL,0));
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , testStateHandler(RUM_STATE_STOPPED,RUM_EV_GET_COMPATIBLE_UIS,NULL,0));		
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , testStateHandler(RUM_STATE_STOPPED,RUM_EV_SEND_FRAME_UPDATE,NULL,0));
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , testStateHandler(RUM_STATE_STOPPED,RUM_EV_FRAME_BUFFER_PARAM_CHANGE,NULL,0));
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , testStateHandler(RUM_STATE_STOPPED,RUM_EV_UPDATE_DIRTY_RECT,NULL,0));

	setReturnStatus(SSM_STATUS_OK + 10);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , testStateHandler(RUM_STATE_STOPPED,RUM_EV_CREATE_SERVICE,NULL,0));
}

void testcase14(void)
{
	/*TEST RUNNING STATE HADNLER RUM_EV_CREATE_SERVICE*/
	char              event_payload[RUM_MAX_PAYLOAD_SIZE];
	uint32_t          payload_size = RUM_MAX_PAYLOAD_SIZE;	
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_CREATE_SERVICE,&event_payload,payload_size));
}

void testcase15(void)
{
	int ret = 1;
	char              event_payload[RUM_MAX_PAYLOAD_SIZE];
	uint32_t          payload_size = RUM_MAX_PAYLOAD_SIZE;	
	
	/*TEST RUNNING STATE HADNLER RUM_EV_DESTROY_SERVICE*/
	/* VNC server running, SSM returns sucess*/
	setMyVNCServerStatus(VNC_IF_SERVER_RUNNING);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	setReturnStatus(SSM_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_DESTROY_SERVICE,&event_payload,payload_size));

		/*TEST RUNNING STATE HADNLER RUM_EV_DESTROY_SERVICE*/
		/* VNC server CONNECTED, SSM returns sucess*/
	setMyVNCServerStatus(VNC_IF_SERVER_CONNECTED);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	setReturnStatus(SSM_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_DESTROY_SERVICE,&event_payload,payload_size));

		/*TEST RUNNING STATE HADNLER RUM_EV_DESTROY_SERVICE*/
		/* VNC server STOPPED, SSM returns sucess*/ /*Same applies for other states as well*/
	setMyVNCServerStatus(VNC_IF_SERVER_STOPPED);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	setReturnStatus(SSM_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_DESTROY_SERVICE,&event_payload,payload_size));

		/*TEST RUNNING STATE HADNLER RUM_EV_DESTROY_SERVICE*/
		/* VNC server ANYTHING but VNC return status error , SSM returns sucess*/ /*Same applies for other states as well*/
	setMyVNCServerStatus(VNC_IF_SERVER_STOPPED);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	setReturnStatus(SSM_STATUS_OK);
	/*Check against OK because VNC may not be stopped due to some error , but we can still disable UPnp*/
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_DESTROY_SERVICE,&event_payload,payload_size));

		/*TEST RUNNING STATE HADNLER RUM_EV_DESTROY_SERVICE*/
		/* VNC server RUNNINg, SSM returns FAIL*/ /*Same applies for other states as well*/
	setMyVNCServerStatus(VNC_IF_SERVER_RUNNING);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	setReturnStatus(SSM_STATUS_OK + 10);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_DESTROY_SERVICE,&event_payload,payload_size));
	
}


void testcase16(void)
{
	int ret = 1;
	RUM_UPNP_STATUS	upnpStatus = {0};
	
	/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP  AND  DOWN*/
	/* VNC server running, but VNC_IF_GetServerStatus returns error*/
	setMyVNCServerStatus(VNC_IF_SERVER_RUNNING);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	setMyVNCServerStatusRet(VNC_IF_STATUS_NOT_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK ,testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

	/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP  AND  DOWN*/
	/* VNC server running,*/

	setMyVNCServerStatus(VNC_IF_SERVER_RUNNING);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	setMyVNCServerStatusRet(VNC_IF_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK ,testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

	/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP DOWN*/
	/* VNC server connected,*/
	setMyVNCServerStatus(VNC_IF_SERVER_CONNECTED);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

	/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP DOWN*/
	/* VNC server stopped,*/ /*Same for other states*/
	setMyVNCServerStatus(VNC_IF_SERVER_STOPPED);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

	/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP DOWN*/
	/* VNC server initialized,*/ /*Same for other states*/
	setMyVNCServerStatus(VNC_IF_SERVER_STOPPED);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

	/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP DOWN*/
	/* VNC server initialized,*/ /*Same for other states*/
	setMyVNCServerStatus(VNC_IF_SERVER_TERMINATED);
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

	/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP DOWN*/
	/* VNC server ANYTHING, but VNC return status error,*/ /*Same for other states*/
	setMyVNCServerStatus(VNC_IF_SERVER_STOPPED);
	setMyVNCRetStatus(VNC_IF_STATUS_NOT_OK);
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)))

	upnpStatus.upnp_flag = true;
	if (ret == 0)
	{
		/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP UP*/
		/* VNC server connected,*/
		setMyVNCServerStatus(VNC_IF_SERVER_CONNECTED);
		setMyVNCRetStatus(VNC_IF_STATUS_OK);
		CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

		/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP UP*/
		/* VNC server connected,*/
		setMyVNCServerStatus(VNC_IF_SERVER_RUNNING);
		setMyVNCRetStatus(VNC_IF_STATUS_OK);
		CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

		/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP UP*/
		/* VNC server stopped,*/ /*Same for other states*/
		setMyVNCServerStatus(VNC_IF_SERVER_STOPPED);
		setMyVNCRetStatus(VNC_IF_STATUS_OK);
		CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

		/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP UP*/
		/* VNC server Initialized,*/ /*Same for other states*/
		setMyVNCServerStatus(VNC_IF_SERVER_INITIALIZED);
		setMyVNCRetStatus(VNC_IF_STATUS_OK);
		CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

		/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP UP*/
		/* VNC server terminated,*/ /*Same for other states*/
		setMyVNCServerStatus(VNC_IF_SERVER_TERMINATED);
		setMyVNCRetStatus(VNC_IF_STATUS_OK);
		CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));

		/*TEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP UP*/
		/* VNC server ANYTHING, but VNC return status error,*/ /*Same for other states*/
		setMyVNCServerStatus(VNC_IF_SERVER_STOPPED);
		setMyVNCRetStatus(VNC_IF_STATUS_OK);
		CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , testStateHandler(RUM_STATE_RUNNING,RUM_EV_SSM_UPNP_STATUS,&upnpStatus,sizeof(upnpStatus)));
	}

}

void testcase17(void)
{
	uint32_t wrfd = 0;
	uint32_t orgwrfd = 0;
	int ret = 0;
	/*TEST RUM_ServiceGetWriteFD*/
	RUM_ServiceGetWriteFD(&orgwrfd);
	RUM_ServiceSetWriteFD(10);
	CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_NOT_OK , RUM_ServiceGetWriteFD(NULL));
	CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK , RUM_ServiceGetWriteFD(&wrfd));
	CU_ASSERT_EQUAL(wrfd , 10); /*Check against set value*/

	/*Reset back to orginal fd*/
	RUM_ServiceSetWriteFD(orgwrfd);
		
}


void testcase18(void)
{
	SSM_UPNP_ServiceHdl shndl = 0;
	int ret = 0;
	/*TEST RUM_ServiceGetServiceHandle*/
	TEST_RUM_ServiceHandle(10);
	CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_NOT_OK ,RUM_GetServiceHandle(NULL));
	CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK , RUM_GetServiceHandle(&shndl));
	CU_ASSERT_EQUAL(shndl , 10); /*Check against set value*/
}

void testcase19(void)
{
	SSM_UPNP_ListenerHdl shndl = 0;
	int ret = 0;

	
	/*TEST RUM_GetListenerHandle*/
	TEST_RUM_ListenerHandle(10);
	CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_NOT_OK , RUM_GetListenerHandle(NULL));
	CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK , RUM_GetListenerHandle(&shndl));
	CU_ASSERT_EQUAL(shndl , 10); /*Check against set value*/
		
}

void testcase20(void)
{
	/*TEST RUM_FIFO_Write*/
	  
	  int32_t wrfd = 0, ret = 0;;
	  RUM_KeyEvents rkey = {true, 0x4000,RUM_KEY_TYPE_CDI_COOKED};
	  CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK ,RUM_ServiceGetWriteFD(&wrfd));
	  CU_ASSERT_EQUAL(RUM_FIFO_STATUS_NOT_OK , RUM_FIFO_Write(0,&rkey, sizeof(rkey)));
	  CU_ASSERT_EQUAL(RUM_FIFO_STATUS_NOT_OK , RUM_FIFO_Write(wrfd,&rkey, 0));
	  CU_ASSERT_EQUAL(RUM_FIFO_STATUS_NOT_OK , RUM_FIFO_Write(wrfd,NULL, 10));
	  CU_ASSERT_EQUAL(RUM_FIFO_STATUS_OK , RUM_FIFO_Write(wrfd,&rkey, sizeof(rkey)));
}


void testcase21(void)
{
	int ret = 0;
	/*TEST RUM_RunningStateEventHandler RUM_EV_HANDLE_KEY_EVENT*/
	RUM_KeyEvents rkey = {true, 0x4000,RUM_KEY_TYPE_CDI_COOKED};
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_OK ,Test_RunningStateHandler(RUM_EV_HANDLE_KEY_EVENT,&rkey,sizeof(rkey)));
	CU_ASSERT_EQUAL(RUM_TASK_STATUS_NOT_OK , Test_RunningStateHandler(RUM_EV_HANDLE_KEY_EVENT,&rkey,0));
}

void testcase22(void)
{
	/*TEST RUM_FIFO_Open/ Close*/
	int ret = 0;
	int32_t wrfd = 0;
	CU_ASSERT_EQUAL(RUM_FIFO_STATUS_NOT_OK , RUM_FIFO_Open(NULL, &wrfd));
	CU_ASSERT_EQUAL(RUM_FIFO_STATUS_NOT_OK , RUM_FIFO_Open("/nds/invalid",&wrfd));
	CU_ASSERT_EQUAL(RUM_FIFO_STATUS_NOT_OK , RUM_FIFO_Open("/tmp/nds/external_input", NULL));
	CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK , RUM_ServiceGetWriteFD(&wrfd)); /*FIFO open success case alreay executed on init. SO we cannot test it again. SO test close only.*/
	CU_ASSERT_NOT_EQUAL(wrfd ,0);
	CU_ASSERT_NOT_EQUAL(wrfd ,-1);
	CU_ASSERT_EQUAL(RUM_FIFO_STATUS_NOT_OK , RUM_FIFO_Close(0));
	CU_ASSERT_EQUAL(RUM_FIFO_STATUS_OK , RUM_FIFO_Close(wrfd));
}
	
void testcase23(void)
{
	int ret = 0;
	/*TEST RUM_RegisterProtocolCallbacks  NOTE: INTERNALLY TESTS RUM_VNCRegisterProtocolCallbacks*/
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_OK , RUM_RegisterProtocolCallbacks());

	setMyVNCRetStatus(VNC_IF_STATUS_NOT_OK);
	CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK ,RUM_RegisterProtocolCallbacks());
}

void testcase24(void)
{
	int ret = 0;
	/*TEST RUM_InitProtocolParameters  NOTE: INTERNALLY TESTS RUM_VNCInitProtocolParameters*/
	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_OK ,RUM_InitProtocolParameters());
	setMyVNCRetStatus(VNC_IF_STATUS_NOT_OK);
	CU_ASSERT_EQUAL(RUM_PROTOCOL_STATUS_NOT_OK , RUM_InitProtocolParameters());

}

#if 0
void testcase25(void)
{
	int ret = 0;
	XNetIfName ifaceName = {0};
	/*test RUM_IPGetDefaultInterfaceName*/
	CU_ASSERT_EQUAL(RUM_IP_STATUS_OK , RUM_IPGetDefaultInterfaceName(ifaceName,6));
	CU_ASSERT_STRING_EQUAL(ifaceName, "eth0");
}
#endif
void testcase26()
{
	int ret = 0;
	RUM_URIList rList[RUM_MAX_IP_PER_INTERFACE];
	uint8_t numURI = 0;
	
	CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK , TEST_RUM_GetURI(rList,&numURI));
	
}

void testcase27()
{
	/*TEST RUM_GetCompatibleUIs NULL inputs*/
	int ret = 0;
	CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_NOT_OK, RUM_GetCompatibleUIs(NULL, NULL, NULL, NULL));
		
}

void testcase28()
{
	/*TEST RUM_GetCompatibleUIs. Input action_request is empty */
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "..test/inc/config/inputProfile.xml";
	char *oString = "";
	SYSTEMUTIL_XML_Document_t l_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t o_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	setReturnStatus(SSM_STATUS_OK);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o_doc,xml_context_handle);
	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("*****ERROR CREATING DOCUMENT AT START OF TEST CASE\n");
	}
	{
		uint32_t xyz= 0;	
		l_status = RUM_GetCompatibleUIs((SYSTEMUTIL_XML_Node_t)l_doc,(SYSTEMUTIL_XML_Node_t)o_doc,&xyz,"GetCompatibleUIs");
		CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK,l_status);
		oString = SYSTEMUTIL_XML_DocumenttoString(o_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
	}
}

void testcase29()
{
	/*TEST RUM_GetCompatibleUIs. Input action_request is not empty, but read from file and has VNC protocol in listing (inputprofile.xml ) */
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/inputProfile.xml";
	char *oString = "";
	SYSTEMUTIL_XML_Document_t l_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t o_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	setReturnStatus(SSM_STATUS_OK);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o_doc,xml_context_handle);
	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("*****ERRO CREATING DOCUMENT AT START OF TEST CASE\n");
	}
	
	l_status = SYSTEMUTIL_XML_LoadDocument(xml_file_ptr, &l_doc, xml_context_handle);
	{
		char * p = NULL;
	
        p = SYSTEMUTIL_XML_PrintDocument(l_doc);
        if (p != NULL)
        {
            printf("Service description XML for service(%s) is %s\n", l_doc, p);
        }
        SYSTEMUTIL_XML_FreeDOMString(p, xml_context_handle);
        p = NULL;

		
	}


	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("COULD NOT READ inputProfile.xml   status 0x%x\n",l_status);
	}
	else
	{
		uint32_t xyz= 0;	
		l_status = RUM_GetCompatibleUIs((SYSTEMUTIL_XML_Node_t)l_doc,(SYSTEMUTIL_XML_Node_t)o_doc,&xyz,"GetCompatibleUIs");
		CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK,l_status);
		oString = SYSTEMUTIL_XML_DocumenttoString(o_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
	}
}


void testcase30()
{
	/*TEST RUM_GetCompatibleUIs. Input action_request is not empty, but read from file and doesn't have VNC protocol in listing (inputprofile_noVNC.xml ) */
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/inputProfile_noVNC.xml";
	char *oString = "";
	SYSTEMUTIL_XML_Document_t l_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t o_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	setReturnStatus(SSM_STATUS_OK);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o_doc,xml_context_handle);
	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("*****ERRO CREATING DOCUMENT AT START OF TEST CASE\n");
	}
	l_status = SYSTEMUTIL_XML_LoadDocument(xml_file_ptr, &l_doc, xml_context_handle);		
	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("COULD NOT READ inputProfile.xml   status 0x%x\n",l_status);
	}
	else
	{
		uint32_t xyz= 0;	
		l_status = RUM_GetCompatibleUIs((SYSTEMUTIL_XML_Node_t)l_doc,(SYSTEMUTIL_XML_Node_t)o_doc,&xyz,"GetCompatibleUIs");
		CU_ASSERT_EQUAL(RUM_SERVICE_STATUS_OK,l_status);
		oString = SYSTEMUTIL_XML_DocumenttoString(o_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		
	}
}

int initRUMSuite(void)
{
    
	int ret = 0, fifo_ReadFD;
    g_RUM_debug_sem = OSSemCreate(1);
	SYSTEM_STATUS lstatus = SYSTEM_STATUS_OK;

    printf("initRUMSuite\r\n");

	setMyVNCRetStatus(VNC_IF_STATUS_OK);
	ret = mkfifo("/tmp/nds/external_input",S_IRWXU);
	if (ret != 0)
	{
		printf("******Error creating fifo\n");
	}
	else
	{
		/*Open for read, else open for write will fail*/
		fifo_ReadFD = open("/tmp/nds/external_input",(unsigned int)O_RDONLY | (unsigned int)O_NONBLOCK); 
		if (fifo_ReadFD > 0)
		{
			printf("Success in opening for READ\n");
		}
		else
		{
			printf("Fail in reading for read %d\n",fifo_ReadFD);
		}


	MEMMAN_API_Init();
    if(MEMMAN_API_STATUS_OK == MEMMAN_API_MemoryPoolCreateFixedSizeP(&xml_mempool_handle, "SysXML", NULL, 4096U))
    {
        printf("Memory Pool Created successfully... [XML Memory pool handle: %d]", xml_mempool_handle);
    }
    else
    {
        printf("\r\nSysXML:LOG: Failed to create XML Memory Pool... [status:%d]\r\n");
    }


    /* Create SYSTEMUTIL context */
    lstatus = SYSTEMUTIL_CTX_ContextCreate(&xml_context_handle, xmlTest_Malloc, xmlTest_Free, xmlTest_PrintMsg, xmlTest_PrintErr);
    if(SYSTEMUTIL_STATUS_OK == lstatus)
    {
        printf("Created System Context successfully... [XML Context handle: %d]", xml_context_handle);
    }
    else
    {
        printf("Failed to create XML's System Context...[status:%d]", lstatus);
    }		

	if(SYSTEMUTIL_STATUS_OK == lstatus)
	{

		RUM_API_RunLevelRequest(RUM_RUN_LEVEL_START,0);
		printf("RUM_RUN_LEVEL_START done\n");
		RUM_API_RunLevelRequest(RUM_RUN_LEVEL_INITIALISE,0);
		printf("RUM_RUN_LEVEL_INIT done\n");
		RUM_API_RunLevelRequest(RUM_RUN_LEVEL_PREPARE,0);
		printf("RUM_RUN_LEVEL_PREPARE done\n");
		RUM_API_RunLevelRequest(RUM_RUN_LEVEL_ACTIVE,0);
		printf("RUM_RUN_LEVEL_ACTIVE done\n");   
	}
	}

    return 0;
}


int termRUMSuite(void)
{
	 RUM_CMC_Terminate();

     return 0;
}



int32_t Add_TestCases(CU_pSuite pSuite)
{
    int test_status = 0;
	printf("HERE\n");
    do 
    {
        /* General API Interfaces test */
        if (NULL == CU_add_test(pSuite, "\nTest Start Service\n", testcase1))
        {
            break;
        }
		
        if (NULL == CU_add_test(pSuite, "\nTest Stop Service\n", testcase2))
		{
			break;
		}

        if (NULL == CU_add_test(pSuite, "\nTest Read Config (all details proper in config)\n", testcase3))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTest Read Config (Failure CasE)\n", testcase4))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST GETTING HANDLE START PROTOCOL WHEN VNC RETURNS SUCCESS\n", testcase5))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST GETTING HANDLE START PROTOCOL WHEN VNC RETURNS FAIL\n", testcase6))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST GETTING HANDLE STOP PROTOCOL WHEN VNC RETURNS SUCCESS\n", testcase7))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST GETTING HANDLE STOP PROTOCOL WHEN VNC RETURNS FAIL\n", testcase8))
		{
			break;
		}		
		if (NULL == CU_add_test(pSuite, "\nTEST GETTING HANDLE START PROTOCOL WHEN SSM RETURNS SUCCESS\n", testcase9))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST GETTING HANDLE START SERVICE WHEN SSM RETURNS FAIL\n", testcase10))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST GETTING HANDLE STOP SERVICE WHEN SSM RETURNS SUCCESS\n", testcase11))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST GETTING HANDLE STOp SERVICE WHEN SSM RETURNS FAIL\n", testcase12))
		{
			break;
		}		
		if (NULL == CU_add_test(pSuite, "\nTEST STOP STATE HANDLER  - ONLY RUM_EV_CREATE_SERVICE handled in stop state.\n", testcase13))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST RUNNING STATE HADNLER RUM_EV_CREATE_SERVICE\n", testcase14))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST RUNNING STATE HADNLER RUM_EV_STOP_SERVICE\n", testcase15))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST RUNNING STATE HADNLER RUM_EV_SSM_UPNP_STATUS UPNP AND DOWN\n", testcase16))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST RUM_ServiceGetWriteFD\n", testcase17))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "nTEST RUM_ServiceGetServiceHandle\n", testcase18))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST RUM_GetListenerHandle\n", testcase19))
		{
			break;
		}	
		if (NULL == CU_add_test(pSuite, "\nTEST RUM_FIFO_Write\n", testcase20))
		{
			break;
		}	
		if (NULL == CU_add_test(pSuite, "\nTEST RUM_RunningStateEventHandler RUM_EV_HANDLE_KEY_EVENT\n", testcase21))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST RUM_FIFO_Open and Close\n", testcase22))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST RUM_RegisterProtocolCallbacks  NOTE: INTERNALLY TESTS RUM_VNCRegisterProtocolCallbacks\n", testcase23))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\nTEST RUM_InitProtocolParameters  NOTE: INTERNALLY TESTS RUM_VNCInitProtocolParameters\n", testcase24))
		{
			break;
		}
#if 0
		if (NULL == CU_add_test(pSuite, "\ntest RUM_IPGetDefaultInterfaceName\n", testcase25))
		{
			break;
		}
#endif
		if (NULL == CU_add_test(pSuite, "\ntest RUM_GetURI\n", testcase26))
		{
			break;
		}
		if (NULL == CU_add_test(pSuite, "\ntest RUM_GetCompatibleUIs NULL inputs\n", testcase27))
		{
			break;
		}		
		if (NULL == CU_add_test(pSuite, "\ntest RUM_GetCompatibleUIs with No action_request xml. Should return all listing.\n", testcase28))
		{
			break;
		}		
		if (NULL == CU_add_test(pSuite, "\ntest RUM_GetCompatibleUIs with valid action_request xml, with VNC in profile. Should return all listing.\n", testcase29))
		{
			break;
		}		
		if (NULL == CU_add_test(pSuite, "\ntest RUM_GetCompatibleUIs with valid action_request xml, with no VNC in profile. Should return empty string\n", testcase30))
		{
			break;
		}		
        test_status = 0;
        
    }while(0);


    if(1 == test_status)
    {
        CU_cleanup_registry();
    }

    return (int32_t) CU_get_error(); 
}


int main()
{
    int cu_error_status = -1;
    CU_pSuite pSuite = NULL;
	do
	{
			if (CUE_SUCCESS != CU_initialize_registry())
			{					 
				cu_error_status = CU_get_error();		   
				break;
			}
			
			/* add a suite to the registry */
			pSuite = CU_add_suite("RUM Test Suite", initRUMSuite, termRUMSuite);
			if (NULL == pSuite)
			{		 
				CU_cleanup_registry();
				cu_error_status = CU_get_error();
				break;
			}
				
			/* add dlist tests to the suite */
			if (CUE_SUCCESS != Add_TestCases(pSuite))
			{
				cu_error_status = CU_get_error();
				break;
			}
			
#ifdef CUNIT_USE_BASIC
			CU_basic_run_tests();
#else   /* CUNIT_USE_BASIC */
	
			CU_automated_run_tests();
			CU_list_tests_to_file();
			CU_cleanup_registry();
	
#endif  /* CUNIT_USE_BASIC */
	
			cu_error_status = CU_get_error();
	
		} while(0);
	
		
		return cu_error_status ;
}




