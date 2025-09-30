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

#include <fcntl.h>
#include <unistd.h>
#include "ssm_upnp_device.h"
#include "ssm_upnp_common.h"
#include "memman_api.h"
#include "coredbg.h"
#include "api_upnp.h"
#include "umr.h"
#include "umr_rcs_priv.h"

extern SSM_UPNP_DeviceHdl my_device_handle;
extern SSM_UPNP_ServiceHdl my_service_handle;
extern SSM_UPNP_ServiceHdl my_listener_handle;

static  MEMMAN_API_MemoryPoolHandle *xml_mempool_handle;
static  SYSTEMUTIL_CTX_Context       xml_context_handle;

extern void AddLongToDescriptor(UBYTE *desc, ULONG value, USHORT* bytes_added);
extern void AddShortToDescriptor(UBYTE *desc, USHORT value, USHORT* bytes_added);
extern void AddByteToDescriptor(UBYTE *desc, UBYTE value, USHORT* bytes_added);

OS_EVENT * g_UMR_debug_sem;
UBYTE core_comp_id;
extern UBYTE lastSetCommand[50];
#define SLEEP_TIME 5

UBYTE test_status_updates[50] = {0}; /*No update descriptor currently goes above 50*/
UBYTE set_command_response[70] = {0}; /*No update descriptor currently goes above 50*/

void GenerateMutestatusUpdate(UBYTE muteval);
void GenerateVolumeDBstatusUpdate(SHORT vol);
void GenerateVolumeDBRangestatusUpdate(SHORT volmax, SHORT volmin);
void GenerateSetStatusResponse(ULONG err_status);

static void Get4bytes_from_Ulong(UBYTE *p, ULONG v);
static void Get2bytes_from_Ushort(UBYTE *p, USHORT v);
#ifdef TEST_UMR_RCS
extern void TEST_UMR_RCS_CommandAcceptanceTimerExpiry(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);
void TEST_UMR_RCS_LastChangeTimerExpiry(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);
#endif

extern MEMMAN_API_MemoryPoolHandle     *g_umr_pool_handle;
extern SYSTEMUTIL_CTX_Context g_umr_xml_ctx;
extern  SSM_UPNP_ServiceHdl g_rcs_service_handle;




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

void testUMR_RCS_ActionCB(char * action_name, char * xml_file_ptr)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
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
		printf("COULD NOT READ %s   status 0x%x\n",xml_file_ptr, l_status);
	}
	else
	{
		uint32_t xyz= 0;
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)action_name,(SYSTEMUTIL_XML_Node_t)l_doc,(SYSTEMUTIL_XML_Node_t)o_doc,&xyz);
		sleep(SLEEP_TIME);
		oString = SYSTEMUTIL_XML_DocumenttoString(o_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (l_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l_doc);
		}
		if (o_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o_doc);
		}
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
		}		
	}

}

void testUMR_RCS_ActionCB_SetAction(char * action_name, char * xml_file_ptr,UBYTE err_status, UBYTE genResp)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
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
		printf("COULD NOT READ %s   status 0x%x\n",xml_file_ptr, l_status);
	}
	else
	{
		uint32_t xyz= 0;
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)action_name,(SYSTEMUTIL_XML_Node_t)l_doc,(SYSTEMUTIL_XML_Node_t)o_doc,&xyz);
		sleep(SLEEP_TIME);
		if (genResp == 1)
		{
			GenerateSetStatusResponse(err_status);
			API_UMR_RCS_UpdateStatus(set_command_response);
			sleep(SLEEP_TIME);
		}
		else if (genResp == 2)  /*No response, but timer set expires*/
		{
			TEST_UMR_RCS_CommandAcceptanceTimerExpiry(g_rcs_comm_accp_alarm_handle,0);
			sleep(SLEEP_TIME);
		}
		else
		{
			/*genResp = 0 -- dont generate any response. This is for error cases where command is not sent to Engine itself*/
		}
		oString = SYSTEMUTIL_XML_DocumenttoString(o_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (l_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l_doc);
		}
		if (o_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o_doc);
		}
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
		}		
	}

}


void testUMR_RCS_ActionCB_SetActionSerialize(UBYTE err_status)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	char *oString = "";
	SYSTEMUTIL_XML_Document_t l1_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t o1_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
	SYSTEMUTIL_XML_Document_t l2_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t o2_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t l3_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t o3_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t l4_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t o4_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
	SYSTEMUTIL_XML_Document_t l5_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t o5_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
	SYSTEMUTIL_XML_Document_t l6_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t o6_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t l7_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	
	SYSTEMUTIL_XML_Document_t o7_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;	


	setReturnStatus(SSM_STATUS_OK);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l1_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o1_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l2_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o2_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l3_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o3_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l4_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o4_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l5_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o5_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l6_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o6_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l7_doc,xml_context_handle);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o7_doc,xml_context_handle);
	
	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("*****ERRO CREATING DOCUMENT AT START OF TEST CASE\n");
	}
	l_status = SYSTEMUTIL_XML_LoadDocument("../test/inc/config/SetVolDBVChan1.xml", &l1_doc, xml_context_handle);		
	l_status = SYSTEMUTIL_XML_LoadDocument("../test/inc/config/SetVolDBVChan2.xml", &l2_doc, xml_context_handle);		
	l_status = SYSTEMUTIL_XML_LoadDocument("../test/inc/config/SetVolDBVChan3.xml", &l3_doc, xml_context_handle);		
	l_status = SYSTEMUTIL_XML_LoadDocument("../test/inc/config/SetVolDBVChan4.xml", &l4_doc, xml_context_handle);		
	l_status = SYSTEMUTIL_XML_LoadDocument("../test/inc/config/SetMuteVChan.xml", &l5_doc, xml_context_handle);		
	l_status = SYSTEMUTIL_XML_LoadDocument("../test/inc/config/SetVolDBVChan5.xml", &l6_doc, xml_context_handle);		
	l_status = SYSTEMUTIL_XML_LoadDocument("../test/inc/config/SetVolDBVChan6.xml", &l7_doc, xml_context_handle);		
	
	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("COULD NOT READ \n", l_status);
	}
	else
	{
		uint32_t xyz= 0,abc = 0,aa=0,bb=0,cc=0,dd=0;
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)"SetVolumeDB",(SYSTEMUTIL_XML_Node_t)l1_doc,(SYSTEMUTIL_XML_Node_t)o1_doc,&xyz);
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)"SetVolumeDB",(SYSTEMUTIL_XML_Node_t)l2_doc,(SYSTEMUTIL_XML_Node_t)o2_doc,&abc);
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)"SetVolumeDB",(SYSTEMUTIL_XML_Node_t)l3_doc,(SYSTEMUTIL_XML_Node_t)o3_doc,&aa);
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)"SetVolumeDB",(SYSTEMUTIL_XML_Node_t)l4_doc,(SYSTEMUTIL_XML_Node_t)o4_doc,&bb);
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)"SetMute",(SYSTEMUTIL_XML_Node_t)l5_doc,(SYSTEMUTIL_XML_Node_t)o5_doc,&cc);
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)"SetVolumeDB",(SYSTEMUTIL_XML_Node_t)l6_doc,(SYSTEMUTIL_XML_Node_t)o6_doc,&dd);
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)"SetVolumeDB",(SYSTEMUTIL_XML_Node_t)l7_doc,(SYSTEMUTIL_XML_Node_t)o7_doc,&dd);
		sleep(SLEEP_TIME);
		GenerateSetStatusResponse(err_status);
		API_UMR_RCS_UpdateStatus(set_command_response);
		sleep(SLEEP_TIME);
		GenerateSetStatusResponse(err_status);
		API_UMR_RCS_UpdateStatus(set_command_response);
		sleep(SLEEP_TIME);
		GenerateSetStatusResponse(err_status);
		API_UMR_RCS_UpdateStatus(set_command_response);
		sleep(SLEEP_TIME);
		GenerateSetStatusResponse(err_status);
		API_UMR_RCS_UpdateStatus(set_command_response);
		sleep(SLEEP_TIME);
		GenerateSetStatusResponse(err_status);
		API_UMR_RCS_UpdateStatus(set_command_response);
		sleep(SLEEP_TIME);
		TEST_UMR_RCS_CommandAcceptanceTimerExpiry(g_rcs_comm_accp_alarm_handle,0);
		sleep(SLEEP_TIME);
		
		oString = SYSTEMUTIL_XML_DocumenttoString(o1_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
			oString = NULL;
		}		
		oString = SYSTEMUTIL_XML_DocumenttoString(o2_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
			oString = NULL;
		}		
		oString = SYSTEMUTIL_XML_DocumenttoString(o3_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
			oString = NULL;
		}		
		oString = SYSTEMUTIL_XML_DocumenttoString(o4_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
			oString = NULL;
		}		
		oString = SYSTEMUTIL_XML_DocumenttoString(o5_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
			oString = NULL;
		}		
		oString = SYSTEMUTIL_XML_DocumenttoString(o6_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
			oString = NULL;
		}		
		oString = SYSTEMUTIL_XML_DocumenttoString(o7_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
			oString = NULL;
		}		
		if (l1_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l1_doc);
		}
		if (o1_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o1_doc);
		}
		if (l2_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l2_doc);
		}
		if (o2_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o2_doc);
		}		
		if (l3_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l3_doc);
		}
		if (o3_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o3_doc);
		}
		if (l4_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l4_doc);
		}
		if (o4_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o4_doc);
		}		
		if (l5_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l5_doc);
		}
		if (o5_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o5_doc);
		}
		if (l6_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l6_doc);
		}
		if (o6_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o6_doc);
		}		
		if (l7_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l7_doc);
		}
		if (o7_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o7_doc);
		}		
		
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
		}	

		
		l_status = SYSTEMUTIL_XML_Document_createDocument(&l5_doc,xml_context_handle);
		l_status = SYSTEMUTIL_XML_Document_createDocument(&o5_doc,xml_context_handle);
		l_status = SYSTEMUTIL_XML_Document_createDocument(&l6_doc,xml_context_handle);
		l_status = SYSTEMUTIL_XML_Document_createDocument(&o6_doc,xml_context_handle);

		l_status = SYSTEMUTIL_XML_LoadDocument("../test/inc/config/SetVolDBVChan5.xml", &l5_doc, xml_context_handle);		
		l_status = SYSTEMUTIL_XML_LoadDocument("../test/inc/config/SetMuteVChan.xml", &l6_doc, xml_context_handle);		
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)"SetVolumeDB",(SYSTEMUTIL_XML_Node_t)l5_doc,(SYSTEMUTIL_XML_Node_t)o5_doc,&xyz);
		UMR_RCS_ActionCB(g_rcs_service_handle,(const char *)"SetMute",(SYSTEMUTIL_XML_Node_t)l6_doc,(SYSTEMUTIL_XML_Node_t)o6_doc,&abc);
		sleep(SLEEP_TIME);
		GenerateSetStatusResponse(err_status);
		API_UMR_RCS_UpdateStatus(set_command_response);
		sleep(SLEEP_TIME);
		GenerateSetStatusResponse(err_status);
		API_UMR_RCS_UpdateStatus(set_command_response);
		sleep(SLEEP_TIME);

		oString = SYSTEMUTIL_XML_DocumenttoString(o5_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
			oString = NULL;
		}

		oString = SYSTEMUTIL_XML_DocumenttoString(o6_doc,xml_context_handle);
		printf("OUTPUT XML : \n%s\n",oString);
		if (oString != NULL)
		{
			SYSTEMUTIL_XML_FreeDOMString(oString,xml_context_handle);
			oString = NULL;
		}
		if (l5_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l5_doc);
		}
		if (o5_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o5_doc);
		}		
		if (l6_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(l6_doc);
		}
		if (o6_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(o6_doc);
		}		
		
	}

}

/*NOTE!!! : UMR_Initialize will be called only after testing negative flows of UMR_RCS_Initialize in testcase1.
This is because positive flow for UMR_RCS_Initialize is invoked from UMR_Initilise*/

void testcase1(void)
{
	SYSTEM_STATUS l_status = 0;

	setReturnStatus(SSM_UPNP_STATUS_ERROR);
	printf("\nTest1.b if SSM_UPNP call fails in UMR_RCS_Initialize\n");
	l_status = UMR_RCS_Initialise();
	CU_ASSERT_EQUAL(SYSTEM_STATUS_NOT_OK,l_status);

	setReturnStatus(SSM_STATUS_OK);
	my_service_handle = 0x13;
	UMR_Initialize();
	/*After this UMR TASK will run and can be used for other test cases*/
}

/*Test UMR_RCS_ActionCB invalid handle */
void testcase2(void)
{
	SYSTEM_STATUS l_status = 0;
	SYSTEMUTIL_XML_Node_t act_req = NULL;
	SYSTEMUTIL_XML_Node_t act_res = NULL;
	
	printf("\nTest2 if invalid handle passed to UMR_RCS_ActionCB. SO no modification to actionrequest / result passed.\n");
	l_status = UMR_RCS_ActionCB(SSM_UPNP_SERVICE_HDL_INVALID,"SelectPreset",act_req,act_res,NULL);
	CU_ASSERT_PTR_EQUAL(NULL,act_req);	
	CU_ASSERT_PTR_EQUAL(NULL,act_res);		
	printf("\n=============================\n");
}

/*Test UMR_RCS_ActionCB (valid handle, but NULL parameters)*/
void testcase3(void)
{
	SYSTEM_STATUS l_status = 0;
	SYSTEMUTIL_XML_Node_t act_req = NULL;
	SYSTEMUTIL_XML_Node_t act_res = NULL;
	
	printf("\nTest3 if valid handle passed 0x%x to UMR_RCS_ActionCB. but NULL input. SO no modification to actionrequest / result passed.\n",g_rcs_service_handle);
	l_status = UMR_RCS_ActionCB(g_rcs_service_handle,"SelectPreset",act_req,act_res,NULL);
	CU_ASSERT_PTR_EQUAL(NULL,act_req);	
	CU_ASSERT_PTR_EQUAL(NULL,act_res);
	printf("\n=============================\n");
	
}


/*Test UMR_RCS_ActionCB (valid handle, but InvalidInstanceID in action request)*/
void testcase4(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/InvalidInstanceID.xml";
	char *oString = NULL;

	printf("\nTest4 if valid handle passed 0x%x to UMR_RCS_ActionCB. but invalid instanceID\n",g_rcs_service_handle);
	testUMR_RCS_ActionCB("ListPresets",xml_file_ptr);

	printf("\n=============================\n");

}

void testcase5(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/ValidInstanceID.xml";
	char *oString = "";
	
	printf("\nTest5 if valid handle passed 0x%x to UMR_RCS_ActionCB. but valid instanceID\n",g_rcs_service_handle);
	testUMR_RCS_ActionCB("ListPresets",xml_file_ptr);

	printf("\n=============================\n");

}

void testcase6(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/ValidSelectPreset.xml";
	char *oString = "";
	
	printf("\nTest6 if valid handle passed 0x%x to UMR_RCS_ActionCB. SelectPresetAction Valid Input -FactorySettings\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB("SelectPreset",xml_file_ptr);

	printf("\n=============================\n");

}


void testcase7(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/SelectPresetInvalidInput.xml";
	char *oString = "";
	printf("\nTest7 if valid handle passed 0x%x to UMR_RCS_ActionCB. SelectPresetAction InValid Input -InstallationSettings\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB("SelectPreset",xml_file_ptr);

	printf("\n=============================\n");

}

void testcase8(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/GetMuteInValidChannel.xml";
	char *oString = "";
	printf("\nTest8 if valid handle passed 0x%x to UMR_RCS_ActionCB. GetMute InValidChannel\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB("GetMute",xml_file_ptr);

	printf("\n=============================\n");

}

void testcase9(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/GetMuteValidChannel.xml";
	char *oString = "";
	printf("\nTest9 if valid handle passed 0x%x to UMR_RCS_ActionCB. GetMute ValidChannel\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB("GetMute",xml_file_ptr);

	printf("\n=============================\n");

}

void testcase10(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/GetVolDBInVChan.xml";
	char *oString = "";
	printf("\nTest10 if valid handle passed 0x%x to UMR_RCS_ActionCB. GetVolumeDB InValidChannel\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB("GetVolumeDB",xml_file_ptr);

	printf("\n=============================\n");

}

void testcase11(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/GetVolDBVChan.xml";
	char *oString = "";
	printf("\nTest11 if valid handle passed 0x%x to UMR_RCS_ActionCB. GetVolumeDB ValidChannel\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB("GetVolumeDB",xml_file_ptr);

	printf("\n=============================\n");

}

void testcase12(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/GetVolDBRangeInVChan.xml";
	char *oString = "";
	printf("\nTest12 if valid handle passed 0x%x to UMR_RCS_ActionCB. GetVolumeDBRange InValidChannel\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB("GetVolumeDBRange",xml_file_ptr);

	printf("\n=============================\n");

}

void testcase13(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/GetVolDBRangeVChan.xml";
	char *oString = "";
	printf("\nTest13 if valid handle passed 0x%x to UMR_RCS_ActionCB. GetVolumeDBRange ValidChannel\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB("GetVolumeDBRange",xml_file_ptr);

	printf("\n=============================\n");

}

void testcase14(void)
{
	STATUS ret_status = OK;
	printf("\nTest14 API_RCS_UpdateStatus NULL desc");
	ret_status = API_UMR_RCS_UpdateStatus(NULL);
	CU_ASSERT_EQUAL(ret_status,ILLEGAL_PARAMETER);
	printf("\n=======================\n");
}



void testcase15(void)	
{
	STATUS ret_status = OK;
	printf("\nTest15 API_RCS_UpdateStatus MuteUpdate value 0");
	GenerateMutestatusUpdate(0);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	CU_ASSERT_EQUAL(ret_status,OK);
	printf("\n=======================\n");
	
}

void testcase16(void)	
{
	STATUS ret_status = OK;
	printf("\nTest16 API_RCS_UpdateStatus MuteUpdate 1");
	GenerateMutestatusUpdate(1);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	CU_ASSERT_EQUAL(ret_status,OK);
	printf("\n=======================\n");
	
}

void testcase17(void)	
{
	STATUS ret_status = OK;
	printf("\nTest17 API_RCS_UpdateStatus VolumeupdATE 10");
	GenerateVolumeDBstatusUpdate(10);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	CU_ASSERT_EQUAL(ret_status,OK);
	printf("\n=======================\n");
	
}

void testcase18(void)	
{
	STATUS ret_status = OK;
	printf("\nTest18 API_RCS_UpdateStatus VolumeupdATE -10");
	GenerateVolumeDBstatusUpdate(-10);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	CU_ASSERT_EQUAL(ret_status,OK);
	printf("\n=======================\n");
	
}

void testcase19(void)	
{
	STATUS ret_status = OK;
	printf("\nTest19 API_RCS_UpdateStatus VolumeupdATERange -15 , 15");
	GenerateVolumeDBRangestatusUpdate(-15,15);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	CU_ASSERT_EQUAL(ret_status,OK);
	printf("\n=======================\n");
	
}

void testcase20(void)	
{
	STATUS ret_status = OK;
	printf("\nTest20 API_RCS_UpdateStatus VolumeupdATERange -5,16");
	GenerateVolumeDBRangestatusUpdate(0,90);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	CU_ASSERT_EQUAL(ret_status,OK);
	printf("\n=======================\n");
	
}

void testcase21(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/SetVolDBInVChan.xml";
	printf("\nTest21 if valid handle passed 0x%x to UMR_RCS_ActionCB. SetVolumeDB InvalidChannel\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB_SetAction("SetVolumeDB",xml_file_ptr,0,0);

	printf("\n=============================\n");

}

void testcase22(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/SetMuteVChan.xml";  /*SetMute xml on purpose so that there is no desiredVolume in XMl*/
	printf("\nTest22 if valid handle passed 0x%x to UMR_RCS_ActionCB. SetVolumeDB ValidChannel but no DesiredVolume in request\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB_SetAction("SetVolumeDB",xml_file_ptr,0,0);

	printf("\n=============================\n");

}

void testcase23(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/SetVolDBVChan.xml";
	printf("\nTest23 if valid handle passed 0x%x to UMR_RCS_ActionCB. SetVolumeDB ValidChannel\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB_SetAction("SetVolumeDB",xml_file_ptr,0,1);

	printf("\n=============================\n");

}

void testcase24(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/SetMuteInVChan.xml";
	printf("\nTest24 if valid handle passed 0x%x to UMR_RCS_ActionCB. SetMute InvalidChannel\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB_SetAction("SetMute",xml_file_ptr,0,0);

	printf("\n=============================\n");

}

void testcase25(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/SetVolDBVChan.xml"; /*SetVolumeDB xml on purpose so that no DesiredMute n xml*/
	printf("\nTest25 if valid handle passed 0x%x to UMR_RCS_ActionCB. SetMute ValidChannel but no DesiredMute in request\n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB_SetAction("SetMute",xml_file_ptr,0,0);

	printf("\n=============================\n");

}

void testcase26(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/SetMuteVChan.xml";
	printf("\nTest26 if valid handle passed 0x%x to UMR_RCS_ActionCB. SetMute ValidChannel \n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB_SetAction("SetMute",xml_file_ptr,0,1);

	printf("\n=============================\n");

}

void testcase27(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/SetMuteVChan.xml";
	printf("\nTest27 if valid handle passed 0x%x to UMR_RCS_ActionCB. SetMute No response, timeout \n",g_rcs_service_handle);

	testUMR_RCS_ActionCB_SetAction("SetMute",xml_file_ptr,0,2);

	printf("\n=============================\n");

}

void testcase28(void)	
{
	STATUS ret_status = OK;
	printf("\nTest28 API_RCS_UpdateStatus MuteUpdate value 0 - check lastChange variable. Mute 0, vol -10 in output");
	GenerateMutestatusUpdate(0);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	TEST_UMR_RCS_LastChangeTimerExpiry(g_rcs_lastchange_alarm_handle,0);
	sleep(SLEEP_TIME);
	CU_ASSERT_EQUAL(ret_status,OK);
	printf("\n=======================\n");
	
}

void testcase29(void)	
{
	STATUS ret_status = OK;
	printf("\nTest29 API_RCS_UpdateStatus MuteUpdate value 1 - check lastChange variable. Mute 1 in output");
	GenerateMutestatusUpdate(1);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	TEST_UMR_RCS_LastChangeTimerExpiry(g_rcs_lastchange_alarm_handle,0);
	sleep(SLEEP_TIME);
	CU_ASSERT_EQUAL(ret_status,OK);
	printf("\n=======================\n");
	
}

void testcase30(void)	
{
	STATUS ret_status = OK;
	printf("\nTest29 API_RCS_UpdateStatus MuteUpdate value 1 - check lastChange variable. Mute 1 vol 22 in putput");
	GenerateMutestatusUpdate(1);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	GenerateVolumeDBstatusUpdate(-8);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	GenerateVolumeDBstatusUpdate(22);
	ret_status = API_UMR_RCS_UpdateStatus(test_status_updates);
	sleep(SLEEP_TIME);
	
	TEST_UMR_RCS_LastChangeTimerExpiry(g_rcs_lastchange_alarm_handle,0);
	sleep(SLEEP_TIME);
	CU_ASSERT_EQUAL(ret_status,OK);
	printf("\n=======================\n");
	
}


void testcase31(void)
{
	int ret = 0;
	SYSTEM_STATUS status, l_status;
	const uint8_t * xml_file_ptr = "../test/inc/config/SetVolDBVChan.xml";
	printf("\nTest31 if valid handle passed 0x%x to UMR_RCS_ActionCB. SetVolumeDB ValidChannel Serialize \n",g_rcs_service_handle);
	
	testUMR_RCS_ActionCB_SetActionSerialize(0);

	printf("\n=============================\n");

}


void GenerateMutestatusUpdate(UBYTE muteval)
{
	UBYTE *updStatus = test_status_updates;
	UBYTE muteDesclen = 0, privDataLen = 15;
	USHORT muteStatusUpdDescLen = 0;
	
	memset(test_status_updates,0,50);
	muteDesclen = 2; /*1 byte mute + 1 byte channel*/
	muteStatusUpdDescLen = 1 + muteDesclen + privDataLen; /* 1 byte for muteDesclen field itself*/
	test_status_updates[0] = RCS_STATUS_MUTE_UPDATE;
	test_status_updates[1] = (muteStatusUpdDescLen >> 8);
	test_status_updates[2] = (muteStatusUpdDescLen);
	test_status_updates[3] = muteDesclen;
	test_status_updates[4] = muteval;
	test_status_updates[5] = 0;
	
}

void GenerateVolumeDBstatusUpdate(SHORT vol)
{
	UBYTE *updStatus = test_status_updates;
	UBYTE volDesclen = 0, privDataLen = 14;
	USHORT volStatusUpdDescLen = 0;
	
	memset(test_status_updates,0,50);
	volDesclen = 3; /*2 byte volume + 1 byte channel*/
	volStatusUpdDescLen = 1 + volDesclen + privDataLen; /* 1 byte for volDesclen field itself*/
	test_status_updates[0] = RCS_STATUS_VOLUMEDB_UPDATE;
	test_status_updates[1] = (volStatusUpdDescLen >> 8);
	test_status_updates[2] = (volStatusUpdDescLen);
	test_status_updates[3] = volDesclen;
	test_status_updates[4] = vol >> 8;
	test_status_updates[5] = vol; 
	test_status_updates[6] = 0;   /*channel*/
	
}


void GenerateVolumeDBRangestatusUpdate(SHORT volmin, SHORT volmax)
{
	UBYTE *updStatus = test_status_updates;
	UBYTE volDesclen = 0, privDataLen = 12;
	USHORT volStatusUpdDescLen = 0;
	
	memset(test_status_updates,0,50);
	volDesclen = 5; /*2 byte volumemin + 2byte volumemax + 1 byte channel*/
	volStatusUpdDescLen = 1 + volDesclen + privDataLen; /* 1 byte for volDesclen field itself*/
	test_status_updates[0] = RCS_STATUS_VOLUMEDBRANGE_UPDATE;
	test_status_updates[1] = (volStatusUpdDescLen >> 8);
	test_status_updates[2] = (volStatusUpdDescLen);
	test_status_updates[3] = volDesclen;
	test_status_updates[4] = volmin >> 8;
	test_status_updates[5] = volmin;
	test_status_updates[6] = volmax >> 8;
	test_status_updates[7] = volmax;
	test_status_updates[8] = 0;
}

void GenerateSetStatusResponse(ULONG err_status)
{
	USHORT lastcommandDescLen = 0;
	USHORT setresponseDescLen = 0;	
	memset(set_command_response,0,70);
	
	set_command_response[0] = RCS_STATUS_SET_RESPONSE;
	lastcommandDescLen = GET_USHORT(&lastSetCommand[1]);
	setresponseDescLen = lastcommandDescLen + 3 + 12 + 4; /*priv + status*/
	Get2bytes_from_Ushort(&set_command_response[1],setresponseDescLen);
	Get4bytes_from_Ulong(&set_command_response[3],err_status);
	/*12 bytes reserved after this and then descriptor*/
	/*for testing we will always generate response for in this call  for the last command that was sent*/

	memcpy(&set_command_response[19], lastSetCommand,lastcommandDescLen + 3 );
}

static void Get4bytes_from_Ulong(UBYTE *p, ULONG v)
{
    p[0] = v>>24;
    p[1] = v>>16;
    p[2] = v>>8;
    p[3] = v;
}

static void Get2bytes_from_Ushort(UBYTE *p, USHORT v)
{
    p[0] = v>>8;
    p[1] = v;
}

int32_t Add_TestCases(CU_pSuite pSuite)
{
    int test_status = 0;
	printf("HERE\n");
    do 
    {
        /* General API Interfaces test */
        if (NULL == CU_add_test(pSuite, "\nUMR_RCS_Initialize test\n", testcase1))
        {
            break;
        }

		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB test - invalid handle\n", testcase2))
        {
            break;
        }

		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB  (valid handle, but NULL parameters)\n", testcase3))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB  (valid handle, but InvalidInstanceID in action request)\n", testcase4))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB (valid handle, ValidInstanceID , ListPreset action)\n", testcase5))
        {
            break;
        }			

		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB (valid handle, ValidInstanceID , SelectPreset action, Valid Preset)\n", testcase6))
        {
            break;
        }
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB (valid handle, ValidInstanceID , SelectPreset action, Invalid Preset)\n", testcase7))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB (valid handle, ValidInstanceID , GetMute action, Invalid Channel)\n", testcase8))
        {
            break;
        }
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB (valid handle, ValidInstanceID , GetMute action, Valid Channel)\n", testcase9))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB (valid handle, ValidInstanceID , GetVolumeDB action, InValid Channel)\n", testcase10))
        {
            break;
        }
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB (valid handle, ValidInstanceID , GetVolumeDB action, Valid Channel)\n", testcase11))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB (valid handle, ValidInstanceID , GetVolumeDBRange action, InValid Channel)\n", testcase12))
        {
            break;
        }
		if (NULL == CU_add_test(pSuite, "\n UMR_RCS_ActionCB (valid handle, ValidInstanceID , GetVolumeDBRange action, Valid Channel)\n", testcase13))
        {
            break;
        }			
		if (NULL == CU_add_test(pSuite, "\nAPI_RCS_UpdateStatus NULL desc\n", testcase14))
        {
            break;
        }
		if (NULL == CU_add_test(pSuite, "\nAPI_RCS_UpdateStatus MuteStatusUpdate val 0\n", testcase15))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nAPI_RCS_UpdateStatus MuteStatusUpdate val 1\n", testcase16))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nAPI_RCS_UpdateStatus VolumeupdATE 10\n", testcase17))
        {
            break;
        }	
		if (NULL == CU_add_test(pSuite, "\nAPI_RCS_UpdateStatus VolumeupdATE -10\n", testcase18))
        {
            break;
        }	
		if (NULL == CU_add_test(pSuite, "\nAPI_RCS_UpdateStatus VolumeupdATERange -15 , 15\n", testcase19))
        {
            break;
        }	
		if (NULL == CU_add_test(pSuite, "\nAPI_RCS_UpdateStatus VolumeupdATERange -5 , 16\n", testcase20))
        {
            break;
        }			
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetVolumeDB InvalidChannel\n", testcase21))
        {
            break;
        }			
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetVolumeDB ValidChannel but no DesiredVolumeDB tag\n", testcase22))
        {
            break;
        }			
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetVolumeDB ValidChannel\n", testcase23))
        {
            break;
        }				
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetMute InvalidChannel\n", testcase24))
        {
            break;
        }			
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetMute ValidChannel but no DesiredMute tag\n", testcase25))
        {
            break;
        }			
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetMute ValidChannel\n", testcase26))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetMute No resp , timeout\n", testcase27))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetMute Valid Channel Mute 0- lastChangeVar test\n", testcase28))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetMute Valid Channel Mute 1- lastChangeVar test\n", testcase29))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetMute Valid Channel Mute 1, vol 22- lastChangeVar test\n", testcase30))
        {
            break;
        }		
		if (NULL == CU_add_test(pSuite, "\nUMR_RCS_ActionCB. SetVolume Serialize\n", testcase31))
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

int initRCSSuite(void)
{
    
	int ret = 0, retval = 0;;
	SYSTEM_STATUS lstatus = SYSTEM_STATUS_OK;

    g_UMR_debug_sem = OSSemCreate(1);
    printf("initRCSSuite\r\n");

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
    retval = APIRegisterCompXDebug("UMRR", &core_comp_id, TRUE, CORE_NORMAL_DBG , NULL, NULL);

    return 0;
}


int termRCSSuite(void)
{

     return 0;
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
			pSuite = CU_add_suite("UMR Test Suite", initRCSSuite, termRCSSuite);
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
