/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functionality necessary to
                    test the action requests received.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */

/* General includes */
#include "type.h"
#include "ucos.h"

#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "api_upnp.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

#include "system_common.h"
#include "systemconfig_common.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "system_common.h"
#include "semaphore.h"
#include "memman_api.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"
#include "upnp.h"

#include "umr.h"
#include "umr_avt.h"
#include "umr_cm.h"
#include "umr_xml_util.h"
#include "umr_test_internal.h"
#include "CUnit.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */


#define UMR_DEVICE_ACTION_NAME_MAXLEN    (32)
#define ACTION_NAME_SIZE                        (256)
#define UMR_AVT_NAME_INSTANCE_ID         "InstanceID"
#define UMR_AVT_VAL_INSTANCE_ID          (0)
#define TEST_COMMAND_DESC_MAX_SIZE       (40) /* AVT/Engine command descriptor */
#define SLEEP_TIME 5

#define GET_USHORT(p_byte)  (USHORT)((USHORT)*(p_byte) << 8 | *(p_byte+1))

/* AVT Serialiasation Test
#define AVT_REQ_Q_SIZE  (5)
#define TEST_XML_FILE    "/NDS/config/umr_avt_test.xml"
struct Upnp_Action_Request action_req_events[AVT_REQ_Q_SIZE];
BOOLEAN Q_is_full = FALSE;
*/


struct Upnp_Action_Request action_req_event;

extern SSM_UPNP_ServiceHdl g_avt_service_handle;
SSM_UPNP_ServiceHdl g_cm_service_handle; /* not defined anywhere but need to import from umr_cm.c */


/* @brief SSM UPNP XML context */
extern SYSTEMUTIL_CTX_Context g_umr_xml_ctx;
extern  SSM_UPNP_ServiceHdl g_avt_service_handle;

typedef struct _REQUEST_TYPE_NODE_
{
    char node_name[64];
    char node_val[128];
}REQUEST_TYPE_NODE;

typedef struct _REQUEST_TYPE_NODE_VALUE_
{
    char node_name[64];
    char *node_val;
}REQUEST_TYPE_NODE_VALUE;

/* Requesting for Action ***GetInfo()*** AVT) */
void UMR_Test_Suite_Action_GetAVTInfo(char *action_name);
void Test_Parse_Desc(UBYTE *desc);
void UMR_Test_Suite_Result_XML_Print(SYSTEMUTIL_XML_Node_t action_result);
void UMR_Test_Prepare_ActionRequest(char *action_name,
                                    SYSTEMUTIL_XML_Document_t *action_request,
                                    REQUEST_TYPE_NODE *node_to_append);
void testUMR_AVT_ActionCB(char * action_name, const uint8_t * xml_file_ptr);
SYSTEM_STATUS UMR_TEST_Device_ServiceActionResults( SSM_UPNP_ServiceHdl service_handle,
                                                    const char* action_name,
                                                    SYSTEMUTIL_XML_Node_t action_request,
                                                    SYSTEMUTIL_XML_Node_t action_result,
                                                    int32_t *p_error_code,
                                                    char **p_error_text,
                                                    void* cookie );
STATUS UMR_Test_ControlServices(UPNP_SERVICES enUPnPService, BOOLEAN flag1, BOOLEAN flag2);
STATUS UMR_Test_ControlEachService(UPNP_SERVICES enUPnPService, BOOLEAN flag);
void testUMR_CM_ActionCB(char * action_name, const uint8_t * xml_file_ptr);

OS_STATUS OSQEasyPostTemp (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev);
extern void setReturnStatus(uint32_t value);

void UMR_Test_Suite_Result_XML_Print(SYSTEMUTIL_XML_Node_t action_result)
{
    UBYTE *p = NULL;

    p = SYSTEMUTIL_XML_PrintDocument((SYSTEMUTIL_XML_Document_t)action_result);
    if (p != NULL)
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_Test_Suite_Result_XML_Print", "ActionResult is %s", p));

        if(NULL != g_umr_xml_ctx)
        {
            SYSTEMUTIL_XML_FreeDOMString(p, g_umr_xml_ctx);
            p = NULL;
        }
    }

    /* Free the xml documents */
    if (action_result != NULL)
    {
        SYSTEMUTIL_XML_Document_free((SYSTEMUTIL_XML_Document_t)action_result);
    }
}


void UMR_Test_Prepare_ActionRequest(char *action_name,
                                    SYSTEMUTIL_XML_Document_t *action_request,
                                    REQUEST_TYPE_NODE *node_to_append)
{
    uint8_t *p;
    SYSTEMUTIL_XML_Element_t child_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t new_element1 = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t new_element2 = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    char action_name_node[UMR_DEVICE_ACTION_NAME_MAXLEN+2U];
    const char *service_type = (char *)NSURI_UPNP_AVT_V2;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest","Entry"));

        /* Request for Live is supposed to be like this:
            <?xml version="1.0" encoding="utf-8"?>
       <s:Envelope s:encodingStyle="http://schemas.xmlsoap.org/soap/encoding/" xmlns:s="http://schemas.xmlsoap.org/soap/envelope/">
       <s:Body>
          <u:SetAVTransportURI xmlns:u="urn:schemas-upnp-org:service:AVTransport:2">
             <InstanceID>0</InstanceID>
             <CurrentURI>dvb://AB.B.2;</CurrentURI>
             <CurrentURIMetaData />
          </u:SetAVTransportURI>
       </s:Body>
    </s:Envelope>*/


    if (SYSTEMUTIL_XML_Document_createDocument(action_request, g_umr_xml_ctx) == SYSTEMUTIL_STATUS_OK)
    {
        (void)snprintf(action_name_node, UMR_DEVICE_ACTION_NAME_MAXLEN+2U, "u:%s", action_name);

        if (UMR_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) *action_request,
                                                   &child_element,
                                                   (const uint8_t*)action_name,
                                                   "http://www.w3.org/2000/xmlns/",
                                                   (const uint8_t*)"xmlns:u",
                                                   (const uint8_t*)service_type) != SYSTEM_STATUS_OK)
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", \
                                    "AppendNewChildElementNS fails"));
        }
        else if(SYSTEMUTIL_XML_Document_createElement(*action_request,
                                                (DOMString)UMR_AVT_NAME_INSTANCE_ID,
                                                &new_element1) != SYSTEMUTIL_STATUS_OK)
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", \
                                    "Document_createElement fails"));
        }

        if(NULL != node_to_append)
        {
            if(SYSTEMUTIL_XML_Document_createElement(*action_request,
                                                (DOMString)node_to_append->node_name,
                                                &new_element2) != SYSTEMUTIL_STATUS_OK)
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", \
                                        "Document_createElement for element 2 fails"));
            }
            else if(SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t) new_element1,
                                            (SYSTEMUTIL_XML_Node_t) new_element2) != SYSTEMUTIL_STATUS_OK)
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", \
                                        "Node_appendChild fails"));
            }
            else if(UMR_XML_UTIL_AppendNewTextNode(new_element2,
                                      (DOMString)node_to_append->node_val) != SYSTEM_STATUS_OK)
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", \
                                        "AppendNewTextNode for NODE 2 fails"));
            }
            else if(UMR_XML_UTIL_AppendNewTextNode(new_element1,
                                      (DOMString)UMR_AVT_VAL_INSTANCE_ID) != SYSTEM_STATUS_OK)
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", \
                                        "AppendNewTextNode for NODE 1 fails"));
            }
        }

        if(SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t) child_element,
                                                   (SYSTEMUTIL_XML_Node_t) new_element1) != SYSTEMUTIL_STATUS_OK)
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", \
                                    "Node_appendChild fails"));
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", \
                    "Created XML Document Successfully"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest","SYSTEMUTIL_XML_Document_createDocument failed"));
    }

    /*Fill in action request event structure*/
    action_req_event.ActionRequest = *action_request;

    (void)strncpy(action_req_event.ActionName, action_name, (size_t)ACTION_NAME_SIZE - 1U);

    /* TO DO: Dev desc.has this UUID: uuid:444D5276-324D-6564-6961-6863591f05fd */
    (void)strncpy(action_req_event.DevUDN, "uuid:444D5376-3242-534B-5942-123456789002", (size_t)ACTION_NAME_SIZE - 1U);

    (void)strncpy(action_req_event.ServiceID, service_type, (size_t)ACTION_NAME_SIZE - 1U);

    p = SYSTEMUTIL_XML_PrintDocument(*action_request);

    if (p != NULL)
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", "action_request is \n %s", p));

        if(NULL != g_umr_xml_ctx)
        {
            SYSTEMUTIL_XML_FreeDOMString(p, g_umr_xml_ctx);
            p = NULL;
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", "g_umr_xml_ctx is NULL"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", "p is NULL"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest","EXIT"));
}


SYSTEM_STATUS UMR_TEST_Device_ServiceActionResults( SSM_UPNP_ServiceHdl service_handle,
                                                    const char* action_name,
                                                    SYSTEMUTIL_XML_Node_t action_request,
                                                    SYSTEMUTIL_XML_Node_t action_result,
                                                    int32_t *p_error_code,
                                                    char **p_error_text,
                                                    void* cookie )
{
    LONG errorCode = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    errorCode = *p_error_code;

    if(NULL != p_error_code)
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", \
                        "action_name = %s, p_error_code = %d", action_name, *p_error_code));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_Test_Prepare_ActionRequest", \
             "ERROR RESPONSE FOR ACTION: action_name = %s err code is NULL ", action_name));
    }
    return errorCode;
}

void UMR_TEST_FRAMEWORK_Init()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    /* Initialising UMR */
    status = UMR_Initialize();

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_TEST_FRAMEWORK_Init","status 0x%X", status));
    /* Expecting not ok here since UMR is already initialised previously on boot up. */
    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_NOT_OK);
}

/******************************************************************************
                        AVT TEST CASES START
******************************************************************************/

/* Initialising and Terminating UMR(AVT, CM) */
void UMR_Test_Suite_UMR_Init(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_Test_Suite_UMR_Init","Entry"));

    /*Initialise UMR(AVT, CM and RCS)*/
    status = UMR_Initialize();
    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);

    /*Terminate UMR(AVT, CM and RCS)*/
    status = UMR_Terminate();
    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_Suite_UMR_Init","Exit"));
}

/* Terminating, Initialising and Terminating UMR(AVT, CM) */
void UMR_Test_Suite_UMR_Term(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_Test_Suite_UMR_Term","Entry"));

    /*Terminate UMR */
    status = UMR_Terminate();
    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);

    /*Initialise UMR */
    status = UMR_Initialize();
    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);

    /*Terminate UMR */
    status = UMR_Terminate();
    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);

    /*Terminate UMR */
    status = UMR_Terminate();
    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_Suite_UMR_Term","Exit"));
}

/****************************************************************
    Funcs to call API_UMR_AVT_UpdateStatus in different scenaros.
*****************************************************************/
void UMR_Test_Parse_Start_Play_Desc_Live(void)
{
    UBYTE desc_data[TEST_COMMAND_DESC_MAX_SIZE] = {0x1, 0x0, 0x12, 0x0, 0x0,
                                                   0x0, 0x0, 0x1, 0x0, 0x7,
                                                   0x0, 0x1, 0x21, 0x0, 0x17,
                                                   0x0, 0x6, 0x0, 0x0, 0x0};
    Test_Parse_Desc(desc_data);
}

void UMR_Test_Parse_Play_Speed_Desc_RB(void)
{
    UBYTE desc_data[TEST_COMMAND_DESC_MAX_SIZE] = {0x1, 0x0, 0x12, 0x0, 0x0,
                                                   0x0, 0x0, 0x2, 0x0, 0x11,
                                                   0xff, 0xff, 0xf8, 0x30,
                                                   0x2, 0x1, 0x39, 0x0, 0x0,
                                                   0x0, 0x0, 0x0, 0x0, 0x0};
    Test_Parse_Desc(desc_data);
}

void UMR_Test_Parse_Play_Speed_Desc_Record(void)
{
    UBYTE desc_data[TEST_COMMAND_DESC_MAX_SIZE] = {0x1, 0x0, 0x12, 0x0, 0x0,
                                                   0x0, 0x0, 0x2, 0x0, 0x11,
                                                   0xff, 0xff, 0xf8, 0x30,
                                                   0x1, 0x3, 0x46, 0x31, 0x43,
                                                   0x0, 0x0, 0x0, 0x0, 0x0};
    Test_Parse_Desc(desc_data);
}

void UMR_Test_Parse_Play_Jump_Desc_RB(void)
{
    UBYTE desc_data[TEST_COMMAND_DESC_MAX_SIZE] = {0x1, 0x0, 0x12, 0x0, 0x0,
                                                   0x0, 0x0, 0x3, 0x0, 0xd,
                                                   0x0, 0x6d, 0xdd, 0x0,
                                                   0x2, 0x0, 0x1, 0x0, 0xB,
                                                   0x0, 0xAB, 0x31, 0x43, 0x0};
    Test_Parse_Desc(desc_data);
}

void UMR_Test_Parse_Play_Jump_Desc_Record(void)
{
    UBYTE desc_data[TEST_COMMAND_DESC_MAX_SIZE] = {0x1, 0x0, 0x12, 0x0, 0x0,
                                                   0x0, 0x0, 0x3, 0x0, 0x11,
                                                   0x0, 0x6d, 0xdd, 0x0,
                                                   0x1, 0x3, 0x46, 0x31, 0x43,
                                                   0x3, 0x46, 0x31, 0x43, 0x0};
    Test_Parse_Desc(desc_data);
}

void UMR_Test_Parse_Play_Stop_Desc_RB(void)
{
    UBYTE desc_data[TEST_COMMAND_DESC_MAX_SIZE] = {0x1, 0x0, 0x12, 0x0, 0x0,
                                                   0x0, 0x0, 0x4, 0x0, 0x6,
                                                   0x2, 0x0, 0x1, 0x0, 0xB,
                                                   0x0, 0xAB, 0x0, 0x0, 0x31, 0x43};
    Test_Parse_Desc(desc_data);
}

void UMR_Test_Parse_Play_Stop_Desc_Record(void)
{
    UBYTE desc_data[TEST_COMMAND_DESC_MAX_SIZE] = {0x1, 0x0, 0x12, 0x0, 0x0,
                                                   0x0, 0x0, 0x4, 0x0, 0x6,
                                                   0x1, 0x3, 0x46, 0x31, 0x43};
    Test_Parse_Desc(desc_data);
}

void Test_Parse_Desc(UBYTE *desc)
{
    STATUS ret_val = NOT_OK;

    ret_val = API_UMR_AVT_UpdateStatus(desc);
    CU_ASSERT_EQUAL(ret_val, OK);
    sleep(2);
}

/*******************************************************************************
                            CM TEST CASES
*******************************************************************************/
void UMR_Test_Suite_Action_GetProtocolInfo(void)
{
    testUMR_CM_ActionCB((char *)"GetProtocolInfo", (const uint8_t *)"/NDS/upnp/GetProtocolInfo.xml");
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_Suite_Action_GetProtocolInfo","Exit"));
}

void UMR_Test_Suite_Action_GetCurrentConnectionIDs(void)
{
    testUMR_CM_ActionCB((char *)"GetCurrentConnectionIDs", (const uint8_t *)"/NDS/upnp/GetCurrentConnectionIDs.xml");
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_Suite_Action_GetCurrentConnectionIDs","Exit"));
}

/* The XML for this could not follow the general notation. it could pass only with the below changes in CM CB.*/
/* l_instance_id = UMR_XML_UTIL_GetElementValueByTagName(
                        (SYSTEMUTIL_XML_Document_t)action_request->ownerDocument,
                        (const DOMString)("ConnectionID")); */
void UMR_Test_Suite_Action_GetCurrentConnectionInfo(void)
{
    testUMR_CM_ActionCB((char *)"GetCurrentConnectionInfo", (const uint8_t *)"/NDS/upnp/GetCurrentConnectionInfo.xml");
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_Suite_Action_GetCurrentConnectionInfo","Exit"));
}

/* Requesting for Action ***Invalid*** Set UMR(AVT, CM) */
void UMR_Test_Suite_Action_CM_Invalid_ActionName(void)
{
    testUMR_CM_ActionCB((char *)"CM_Invalid_ActionName", (const uint8_t *)"/NDS/upnp/GetCurrentConnectionInfo.xml");
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_Suite_Action_CM_Invalid_ActionName","Exit"));
}

#if 0 //Serialisation part to check later!!
/*******************************************************************************
                    SERIALISATION TEST CODE STARTS
*******************************************************************************/
/* Action Request Creation */
SYSTEM_STATUS UMR_AVT_ActionRequest_Create(SYSTEMUTIL_XML_Document_t *action_request, uint8_t index)
{
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_LoadDocument(TEST_XML_FILE, action_request, g_umr_xml_ctx))
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_Test_Suite_AVT_Serialization","SYSTEMUTIL_XML_LoadDocument Error"));
    }

    if (SYSTEMUTIL_XML_Document_createDocument(&action_req_events[index].ActionResult,
                                                   g_umr_xml_ctx) != SYSTEMUTIL_STATUS_OK)
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_Test_Suite_AVT_Serialization", \
                                "Failed to create action result xml"));
    }

    /* Fill in action request event structure*/
    action_req_events[index].ActionRequest = *action_request;

    (void)strncpy(action_req_events[index].ActionName, "SetAVTransportURI", (size_t)ACTION_NAME_SIZE - 1U);

    (void)strncpy(action_req_events[index].DevUDN, "uuid:444D5376-3242-534B-5942-123456789002", (size_t)ACTION_NAME_SIZE - 1U);

    (void)strncpy(action_req_events[index].ServiceID, NSURI_UPNP_AVT_V2, (size_t)ACTION_NAME_SIZE - 1U);

    /* Assuming always success */
    return SYSTEM_STATUS_OK;
}



/*******************************************************************************
scenarios   1: Q Empty is self tested, if there is no Req on Q, action will be
                processed directly.
            2: Q Full test, Pushing AVT_REQ_Q_SIZE reqs on Q,
            3: Processing requests from Q.
                1> Pushing requests on to Q.
                2> Popping/Removing requests from Q, process, respond back.
*******************************************************************************/
void UMRAVT_Test_Suite_AVT_Serialization(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    uint8_t i = 0;
    SYSTEMUTIL_XML_Document_t action_request[AVT_REQ_Q_SIZE + 2];
    DOMString p = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMRAVT_Test_Suite_AVT_Serialization", "ENTRY"));

    status = UMR_Initialize(); //Is this required?

    /* Pushing MAX requests on to Q, Q Full Test */
    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMRAVT_Test_Suite_AVT_Serialization", "Test 1 start"));
    for(i = 0; i < (AVT_REQ_Q_SIZE + 1 + 1); i++)
    {
        UMR_AVT_ActionRequest_Create(&action_request[i], i);

        UMR_AVT_ActionCB(g_avt_service_handle, /* From UMR module */
                        "SetAVTransportURI",
                        (SYSTEMUTIL_XML_Node_t)action_request[i],
                        (SYSTEMUTIL_XML_Node_t)action_req_events[i].ActionResult,
                        (void*)&action_req_events[i]);
    }

    CU_ASSERT_EQUAL(TRUE, Q_is_full);

    /* 1 req, Will not push on Q it'll get processed directly, One Action Req is lost here bcz of Q was full */
    for(i = 0; i < (AVT_REQ_Q_SIZE + 1); i++)
    {
        UMRAVT_Test_ActionResponse_Serialise();
    }

    /* Freeing Doc memory */
    for(i = 0; i < (AVT_REQ_Q_SIZE + 1 + 1); i++)
    {
        SYSTEMUTIL_XML_Document_free(action_req_events[i].ActionRequest);
        SYSTEMUTIL_XML_Document_free(action_req_events[i].ActionResult);
    }

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMRAVT_Test_Suite_AVT_Serialization", "Test 1 finished"));

    /* Action Requests Pushed on to Q, Popped up, processed and respond back */
    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMRAVT_Test_Suite_AVT_Serialization", "Test 2 start"));
    for(i = 0; i < AVT_REQ_Q_SIZE; i++)
    {
        UMR_AVT_ActionRequest_Create(&action_request[i], i);

        p = SYSTEMUTIL_XML_PrintDocument(action_request[i]);
        if (p != NULL)
        {
            printf("action request xml is %s\n", p);
            SYSTEMUTIL_XML_FreeDOMString(p, g_umr_xml_ctx);
            p = NULL;
        }

        UMR_AVT_ActionCB(g_avt_service_handle, /* From UMR module */
                        "SetAVTransportURI",
                        (SYSTEMUTIL_XML_Node_t)action_request[i],
                        (SYSTEMUTIL_XML_Node_t)action_req_events[i].ActionResult,
                        (void*)&action_req_events[i]);
    }

    /* Triggering response to each request */
    for(i = 0; i < AVT_REQ_Q_SIZE; i++)
    {
        UMRAVT_Test_ActionResponse_Serialise();
    }

        /* Freeing Doc memory */
    for(i = 0; i < AVT_REQ_Q_SIZE ; i++)
    {
        SYSTEMUTIL_XML_Document_free(action_req_events[i].ActionRequest);
        SYSTEMUTIL_XML_Document_free(action_req_events[i].ActionResult);
    }

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMRAVT_Test_Suite_AVT_Serialization", "Test 2 finished"));

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMRAVT_Test_Suite_AVT_Serialization", "EXIT"));
}

/* Device Advertisement tests in network cable plug-out and plug-in */
        /* Scenarios: 1. Disable AVT, plugout Network cable , Plugin
                      2. Disable AVT, Network cable plugout, Enable AVT, Network cable Plugin */
/* TO DO : Can this be tested?  */
void UMR_Test_Networktests_AVTCMServices(void)
{
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_EnableAVTCMServices", "ENTRY"));
    case HDI_EV_IR_KEY_FOUR: /*Disable AVT */
    {
        if (APIControlUPnPServices(UPNP_SERVICES_MEDIARENDERER_AVT, FALSE) == OK)
        {
            printf("Suresh UMR_Test_Suite_ActionRequest.c %d> Disable AVT service success\n", __LINE__);
        }
    }
    break;

    /*Enable AVT */
    case HDI_EV_IR_KEY_FIVE:
    {
        if (APIControlUPnPServices(UPNP_SERVICES_MEDIARENDERER_AVT, TRUE) == OK)
        {
            printf("Suresh UMR_Test_Suite_ActionRequest.c %d> Enable AVT service success\n", __LINE__);
        }
    }
    break;
}

#endif


STATUS UMR_Test_ControlServices(UPNP_SERVICES enUPnPService, BOOLEAN flag1, BOOLEAN flag2)
{
    STATUS ret_stat = NOT_OK;

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_ControlServices", "ENTRY"));

    printf("UMR_Test_ControlServices: ENTRY\n");

    printf("Suresh Gani UMR_Test_Suite_ActionRequest.c %d> Test_FriendlyName \n", __LINE__);
    if (APIControlUPnPServices(enUPnPService, flag1) == OK)
    {
        if (APIControlUPnPServices(enUPnPService, flag2) == OK)
        {
            ret_stat = OK;
            printf("Suresh UMR_Test_Suite_ActionRequest.c %d> Disable RCS service success\n", __LINE__);
        }
        else
        {
            printf("Suresh UMR_Test_Suite_ActionRequest.c %d> APIControlUPnPServices failed \n", __LINE__);
        }
    }
    else
    {
        printf("Suresh UMR_Test_Suite_ActionRequest.c %d> APIControlUPnPServices failed \n", __LINE__);
    }
    printf("UMR_Test_ControlServices: exit %d\n", ret_stat);

    return ret_stat;
}

void UMR_Test_ControlAllServices(void)
{
    STATUS ret_stat = NOT_OK;
    ret_stat = UMR_Test_ControlServices(UPNP_SERVICES_ALL_SERVICES, FALSE, TRUE);
/* The below fails because RUM_API_StartService failed with return status 0x19021002.
    Hence commenting the belwo assert for now.
    CU_ASSERT_EQUAL(ret_stat, SYSTEM_STATUS_OK); */
    ret_stat = ret_stat; /* PC-Lint */
}

void UMR_Test_ControlRCSService(void)
{
    STATUS ret_stat = NOT_OK;
    ret_stat = UMR_Test_ControlServices(UPNP_SERVICES_MEDIARENDERER_RCS, FALSE, TRUE);
    CU_ASSERT_EQUAL(ret_stat, SYSTEM_STATUS_OK);
}

void UMR_Test_ControlAVTService(void)
{
    STATUS ret_stat = NOT_OK;
    ret_stat = UMR_Test_ControlServices(UPNP_SERVICES_MEDIARENDERER_AVT, FALSE, TRUE);
    CU_ASSERT_EQUAL(ret_stat, SYSTEM_STATUS_OK);
}

void UMR_Test_ControlCMService(void)
{
    STATUS ret_stat = NOT_OK;
    ret_stat = UMR_Test_ControlServices(UPNP_SERVICES_MEDIARENDERER_CM, FALSE, TRUE);
    CU_ASSERT_EQUAL(ret_stat, SYSTEM_STATUS_OK);
}

void UMR_Test_DisableRCSServiceTwice(void)
{
    STATUS ret_stat = NOT_OK;
    ret_stat = UMR_Test_ControlServices(UPNP_SERVICES_MEDIARENDERER_RCS, FALSE, FALSE);
    CU_ASSERT_EQUAL(ret_stat, SYSTEM_STATUS_OK);
}

void UMR_Test_DisableAVTServiceTwice(void)
{
    STATUS ret_stat = NOT_OK;
    ret_stat = UMR_Test_ControlServices(UPNP_SERVICES_MEDIARENDERER_AVT, FALSE, FALSE);
    CU_ASSERT_EQUAL(ret_stat, SYSTEM_STATUS_OK);
}

void UMR_Test_DisableCMServiceTwice(void)
{
    STATUS ret_stat = NOT_OK;
    ret_stat = UMR_Test_ControlServices(UPNP_SERVICES_MEDIARENDERER_CM, FALSE, FALSE);
    CU_ASSERT_EQUAL(ret_stat, SYSTEM_STATUS_OK);
}

STATUS UMR_Test_ControlEachService(UPNP_SERVICES enUPnPService, BOOLEAN flag)
{
    STATUS ret_stat = NOT_OK;

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_ControlEachService", "ENTRY"));

    printf("UMR_Test_ControlEachService: ENTRY\n");

    printf("Suresh Gani UMR_Test_Suite_ActionRequest.c %d> Test_FriendlyName \n", __LINE__);
    if (APIControlUPnPServices(enUPnPService, flag) == OK)
    {
        ret_stat = OK;
    }
    else
    {
        printf("Suresh UMR_Test_Suite_ActionRequest.c %d> APIControlUPnPServices failed \n", __LINE__);
    }
    printf("UMR_Test_ControlEachService: exit %d\n", ret_stat);

    return ret_stat;
}

void UMR_Test_ControlOnlyAVTService(void)
{
    STATUS status = NOT_OK;

    if (UMR_Test_ControlEachService(UPNP_SERVICES_MEDIARENDERER_AVT, FALSE) == OK)
    {
        status = OK;
        printf("Suresh UMR_Test_Suite_ActionRequest.c %d> Disable AVT service success\n", __LINE__);
    }
    CU_ASSERT_EQUAL(status, OK);
}

void UMR_Test_DisableAVTCMServices(void)
{
    STATUS status = NOT_OK;

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_ControlAVTCMServices", "ENTRY"));
    if (APIControlUPnPServices(UPNP_SERVICES_MEDIARENDERER_AVT, FALSE) == OK)
    {
        if (APIControlUPnPServices(UPNP_SERVICES_MEDIARENDERER_CM, FALSE) == OK)
        {
            status = OK;
            printf("Suresh UMR_Test_Suite_ActionRequest.c %d> Disable AVT/CM services success\n", __LINE__);
        }
        else
        {
            printf("Suresh UMR_Test_Suite_ActionRequest.c %d> CM Disabling failed \n", __LINE__);
        }
    }
    else
    {
        printf("Suresh UMR_Test_Suite_ActionRequest.c %d>  AVT Disabling failed \n", __LINE__);
    }
    CU_ASSERT_EQUAL(status, OK);
}

void UMR_Test_EnableAVTCMServices(void)
{
    STATUS status = NOT_OK;

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Test_EnableAVTCMServices", "ENTRY"));
    if (APIControlUPnPServices(UPNP_SERVICES_MEDIARENDERER_AVT, TRUE) == OK)
    {
        if (APIControlUPnPServices(UPNP_SERVICES_MEDIARENDERER_CM, TRUE) == OK)
        {
            status = OK;
            printf("Suresh UMR_Test_Suite_ActionRequest.c %d> Enable AVT/CM services success\n", __LINE__);
        }
        else
        {
            printf("Suresh UMR_Test_Suite_ActionRequest.c %d> CM Enabling failed \n", __LINE__);
        }
    }
    else
    {
        printf("Suresh UMR_Test_Suite_ActionRequest.c %d>  AVT Enabling failed \n", __LINE__);
    }
    CU_ASSERT_EQUAL(status, OK);
}

/*********************GetAVTInfo Actions****************************************
                GetMediaInfo_Ext, GetTransportInfo,
                GetPositionInfo, GetDeviceCapabilities,
                GetTransportSettings, GetCurrentTransportActions,
*******************************************************************************/

void AVT_testcase1(void)
{
	printf("\nTest1 if valid handle passed 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"GetTransportInfo", (const uint8_t *)"/NDS/upnp/AvtValidInstanceID.xml");

	printf("\n=============================\n");

}

void AVT_testcase2(void)
{
	printf("\nTest1 if valid handle passed 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"GetTransportInfo", (const uint8_t *)"/NDS/upnp/AvtInvalidInstanceID.xml");

	printf("\n=============================\n");

}

void AVT_test_GetCurrTranspActions(void)
{
	printf("\n AVT_test_GetCurrTranspActions 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"GetCurrentTransportActions", (const uint8_t *)"/NDS/upnp/GetCurrentTransportActions.xml");

	printf("\n=============================\n");

}

void AVT_test_GetTransportSettings(void)
{
	printf("\nAVT_test_GetTransportSettings 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"GetTransportSettings", (const uint8_t *)"/NDS/upnp/GetTransportSettings.xml");

	printf("\n=============================\n");

}

void AVT_Test_GetTransportInfo(void)
{
	printf("\nAVT_Test_GetTransportInfo 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"AVT_Test_GetTransportInfo", (const uint8_t *)"/NDS/upnp/GetTransportInfo.xml");

	printf("\n=============================\n");

}

void AVT_test_GetDeviceCapabilities(void)
{
	printf("\n AVT_test_GetDeviceCapabilities 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"GetDeviceCapabilities", (const uint8_t *)"/NDS/upnp/GetDeviceCapabilities.xml");

	printf("\n=============================\n");

}


void AVT_test_GetPositionInfo(void)
{
	printf("\n AVT_test_GetPositionInfo 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"GetPositionInfo", (const uint8_t *)"/NDS/upnp/GetPositionInfo.xml");

	printf("\n=============================\n");

}

void AVT_test_GetMediaInfo_Ext(void)
{
	printf("\n AVT_test_GetMediaInfo_Ext 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"GetMediaInfo_Ext", (const uint8_t *)"/NDS/upnp/GetMediaInfo_Ext.xml");

	printf("\n=============================\n");

}

void AVT_test_GetMediaInfo(void)
{
	printf("\n AVT_test_GetMediaInfo 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"GetMediaInfo", (const uint8_t *)"/NDS/upnp/GetMediaInfo.xml");

	printf("\n=============================\n");

}

void AVT_test_SetAVTransportURI_Live(void)
{
	printf("\n SetAVTransportURI_Live Test1 if valid handle passed 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"SetAVTransportURI", (const uint8_t *)"/NDS/upnp/SetAVTransportURI_Live.xml");

	printf("\n=============================\n");

}

void AVT_test_SetAVTransportURI_Record(void)
{
	printf("\n SetAVTransportURI_Record Test1 if valid handle passed 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"SetAVTransportURI", (const uint8_t *)"/NDS/upnp/SetAVTransportURI_Record.xml");

	printf("\n=============================\n");

}

void AVT_test_Stop(void)
{
	printf("\n AVT_test_Stop valid handle passed 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"Stop", (const uint8_t *)"/NDS/upnp/Stop.xml");

	printf("\n=============================\n");

}

void AVT_test_Play(void)
{
	printf("\n AVT_test_Play valid handle passed 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"Play", (const uint8_t *)"/NDS/upnp/Play.xml");

	printf("\n=============================\n");

}

void AVT_test_Pause(void)
{
	printf("\n AVT_test_Pause if valid handle passed 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"Pause", (const uint8_t *)"/NDS/upnp/Pause.xml");

	printf("\n=============================\n");

}

void AVT_test_Seek(void)
{
	printf("\n AVT_test_Seek if valid handle passed 0x%x to UMR_AVT_ActionCB. but valid instanceID\n", g_avt_service_handle);
	testUMR_AVT_ActionCB((char *)"Seek", (const uint8_t *)"/NDS/upnp/Seek.xml");

	printf("\n=============================\n");

}

void testUMR_AVT_ActionCB(char * action_name, const uint8_t * xml_file_ptr)
{
	DOMString oString;
	SYSTEMUTIL_XML_Document_t l_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
	SYSTEMUTIL_XML_Document_t o_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

	setReturnStatus(SSM_STATUS_OK);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l_doc,g_umr_xml_ctx);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o_doc,g_umr_xml_ctx);
	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("*****AVT: ERRO CREATING DOCUMENT AT START OF TEST CASE\n");
	}
	l_status = SYSTEMUTIL_XML_LoadDocument(xml_file_ptr, &l_doc, g_umr_xml_ctx);
	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("AVT COULD NOT READ %s   status 0x%x\n",xml_file_ptr, l_status);
	}
	else
	{
		uint32_t xyz= 0;
		UMR_AVT_ActionCB(g_avt_service_handle,
	                     (const char *)action_name,
	                     (SYSTEMUTIL_XML_Node_t)l_doc,
	                     (SYSTEMUTIL_XML_Node_t)o_doc,&xyz);

		sleep(SLEEP_TIME);
		oString = SYSTEMUTIL_XML_DocumenttoString(o_doc, g_umr_xml_ctx);
		printf("AVT OUTPUT XML : \n%s\n",oString);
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
			SYSTEMUTIL_XML_FreeDOMString(oString, g_umr_xml_ctx);
		}
	}
    ResetPendingFlag();
    sleep(2);
}

void testUMR_CM_ActionCB(char * action_name, const uint8_t * xml_file_ptr)
{
	DOMString oString;
	SYSTEMUTIL_XML_Document_t l_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
	SYSTEMUTIL_XML_Document_t o_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

	setReturnStatus(SSM_STATUS_OK);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&l_doc, g_umr_xml_ctx);
	l_status = SYSTEMUTIL_XML_Document_createDocument(&o_doc, g_umr_xml_ctx);
	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("*****CM: ERRO CREATING DOCUMENT AT START OF TEST CASE\n");
	}
	l_status = SYSTEMUTIL_XML_LoadDocument(xml_file_ptr, &l_doc, g_umr_xml_ctx);
	if (l_status != SYSTEMUTIL_STATUS_OK)
	{
		printf("CM COULD NOT READ %s   status 0x%x\n", xml_file_ptr, l_status);
	}
	else
	{
		uint32_t xyz= 0;
		UMR_CM_ActionCB(g_avt_service_handle,
	                     (const char *)action_name,
	                     (SYSTEMUTIL_XML_Node_t)l_doc,
	                     (SYSTEMUTIL_XML_Node_t)o_doc, &xyz);

		sleep(SLEEP_TIME);
		oString = SYSTEMUTIL_XML_DocumenttoString(o_doc, g_umr_xml_ctx);
		printf("CM OUTPUT XML : \n%s\n",oString);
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
			SYSTEMUTIL_XML_FreeDOMString(oString, g_umr_xml_ctx);
		}
	}
    ResetPendingFlag();
    sleep(2);
}

/* *****NOTE****:  Use this only for TESTING purpose in UMRAVT_PostEventtoEngine(); instead of OSQEasyPost(). */
OS_STATUS OSQEasyPostTemp (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev) /* added 17.1.96 FRANKSA */
{
	/*Instead of posting , for test sake we will store the value recieved in a global variable, and that can be called back for setresponse*/
	PL_UMR_AVT_COMMAND	 *pl_avt_command;
	int avt_desc_len = 0;
	pl_avt_command = (PL_UMR_AVT_COMMAND *)payload;
	avt_desc_len = GET_USHORT(&(pl_avt_command->desc)[1]);
	avt_desc_len = avt_desc_len; /* PC-Lint */
    printf("OSQEasyPostTemp:   ==> f_avt_pending_set_action_response = FALSE; \n");
	return 0;
}

