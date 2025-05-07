/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "systemstring.h"

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#endif
#include "ca_core.h"
#include "cmi_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "coredbg.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "svmhnsm.h"

/* Component Includes */
#include "hnsm_internal.h"
#include "hnsm_mem.h"
#include "hnsm_xml.h"
#include "hnsm_log.h"
#include "hnsm_xml_util.h"

const char* HNSM_XML_ActionNames[] =
{
        "UNDEF",
        "u:PrepareForConnection",
        "u:ConnectionComplete",
        "u:SetNextAVTransportURI",
        "u:SetAVTransportURI",
        "u:Play",
        "u:Seek",
        "u:Stop",
        "u:X_NDS_GetPlaybackInfo",
        "u:X_NDS_PVR_Seek",
        "u:GetTransportInfo",
        "u:Pause",
        "u:X_NDS_PVR_GetDurationInfo",
        "u:X_NDS_PVR_GetRecordedItems",
        "u:X_NDS_PVR_SetKeepAlive",
        "u:X_CISCO_GetServiceListUpdate",
        "u:X_CISCO_StartRB",
        "u:X_NDS_PVR_SetDisplayTarget",
        "u:X_NDS_PVR_GetPositionInfo"
};

char * HNSM_XML_ActionResponseNames[] =
{
    "UNDEF",
    "u:PrepareForConnectionResponse",
    "u:ConnectionCompleteResponse",
    "u:SetNextAVTransportURIResponse",
    "u:SetAVTransportURIResponse",
    "u:PlayResponse",
    "u:SeekResponse",
    "u:StopResponse",
    "u:X_NDS_GetPlaybackInfoResponse",
    "u:X_NDS_PVR_SeekResponse",
    "u:GetTransportInfoResponse",
    "u:PauseResponse",
    "u:X_NDS_PVR_GetDurationInfoResponse",
    "u:X_NDS_PVR_SetDisplayTargetResponse",
    "u:X_NDS_PVR_SetKeepAliveResponse",
    "u:X_CISCO_GetServiceListUpdateResponse",
    "u:X_CISCO_StartRBResponse",
    "u:X_NDS_PVR_GetRecordedItemsResponse",
    "u:X_NDS_PVR_GetPositionInfoResponse"
};

#define SYSTEMOBJECT_PSI_BA_MAX_BYTES                   (1024U)


#ifdef ENABLE_MEDIA_GATEWAY

static BYTE *f_scan_point = 0;

/*
*  ! static function declarations.
*/
static void HNSM_XML_ConvertFractionToSpeed(BYTE* speed_str,LONG* speed_val);
static void HNSM_XML_PositionStringToOffsetAndPosition(BYTE* position_str, UBYTE* offset, LONG * position);

BYTE * HNSM_XML_Strtok(BYTE *str, register const BYTE *delim);
static HNSM_INT_STATUS HNSM_XML_ParseActionType(SYSTEMUTIL_XML_Node_t node, HNSM_XML_Action* action);

static HNSM_XML_ActionType HNSM_XML_ActionStr2ActionType(const UBYTE* action_name);
static HNSM_INT_STATUS HNSM_XML_TransportStateGenerateDoc(E_HNSM_XML_TRANSPORT_STATE transport_state,
                                                     SYSTEMUTIL_XML_Element_t instance_elem);
static HNSM_INT_STATUS HNSM_XML_RBStatusGenerateDoc(E_HNSM_XML_RB_STATUS rb_status,
                                                     SYSTEMUTIL_XML_Element_t instance_elem);
static HNSM_INT_STATUS HNSM_XML_TransportStatusGenerateDoc(HNSM_INT_STATUS transport_status,
                                                      SYSTEMUTIL_XML_Element_t instance_elem);
static char *ConvertStatusIntoStr(HNSM_INT_STATUS status) ;
static const char* ConvertTransportStateEnumIntoStr(E_HNSM_XML_TRANSPORT_STATE transportState) ;
static const char* ConvertRBStatusEnumIntoStr(E_HNSM_XML_RB_STATUS rbStatus);
static double HNSM_XML_Trunc(double x);
static HNSM_INT_STATUS HNSM_XML_ConvertStrToMetaURI(const DOMString metaURI_str,HNSM_XML_AVT_URIMetaData* pMetaURI);

static HNSM_INT_STATUS HNSM_XmlPrepareForConnectionParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node);
static HNSM_INT_STATUS HNSM_XmlForAVTGetPlaybackInfoParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node);
static HNSM_INT_STATUS HNSM_XmlForAVTSetPlayPositionParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node);

static HNSM_INT_STATUS HNSM_XmlSetAVTransportURIParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node);
static HNSM_INT_STATUS HNSM_XmlForAVTPlayParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node);
static HNSM_INT_STATUS HNSM_XmlForAVTPauseParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node);

static HNSM_INT_STATUS HNSM_XmlPrepareForConnectionActionResGenerateNode(SYSTEMUTIL_XML_Node_t node,
    const HNSM_XML_Results* results);

static HNSM_INT_STATUS HNSM_XmlGetPlaybackInfoActionResGenerateNode(SYSTEMUTIL_XML_Node_t node,
    const HNSM_XML_Results* results);

static HNSM_INT_STATUS HNSM_XML_NewPMTGenerateDoc(HNSM_XML_VariableState_PMTData pmtData,
                                                     SYSTEMUTIL_XML_Element_t instance_elem);

static HNSM_INT_STATUS HNSM_XML_NewLicenseDataUpdateGenerateDoc(HNSM_XML_VariableState_LicenseData license_data,
                                                    SYSTEMUTIL_XML_Element_t instance_elem);

static HNSM_INT_STATUS HNSM_XML_NewEitPfUpdateGenerateDoc(HNSM_XML_VariableState_EitPfData eit_pf_data,
                                                    SYSTEMUTIL_XML_Element_t instance_elem);

static HNSM_INT_STATUS HNSM_XML_NewSignalStatusUpdateGenerateDoc(
                                                    HNSM_MGW_STATUS signal_status,
                                                    SYSTEMUTIL_XML_Element_t instance_elem);

static HNSM_INT_STATUS HNSM_XML_CADRMStatusGenerateDoc(HNSM_XML_VariableState_CADRMStatus caDRMStatus,
                                                        SYSTEMUTIL_XML_Element_t instance_elem);

static HNSM_INT_STATUS HNSM_XML_CADRMFingerPrintGenerateDoc(
                                                        HNSM_XML_VariableState_CADRM_FingerPrint caDrmFingerPrint,
                                                        SYSTEMUTIL_XML_Element_t instance_elem);

static HNSM_INT_STATUS HNSM_XML_PRGenerateDoc(HNSM_XML_VariableState_PRData pr_data,
                                                    SYSTEMUTIL_XML_Element_t instance_elem);

static const char* ConvertSignalStatusEnumIntoStr(HNSM_MGW_STATUS signalStatus);

static HNSM_INT_STATUS HNSM_XmlKeepAliveParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node);

static HNSM_INT_STATUS HNSM_XML_BMSServiceListUpdateGenerateNode(SYSTEMUTIL_XML_Node_t node,
    const HNSM_XML_Results* results);
static HNSM_INT_STATUS HNSM_XML_BMSServiceListUpdateGenerateDoc(
                                                        HNSM_SERVICE_LIST_UPDATE_INFO serviceListUpdate,
                                                        SYSTEMUTIL_XML_Element_t instance_elem);
#endif


#ifdef ENABLE_MEDIA_GATEWAY_CLIENT

static HNSM_MGW_STATUS ConvertSignalStatusStateStrIntoEnum(const char *signalStatus);

static E_HNSM_XML_TRANSPORT_STATE ConvertTransportStateStrIntoEnum(const char *transportState);

static HNSM_INT_STATUS ConvertStrToStatus(const char *StatusStr);
static HNSM_MGW_STATUS ConvertRBStatusStateStrIntoEnum(const char *RBStatus);

static HNSM_INT_STATUS HNSM_XmlPrepareForConnectionGenerateDoc(
                                                        _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                                        _HNSM_IN_ const HNSM_XML_Action *action,
                                                        _HNSM_IN_ const BYTE **action_name,
                                                        _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx);

static HNSM_INT_STATUS HNSM_XmlAvTransportUriGenerateDoc(
                                                    _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                                    _HNSM_IN_ const HNSM_XML_Action *action,
                                                    _HNSM_IN_ const BYTE **action_name,
                                                    _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx);

static HNSM_INT_STATUS HNSM_XmlPlayGenerateDoc(
                                            _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                            _HNSM_IN_ const HNSM_XML_Action *action,
                                            _HNSM_IN_ const BYTE **action_name);

static HNSM_INT_STATUS HNSM_XmlGeneralGenerateDoc(
                                    _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                    _HNSM_IN_ const HNSM_XML_Action *action,
                                    _HNSM_IN_ const BYTE **action_name);

static HNSM_INT_STATUS HNSM_XmlFormMetaDataXML(
                                        _HNSM_IN_ const HNSM_XML_AVT_URIMetaData* pMetaURI,
                                        _HNSM_IN_ DOMString* metaURI_str,
                                        _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx);

static HNSM_INT_STATUS HNSM_XmlConnectionCompleteGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                         const HNSM_XML_Action *action,
                                                         const BYTE **action_name);

static HNSM_INT_STATUS HNSM_XmlKeepAliveGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                   const HNSM_XML_Action *action,
                                                   const BYTE **action_name);

static HNSM_INT_STATUS HNSM_XmlAVTPauseGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                   const HNSM_XML_Action *action,
                                                   const BYTE  **action_name);

static HNSM_INT_STATUS HNSM_XmlAVTGetPlaybackInfoGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                   const HNSM_XML_Action *action,
                                                   const BYTE  **action_name);

static HNSM_INT_STATUS HNSM_XmlAVTSetPositionGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                   const HNSM_XML_Action *action,
                                                   const BYTE  **action_name);

static HNSM_INT_STATUS HNSM_XmlServiceListUpdateGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                         const HNSM_XML_Action *action,
                                                         const BYTE **action_name);

static UBYTE* HNSM_XML_ConvertBase64toByteArray(
                                        _HNSM_IN_ const UBYTE* buffer_base64,
                                        _HNSM_IN_ ULONG buffer_length,
                                        _HNSM_OUT_ ULONG* actual_length);

static HNSM_INT_STATUS HNSM_AddEitPfDataUpdateVariableToOutputBuffer(
                                                _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                                _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                                _HNSM_OUT_  HNSM_XML_VariableState* output_buf);

static HNSM_INT_STATUS HNSM_AddNewServiceListUpdateStatusVariableToOutputBuffer(
                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                            _HNSM_OUT_  HNSM_XML_VariableState* output_buf);

static HNSM_INT_STATUS HNSM_AddCADRMStatusVariableToOutputBuffer(
                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                            _HNSM_OUT_  HNSM_XML_VariableState* output_buf);
static HNSM_INT_STATUS HNSM_AddCADRMFingerPrintToOutputBuffer(
                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                            _HNSM_OUT_  HNSM_XML_VariableState* output_buf);

static HNSM_INT_STATUS HNSM_AddPRDataToOutputBuffer(
                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                            _HNSM_OUT_  HNSM_XML_VariableState* output_buf);

HNSM_INT_STATUS HNSM_AddReviewBufferStateVariableToOutputBuffer(
                                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                            _HNSM_OUT_ HNSM_XML_VariableState* output_buf);
#endif


#ifdef ENABLE_MEDIA_GATEWAY

/*
*  ! External function definition.
*/
HNSM_INT_STATUS HNSM_XML_StateVariable_GenerateDoc(SYSTEMUTIL_XML_Document_t* doc_param,
                                        const HNSM_XML_VariableState variable_state_arr[],
                                        BYTE** name_of_state_variable,
                                        ULONG num_variable_state)
{
    /* function return status */
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element;
    SYSTEMUTIL_XML_Element_t instance_elem = NULL;
    ULONG i = 0U;
    SYSTEMUTIL_XML_Document_t doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_StateVariable_GenerateDoc"));
    HNSM_LOG_FN_ENTRY();
    HNSM_LOG_XML( (HNSM_TRACE_INFO_INFO,"Start. num_variable_state = %d", num_variable_state));

    if (SYSTEMUTIL_STATUS_OK !=  SYSTEMUTIL_XML_Document_createDocument(&doc,
                                                    HNSM_Mem_GetContextHandle()))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"SYSTEMUTIL_XML_Document_createDocument  failure"));
    }
    else if(variable_state_arr!=NULL && variable_state_arr[0].variable_type == E_HNSM_XML_VariableType_BMS_ServiceListUpdate)
    {
        *doc_param = doc;

        if (HNSM_INT_STATUS_OK != HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) doc,
                                                            (const DOMString)HNSM_XML_STATE_VARIABLE_LAST_CHANGE,
                                                            (const DOMString)HNSM_XML_ATTR_NS_NAME_STR,
                                                            (const DOMString)HNSM_XML_BMS_SERVICE_TEMPLATE,
                                                            &root_element))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_XML_UTIL_AppendNewChildElementNS  failure"));
        }
        else
        {
            *name_of_state_variable = (BYTE *)HNSM_XML_STATE_VARIABLE_LAST_CHANGE;

             /*At initialization empty XML is created*/
             if (num_variable_state != 0U)
             {
                  status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t)root_element,
                                                    (const DOMString)HNSM_XML_INSTANCE_ID,
                                                    (const DOMString)HNSM_XML_INSTANCE_ID_VAL,
                                                    variable_state_arr[0].InstanceID,
                                                    &instance_elem);
             }

            HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_AppendChildElementWithAttrInt ,status : %d num_variable_state %d",
                    status , num_variable_state));

            if (IS_HNSM_STATUS_OK(status))
            {
                for (i = 0U; i < num_variable_state; i++)
                {
                    switch (variable_state_arr[i].variable_type)
                    {
                        case E_HNSM_XML_VariableType_BMS_ServiceListUpdate:
                            status = HNSM_XML_BMSServiceListUpdateGenerateDoc(variable_state_arr[i].specific.serviceListUpdate,
                                                                               instance_elem);
                            break;
                        default:
                            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"unsupported variable type = (0x%x)",
                                    variable_state_arr[i].variable_type));
                            status = HNSM_INT_STATUS_NOT_OK;
                            break;
                    }
                    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"HNSM_XML_StateVariable_GenerateDoc,status : %d",status ));
                 }/*End of For*/
            }
        }/*AppendNewChildElementNS*/
    }
    else
    {
        *doc_param = doc;

        if (HNSM_INT_STATUS_OK != HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) doc,
                                                            (const DOMString)HNSM_XML_STATE_VARIABLE_LAST_CHANGE,
                                                            (const DOMString)HNSM_XML_ATTR_NS_NAME_STR,
                                                            (const DOMString)HNSM_XML_AVT_SERVICE_TEMPLATE,
                                                            &root_element))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_XML_UTIL_AppendNewChildElementNS  failure"));
        }
        else
        {
            *name_of_state_variable = (BYTE *)HNSM_XML_STATE_VARIABLE_LAST_CHANGE;

             /*At initialization empty XML is created*/
             if (num_variable_state != 0U)
             {
                  status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t)root_element,
                                                    (const DOMString)HNSM_XML_INSTANCE_ID,
                                                    (const DOMString)HNSM_XML_INSTANCE_ID_VAL,
                                                    variable_state_arr[0].InstanceID,
                                                    &instance_elem);
             }

            HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_AppendChildElementWithAttrInt ,status : %d num_variable_state %d",
                    status , num_variable_state));

            if (IS_HNSM_STATUS_OK(status))
            {
                for (i = 0U; i < num_variable_state; i++)
                {
                    switch (variable_state_arr[i].variable_type)
                    {
                        case E_HNSM_XML_VariableType_AVT_TransportState:
                            status = HNSM_XML_TransportStateGenerateDoc(variable_state_arr[i].specific.transportState,
                                                                     instance_elem);
                            break;
                        case E_HNSM_XML_VariableType_AVT_TransportStatus:
                            status = HNSM_XML_TransportStatusGenerateDoc(variable_state_arr[i].specific.transportStatus,
                                                                instance_elem);
                            break;
                        case E_HNSM_XML_VariableType_AVT_NewPSI:
                            status = HNSM_XML_NewPMTGenerateDoc(variable_state_arr[i].specific.pmtData,
                                                                instance_elem);
                            break;

                        case E_HNSM_XML_VariableType_AVT_LicenseDataUpdate:
                             status = HNSM_XML_NewLicenseDataUpdateGenerateDoc(variable_state_arr[i].specific.licenseData,
                                                                               instance_elem);
                             break;
                        case E_HNSM_XML_VariableType_AVT_EitPfUpdate:
                             status = HNSM_XML_NewEitPfUpdateGenerateDoc(variable_state_arr[i].specific.eitpfData,
                                                                            instance_elem);
                             break;
                        case E_HNSM_XML_VariableType_AVT_SSI:
                             status = HNSM_XML_NewSignalStatusUpdateGenerateDoc(variable_state_arr[i].specific.signalStatus,
                                                                               instance_elem);
                             break;
                        case E_HNSM_XML_VariableType_AVT_CADRMStatus:
                             status = HNSM_XML_CADRMStatusGenerateDoc(variable_state_arr[i].specific.caDrmStatus,
                                                                               instance_elem);
                             break;
                        case E_HNSM_XML_VariableType_AVT_CADRM_FingerPrint:
                             status = HNSM_XML_CADRMFingerPrintGenerateDoc(variable_state_arr[i].specific.caDrmFingerPrint,
                                                                               instance_elem);
                             break;
                        case E_HNSM_XML_VariableType_AVT_RBStatus:
                            status = HNSM_XML_RBStatusGenerateDoc(variable_state_arr[i].specific.rbStatus,
                                                                              instance_elem);
                            break;
                        case E_HNSM_XML_VariableType_AVT_PRUpdate:
                            status = HNSM_XML_PRGenerateDoc(variable_state_arr[i].specific.prData,
                                                                                instance_elem);
                            break;

                        default:
                            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"unsupported variable type = (0x%x)",
                                    variable_state_arr[i].variable_type));
                            status = HNSM_INT_STATUS_NOT_OK;
                            break;
                    }
                    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"HNSM_XML_StateVariable_GenerateDoc,status : %d",status ));
                 }/*End of For*/
            }
        }/*AppendNewChildElementNS*/
    }/*createDocument*/

    HNSM_LOG_FN_EXIT();
    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"HNSM_XML_StateVariable_GenerateDoc, return status : %d",status ));

    return status;
}


/*
 * FIXME!
 * 1. If the util functions return NULL strings, and those are fed into
 *  strtol(), this function will crash: strtol does not necessarily handle bad input.
 * 2. This function relies on HNSM_XML_UTILGetTextElemValue() and HNSM_XML_UTILGetNextElemTextValue()--
 *  which iterate through the XML document.  There is no checking that the element name is correct!
 *  It's OK to require the XML elements in a given order, but we need to verify that it makes sense.
 *
 * HIGH RISK!
 */
HNSM_INT_STATUS HNSM_XML_Action_ParseNode(SYSTEMUTIL_XML_Node_t node, HNSM_XML_Action* action)
{
    /* function return status */
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    const UBYTE* action_name;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_Action_ParseNode"));
    HNSM_LOG_FN_ENTRY();

   do
    {
        if (action == NULL)
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"action params is NULL"));
            break;
        }

        HNSM_XmlUtilPrintNode( node, HNSM_Mem_GetContextHandle());
        if (NULL == (action_name = (UBYTE *) SYSTEMUTIL_XML_Node_getNodeName((SYSTEMUTIL_XML_Node_t) node)))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"action node name  is NULL"));
            break;
        }

        action->action_type = HNSM_XML_ActionStr2ActionType(action_name);
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO," action name: %s action Type %d", action_name , action->action_type));

       status = HNSM_XML_ParseActionType(node, action);

    }while(0);

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO," return status = 0x%x",  status));
    HNSM_LOG_FN_EXIT();

    return status;
}

static HNSM_INT_STATUS HNSM_XML_ParseActionType(SYSTEMUTIL_XML_Node_t node, HNSM_XML_Action* action)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Node_t child_node;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_ParseActionType"));
    HNSM_LOG_FN_ENTRY();

    child_node = SYSTEMUTIL_XML_Node_getFirstChild(node);

    switch (action->action_type)
    {
        /* CM actions */
        case HNSM_XML_ActionType_CM_PrepareForConnection:
            status =  HNSM_XmlPrepareForConnectionParseNode(action,child_node);
            break;

        case HNSM_XML_ActionType_CM_ConnectionComplete:
            status = HNSM_XML_UTIL_ConvertString2Int(HNSM_XML_UTIL_GetTextElemValueWithCheck(child_node,HNSM_XML_CM_CONNECTION_ID),
                       &(action->params.cm_comp.ConnectionID));
            break;

        /* AVT actions */
        case HNSM_XML_ActionType_AVT_SetAVTransportURI:
        case HNSM_XML_ActionType_AVT_SetNextAVTransportURI:
            status =  HNSM_XmlSetAVTransportURIParseNode(action,child_node);
            break;

        case HNSM_XML_ActionType_AVT_Play:
            status = HNSM_XmlForAVTPlayParseNode(action,child_node);
            break;

        case HNSM_XML_ActionType_AVT_Pause:
            status = HNSM_XmlForAVTPauseParseNode(action,child_node);
            break;

        case HNSM_XML_ActionType_AVT_GetPlaybackInfo:
            status = HNSM_XmlForAVTGetPlaybackInfoParseNode(action,child_node);
            break;

        case HNSM_XML_ActionType_AVT_SetPosition:
            status = HNSM_XmlForAVTSetPlayPositionParseNode(action,child_node);
            break;

        case HNSM_XML_ActionType_AVT_SetKeepAlive:
            status = HNSM_XmlKeepAliveParseNode(action,child_node);
            break;

        case HNSM_XML_ActionType_AVT_Stop:
            status = HNSM_XML_UTIL_ConvertString2Int(HNSM_XML_UTIL_GetTextElemValueWithCheck(child_node,HNSM_XML_INSTANCE_ID), &(action->InstanceID));
            break;

        case HNSM_XML_ActionType_AVT_StartRB:
            status = HNSM_XML_UTIL_ConvertString2Int(HNSM_XML_UTIL_GetTextElemValueWithCheck(child_node,HNSM_XML_INSTANCE_ID), &(action->InstanceID));
            break;

        case HNSM_XML_ActionType_BMS_GetServiceListUpdate:
            status = HNSM_INT_STATUS_OK;
            HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO," XML Prarsing For HNSM_XML_ActionType_BMS_GetServiceListUpdate successfull"));
            break;

        default:
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Unsupported action->action_type: %s", action->action_type));
            status = HNSM_INT_STATUS_NOT_OK;
            break;
    }

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"return status = 0x%x",  status));
    HNSM_LOG_FN_EXIT();
    return status;
}

static HNSM_INT_STATUS HNSM_XmlPrepareForConnectionParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node)
{

    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    UBYTE* str = NULL;

    HNSM_DECLARE_FUNCTION(("HNSM_XmlPrepareForConnectionParseNode"));
    HNSM_LOG_FN_ENTRY();

    do
    {
        if ( NULL  == (action->params.cm_prepare.remoteProtocolInfo =
                    (UBYTE*)HNSM_XML_UTIL_GetTextElemValueWithCheck(child_node,HNSM_XML_CM_REMOTE_PROTOCOL_INFO)))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"RemoteProtocolInfo is null so exit  "));
            break;
        }

        action->params.cm_prepare.PeerConnectionManager[0] = '\0';

        if ( NULL == (str = (UBYTE *)HNSM_XML_UTIL_GetNextElemTextValueWithCheck(&child_node, (const BYTE *)HNSM_XML_CM_PEER_CONNECTION_MANAGER)))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"Parsing of PeerConnectionManager failed "));
            break;
        }

        /*not sure what to do in case of error in strncat*/
        strncat((char *)action->params.cm_prepare.PeerConnectionManager,(const char *)str,(HNSM_UPNP_DEVICE_UDN_LEN-1U));

        if ( HNSM_INT_STATUS_OK != (status = HNSM_XML_UTIL_ConvertString2Int(\
                                        HNSM_XML_UTIL_GetNextElemTextValueWithCheck(&child_node,HNSM_XML_CM_PEER_CONNECTION_ID),
                                        &(action->params.cm_prepare.PeerConnectionID))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"Parsing of PeerConnectionID failed "));
            break;
        }
        if ( NULL == (action->params.cm_prepare.Direction = (UBYTE*)HNSM_XML_UTIL_GetNextElemTextValueWithCheck(&child_node,
                                                                HNSM_XML_CM_DIRECTION)))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"Parsing of Direction failed "));
            break;
        }
        status = HNSM_INT_STATUS_OK;
        HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO," XML Prarsing   For Connection is succesfull"));
    }while (0);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d",status ));
    HNSM_LOG_FN_EXIT();

    return status ;
}

static HNSM_INT_STATUS HNSM_XmlSetAVTransportURIParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    const DOMString str;

    HNSM_DECLARE_FUNCTION(("HNSM_XmlSetAVTransportURIParseNode"));
    HNSM_LOG_FN_ENTRY();

    do
    {
        if ( HNSM_INT_STATUS_OK != (status = HNSM_XML_UTIL_ConvertString2Int(HNSM_XML_UTIL_GetTextElemValueWithCheck(child_node,
                                    HNSM_XML_INSTANCE_ID),
                                    &(action->InstanceID))))
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR," status %d action->InstanceID: %d", status , action->InstanceID));
            break;
        }

        if  (NULL == (action->params.avt_url.URI = (BYTE*)HNSM_XML_UTIL_GetNextElemTextValueWithCheck(&child_node,
                                                    (const BYTE *) ((action->action_type == HNSM_XML_ActionType_AVT_SetAVTransportURI))?
                                                    HNSM_XML_AVT_CURRENT_URI : HNSM_XML_AVT_NEXT_URI)))
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR," fetching the URL got failed action->action_type   %d ", action->action_type ));
            break;
        }

        str = HNSM_XML_UTIL_GetNextElemTextValueWithCheck(&child_node,
                                (const BYTE *)((action->action_type == HNSM_XML_ActionType_AVT_SetAVTransportURI))?
        HNSM_XML_AVT_CURRENT_URI_METADATA : HNSM_XML_AVT_NEXT_URI_METADATA);

        if (str != NULL)
        {
            status = HNSM_XML_ConvertStrToMetaURI(str,&(action->params.avt_url.URIMetaData));
        }
    }while (0);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status ;
}



static HNSM_INT_STATUS HNSM_XmlForAVTPauseParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    BYTE* str = NULL;

    HNSM_DECLARE_FUNCTION(("HNSM_XmlForAVTPauseParseNode"));
    HNSM_LOG_FN_ENTRY();

    do
        {
         if ( HNSM_INT_STATUS_OK !=  HNSM_XML_UTIL_ConvertString2Int(\
                                                HNSM_XML_UTIL_GetTextElemValueWithCheck(child_node,
                                                (const BYTE *)HNSM_XML_INSTANCE_ID), &(action->InstanceID)))
            {
                HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR," status %d action->InstanceID: %d", status , action->InstanceID));
                break;
            }
            status = HNSM_INT_STATUS_OK;

        }while(0);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();

    return status;
}

static HNSM_INT_STATUS HNSM_XmlForAVTGetPlaybackInfoParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSM_XmlForAVTGetPlaybackInfoParseNode"));
    HNSM_LOG_FN_ENTRY();

    do
    {
        if ( HNSM_INT_STATUS_OK !=  HNSM_XML_UTIL_ConvertString2Int(\
                                            HNSM_XML_UTIL_GetTextElemValueWithCheck(child_node,
                                            (const BYTE *)HNSM_XML_INSTANCE_ID), &(action->InstanceID)))
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR," status %d action->InstanceID: %d", status , action->InstanceID));
            break;
        }
        status = HNSM_INT_STATUS_OK;

    }while(0);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();

    return status;

}


static HNSM_INT_STATUS HNSM_XmlForAVTSetPlayPositionParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    BYTE* str = NULL;

    HNSM_DECLARE_FUNCTION(("HNSM_XmlForAVTSetPlayPositionParseNode"));
    HNSM_LOG_FN_ENTRY();

    do
    {
        if ( HNSM_INT_STATUS_OK !=  HNSM_XML_UTIL_ConvertString2Int(\
                                            HNSM_XML_UTIL_GetTextElemValueWithCheck(child_node,
                                            HNSM_XML_INSTANCE_ID), &(action->InstanceID)))
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR," status %d action->InstanceID: %d", status , action->InstanceID));
            break;
        }

        if (NULL == (str = (BYTE *)HNSM_XML_UTIL_GetNextElemTextValueWithCheck(&child_node,(const BYTE *)HNSM_XML_AVT_POSITION)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR," parshing of position is failed  "));
            break;
        }

        HNSM_XML_PositionStringToOffsetAndPosition(str, &action->params.play.Origin , &action->params.play.Position);

        HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"HNSM_XML_ActionType_AVT_SetPosition, offset :%d position: %ld",action->params.play.Origin, action->params.play.Position ));

        status = HNSM_INT_STATUS_OK;

    }while(0);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();

    return status;
}

static HNSM_INT_STATUS HNSM_XmlForAVTPlayParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    BYTE* str = NULL;
    BYTE* position_str = NULL;

    HNSM_DECLARE_FUNCTION(("HNSM_XmlForAVTPlayParseNode"));
    HNSM_LOG_FN_ENTRY();

    do
    {
        if ( HNSM_INT_STATUS_OK !=  HNSM_XML_UTIL_ConvertString2Int(\
                                            HNSM_XML_UTIL_GetTextElemValueWithCheck(child_node,
                                            HNSM_XML_INSTANCE_ID), &(action->InstanceID)))
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR," status %d action->InstanceID: %d", status , action->InstanceID));
            break;
        }

        if (NULL == (str = (BYTE *)HNSM_XML_UTIL_GetNextElemTextValueWithCheck(&child_node,(const BYTE *)HNSM_XML_AVT_SPEED)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR," parshing of speed  is failed  "));
        }

        HNSM_XML_ConvertFractionToSpeed(str,&action->params.play.Speed);

        HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"HNSM_XML_ActionType_AVT_Play, speed: %d",action->params.play.Speed ));

        if (NULL == (position_str = (BYTE *)HNSM_XML_UTIL_GetNextElemTextValueWithCheck(&child_node,(const BYTE *)HNSM_XML_AVT_POSITION)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR," parshing of position  is failed  "));
        }
        else
        {
            action->params.play.Position = strtol((const char*)position_str,NULL,10);
            HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"HNSM_XML_ActionType_AVT_Play, position: %d",action->params.play.Position));
        }
        status = HNSM_INT_STATUS_OK;

    }while(0);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();

    return status;
}

static HNSM_INT_STATUS HNSM_XmlKeepAliveParseNode(HNSM_XML_Action* action,SYSTEMUTIL_XML_Node_t child_node)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    BYTE* str = NULL;

    HNSM_DECLARE_FUNCTION(("HNSM_XmlSetKeepAliveParseNode"));
    HNSM_LOG_FN_ENTRY();

    do
    {
        if ( HNSM_INT_STATUS_OK !=  HNSM_XML_UTIL_ConvertString2Int(\
                                            HNSM_XML_UTIL_GetTextElemValueWithCheck(child_node,
                                            HNSM_XML_INSTANCE_ID), &(action->InstanceID)))
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR," status %d action->InstanceID: %d", status , action->InstanceID));
            break;
        }

        if (NULL == (str = (BYTE *)HNSM_XML_UTIL_GetNextElemTextValueWithCheck(&child_node,(const BYTE *)HNSM_XML_AVT_KEEP_ALIVE)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR," parshing of keep alive failed  "));
        }

        HNSM_XML_UTIL_ConvertString2Int((DOMString)str,(LONG *)&action->params.keep_alive.keep_alive_type);

        HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"HNSM_XmlSetKeepAliveParseNode, keep_alive_type: %d",action->params.keep_alive.keep_alive_type));

        status = HNSM_INT_STATUS_OK;

    }while(0);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();

    return status;
}

HNSM_INT_STATUS HNSM_XML_ActionRes_GenerateNode(SYSTEMUTIL_XML_Node_t node,const HNSM_XML_Results* results)
{
    /* function return status */
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element/*,child_elem*/;
    DOMString result_str = NULL;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_ActionRes_GenerateNode"));
    HNSM_LOG_FN_ENTRY();

    if ((results!=NULL) && ((results->action_type > HNSM_XML_ActionTypeUndef)
        && (results->action_type < HNSM_XML_ActionTypeLast)))

    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Start.Generate results %s for action %s \n",HNSM_XML_ActionResponseNames[results->action_type],
            HNSM_XML_ActionNames[results->action_type]));

        switch(results->action_type)
        {
            case HNSM_XML_ActionType_CM_PrepareForConnection:
            {
                     status = HNSM_XmlPrepareForConnectionActionResGenerateNode(node, results);
                    break;
            }
            case HNSM_XML_ActionType_AVT_GetPlaybackInfo:
            {
                status = HNSM_XmlGetPlaybackInfoActionResGenerateNode(node, results);
                break;
            }
            case HNSM_XML_ActionType_CM_ConnectionComplete:
            {
                status = HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) node,
                    (const DOMString)HNSM_XML_ActionResponseNames[results->action_type] ,
                    (const DOMString)HNSM_XML_ATTR_NS_NAME_STR,
                    (const DOMString)HNSM_XML_CM_SERVICE_TEMPLATE,
                    &root_element);

                break;
            }
            case HNSM_XML_ActionType_AVT_SetAVTransportURI:
            case HNSM_XML_ActionType_AVT_SetNextAVTransportURI:
            case HNSM_XML_ActionType_AVT_Play:
            case HNSM_XML_ActionType_AVT_Stop:
            case HNSM_XML_ActionType_AVT_SetKeepAlive:
            case HNSM_XML_ActionType_AVT_Pause:
            case HNSM_XML_ActionType_AVT_StartRB:
            case HNSM_XML_ActionType_AVT_SetPosition:
                        status = HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) node,
                    (const DOMString) HNSM_XML_ActionResponseNames[results->action_type],
                    (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                    (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                    &root_element);

                break;
            case HNSM_XML_ActionType_BMS_GetServiceListUpdate:
                status = HNSM_XML_BMSServiceListUpdateGenerateNode(node, results);
                break;
            default:
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"no such result type"));
                break;
        }
    }

    /* free temp doc string */
    if (result_str != NULL)
    {
        SYSTEMUTIL_XML_FreeDOMString(result_str, HNSM_Mem_GetContextHandle());
    }

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"return status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;

}

static HNSM_INT_STATUS HNSM_XmlPrepareForConnectionActionResGenerateNode(SYSTEMUTIL_XML_Node_t node,
    const HNSM_XML_Results* results)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element/*,child_elem*/;

    HNSM_DECLARE_FUNCTION(("HNSM_XmlPrepareForConnectionActionResGenerateNode"));
    HNSM_LOG_FN_ENTRY();

    status = HNSM_XML_UTIL_AppendNewChildElementNS(node,
        (const DOMString)HNSM_XML_ActionResponseNames[results->action_type] ,
        (const DOMString)HNSM_XML_ATTR_NS_NAME_STR,
        (const DOMString)HNSM_XML_CM_SERVICE_TEMPLATE,
        &root_element);


    status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt((SYSTEMUTIL_XML_Node_t)root_element,
        (const DOMString)HNSM_XML_CM_CONNECTION_ID,
        results->params.cm_prepare_res.ConnectionID,
        NULL);


    status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt((SYSTEMUTIL_XML_Node_t)root_element,
        (const DOMString)HNSM_XML_AV_TRANSPORT_ID,
        results->params.cm_prepare_res.AVTransportID,
        NULL);



    status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt((SYSTEMUTIL_XML_Node_t)root_element,
        (const DOMString) HNSM_XML_RCS_ID,
        results->params.cm_prepare_res.RcsID,
        NULL);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}

static HNSM_INT_STATUS HNSM_XmlGetPlaybackInfoActionResGenerateNode(SYSTEMUTIL_XML_Node_t node,
    const HNSM_XML_Results* results)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element;

    HNSM_DECLARE_FUNCTION(("HNSM_XmlGetPlaybackInfoActionResGenerateNode"));
    HNSM_LOG_FN_ENTRY();

    status = HNSM_XML_UTIL_AppendNewChildElementNS(node,
        (const DOMString)HNSM_XML_ActionResponseNames[results->action_type] ,
        (const DOMString)HNSM_XML_ATTR_NS_NAME_STR,
        (const DOMString)HNSM_XML_AVT_SERVICE_TEMPLATE,
        &root_element);

    status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt((SYSTEMUTIL_XML_Node_t)root_element,
        (const DOMString)HNSM_XML_AVT_POSITION,
        results->params.avt_play_res.position,
        NULL);
    status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt((SYSTEMUTIL_XML_Node_t)root_element,
    (const DOMString)HNSM_XML_AVT_DURATION,
    results->params.avt_play_res.duration,
        NULL);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}

const char* HNSM_XML_ActionType2Str(HNSM_XML_ActionType action_type)
{
    if (IS_XML_ACTIONTYPE_VALID(action_type))
    {

        /* we want to return the action name and not the u: prefix */
        return ((HNSM_XML_ActionNames[action_type]) + 2u);
    }
    else
    {
        return "UNDEF";
    }
}

static HNSM_XML_ActionType HNSM_XML_ActionStr2ActionType(const UBYTE* action_name)
{
    HNSM_XML_ActionType type = HNSM_XML_ActionTypeUndef;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_ActionStr2ActionType"));
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"action_name : %s", action_name));

    if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_CM_PrepareForConnection],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_CM_PrepareForConnection]) + 1U))
    {
        type=  HNSM_XML_ActionType_CM_PrepareForConnection;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_CM_ConnectionComplete],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_CM_ConnectionComplete]) + 1U))
    {
        type = HNSM_XML_ActionType_CM_ConnectionComplete;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_SetNextAVTransportURI],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_SetNextAVTransportURI]) + 1U))
    {
        return HNSM_XML_ActionType_AVT_SetNextAVTransportURI;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_SetAVTransportURI],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_SetAVTransportURI]) + 1U))
    {
        type = HNSM_XML_ActionType_AVT_SetAVTransportURI;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_Play],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_Play]) + 1U))
    {
        type = HNSM_XML_ActionType_AVT_Play;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_Stop],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_Stop]) + 1U))
    {
        type = HNSM_XML_ActionType_AVT_Stop;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_SetKeepAlive],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_SetKeepAlive]) + 1U))
    {
        type = HNSM_XML_ActionType_AVT_SetKeepAlive;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_StartRB],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_StartRB]) + 1U))
    {
        type = HNSM_XML_ActionType_AVT_StartRB;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_BMS_GetServiceListUpdate],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_BMS_GetServiceListUpdate]) + 1U))
    {
        type = HNSM_XML_ActionType_BMS_GetServiceListUpdate;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_Pause],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_Pause]) + 1U))
    {
        type = HNSM_XML_ActionType_AVT_Pause;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_GetPlaybackInfo],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_GetPlaybackInfo]) + 1U))
    {
        type = HNSM_XML_ActionType_AVT_GetPlaybackInfo;
    }
    else if (!strncmp((const char *)action_name, HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_SetPosition],
        strlen(HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_SetPosition]) + 1U))
    {
        type = HNSM_XML_ActionType_AVT_SetPosition;
    }

    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, " HNSM_XML_ActionStr2ActionType   invalid input !!!!!!!!!!! "));
    }

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"HNSM_XML_ActionType, %d", type));
    return type;
}

/*----------------------------------------------------------------------------*/
/* BMS state variable functions */
/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_BMSServiceListUpdateGenerateDoc(
                                                        HNSM_SERVICE_LIST_UPDATE_INFO serviceListUpdate,
                                                        SYSTEMUTIL_XML_Element_t instance_elem)
    {
        HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
        SYSTEMUTIL_XML_Document_t sl_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
        DOMString sl_str = NULL;
        SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
        SYSTEM_STATUS system_status = SYSTEMSTRING_STATUS_FAILED;

        HNSM_DECLARE_FUNCTION(("HNSM_XML_BMSServiceListUpdateGenerateDoc"));
        HNSM_LOG_FN_ENTRY();

        /*For PCLint; system_status not accessed*/
        system_status = system_status;

        /* create a document for the eit value */
        if(SYSTEMUTIL_STATUS_OK != (system_status = SYSTEMUTIL_XML_Document_createDocument(&sl_doc,
            HNSM_Mem_GetContextHandle())))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Document_createDocument failure for service list update system_status %d",
                system_status));
        }
        else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) ((void *) sl_doc),
                                        (const DOMString) "NewServiceListUpdateStatus" ,
                                        (const DOMString) "xmlns:u",
                                        (const DOMString) HNSM_XML_BMS_SERVICE_TEMPLATE,
                                        &root_element)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS failure for service list update status %d", hnsm_status));
        }
        else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t) root_element,
                                (const DOMString) "Source",
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (LONG)serviceListUpdate.source,
                                NULL)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttrInt failure for service list update Source status %d", hnsm_status));
        }
        else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t) root_element,
                                (const DOMString) "Status",
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (LONG)serviceListUpdate.status,
                                NULL)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttrInt failure for service list update Status status %d", hnsm_status));
        }
        else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t) root_element,
                                (const DOMString) "Table_mask",
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (LONG)serviceListUpdate.table_mask,
                                NULL)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttrInt failure for service list update Table_mask status %d", hnsm_status));
        }
        else
        {
            sl_str = SYSTEMUTIL_XML_DocumenttoString(sl_doc, HNSM_Mem_GetContextHandle());

            hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) instance_elem,
                                                (const DOMString) HNSM_XML_STATE_VARIABLE_GET_SERVICE_LIST_UPDATE,
                                                (const DOMString) "val",
                                                (const DOMString) sl_str,
                                                NULL);

            if( NULL != sl_str)
            {
                SYSTEMUTIL_XML_FreeDOMString(sl_str,HNSM_Mem_GetContextHandle());
            }
        }

        if( NULL != sl_doc)
        {
            SYSTEMUTIL_XML_Document_free(sl_doc);
        }
        HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO," return status : %d", hnsm_status ));
        HNSM_LOG_FN_EXIT();
        return hnsm_status;
    }

/*----------------------------------------------------------------------------*/
/* BMS Response functions */
/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_BMSServiceListUpdateGenerateNode(SYSTEMUTIL_XML_Node_t node,
    const HNSM_XML_Results* results)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    SYSTEMUTIL_XML_Element_t root_element;
    HNSM_DECLARE_FUNCTION(("HNSM_XML_BMSServiceListUpdateGenerateNode"));
    HNSM_LOG_FN_ENTRY();

    status = HNSM_XML_UTIL_AppendNewChildElementNS(node,
        (const DOMString)HNSM_XML_ActionResponseNames[results->action_type] ,
        (const DOMString)HNSM_XML_ATTR_NS_NAME_STR,
        (const DOMString)HNSM_XML_BMS_SERVICE_TEMPLATE,
        &root_element);

    status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt((SYSTEMUTIL_XML_Node_t)root_element,
            (const DOMString)HNSM_XML_BMS_SERVICE_LIST_UPDATE,
            results->params.serviceListUpdate.source,
            NULL);

    status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt((SYSTEMUTIL_XML_Node_t)root_element,
            (const DOMString)HNSM_XML_BMS_SERVICE_LIST_UPDATE,
            results->params.serviceListUpdate.status,
            NULL);

    status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt((SYSTEMUTIL_XML_Node_t)root_element,
            (const DOMString) HNSM_XML_BMS_SERVICE_LIST_UPDATE,
            results->params.serviceListUpdate.table_mask,
            NULL);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}

/*----------------------------------------------------------------------------*/
/* state variable functions */
/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_TransportStateGenerateDoc(E_HNSM_XML_TRANSPORT_STATE transport_state,
                                                     SYSTEMUTIL_XML_Element_t instance_elem) {
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_TransportStateGenerateDoc"));
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_XML(
                  (HNSM_TRACE_INFO_INFO,"Generating doc for state variable transport state %s",
                   ConvertTransportStateEnumIntoStr(transport_state)));

    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) instance_elem,
                                (const DOMString) HNSM_XML_STATE_VARIABLE_TRANSPORT_STATE,
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (const DOMString) ConvertTransportStateEnumIntoStr(transport_state),
                                NULL);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}
/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_RBStatusGenerateDoc(E_HNSM_XML_RB_STATUS rb_status,
                                                     SYSTEMUTIL_XML_Element_t instance_elem) {
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_RBStatusGenerateDoc"));
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_XML(
                  (HNSM_TRACE_INFO_INFO,"Generating doc for state variable rb_status %s",
                   ConvertRBStatusEnumIntoStr(rb_status)));

    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) instance_elem,
                                (const DOMString) HNSM_XML_STATE_VARIABLE_RB_STATUS,
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (const DOMString) ConvertRBStatusEnumIntoStr(rb_status),
                                NULL);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}

/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_TransportStatusGenerateDoc(HNSM_INT_STATUS transport_status,
                                                      SYSTEMUTIL_XML_Element_t instance_elem)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_TransportStatusGenerateDoc"));
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Generating doc for state variable transport status %s",
                   ConvertStatusIntoStr(transport_status)));

    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) instance_elem,
                                (const DOMString) HNSM_XML_STATE_VARIABLE_TRANSPORT_STATUS,
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (const DOMString) ConvertStatusIntoStr(transport_status),
                                NULL);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}
/*----------------------------------------------------------------------------*/
/* state variable functions */
/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_NewSignalStatusUpdateGenerateDoc(
                                                        HNSM_MGW_STATUS signal_status,
                                                        SYSTEMUTIL_XML_Element_t instance_elem)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_NewSignalStatusUpdateGenerateDoc"));
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Generating doc for state variable transport status %s",
                   ConvertSignalStatusEnumIntoStr(signal_status)));

    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) instance_elem,
                                (const DOMString) HNSM_XML_STATE_VARIABLE_SIGNAL_STATUS,
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (const DOMString) ConvertSignalStatusEnumIntoStr(signal_status),
                                NULL);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}

/*-----------------------------------------------------------------------------------------*/
/* state variable functions - Create a XML doc and Send finger print to Vertical devices   */
/*-----------------------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_CADRMFingerPrintGenerateDoc(
                                                        HNSM_XML_VariableState_CADRM_FingerPrint caDrmFingerPrint,
                                                        SYSTEMUTIL_XML_Element_t instance_elem)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Document_t cadrm_finger_print_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    DOMString cadrm_finger_print_str = NULL;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEM_STATUS system_status = SYSTEMSTRING_STATUS_FAILED;
    ULONG fpregiondata_part1 = 0;
    ULONG fpregiondata_part2 = 0;
    ULONG fpregiondata_part3 = 0;
    UBYTE loop = 0;
    UBYTE * ptr_src = 0;
    UBYTE * ptr_dest = 0;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_CADRMFingerPrintGenerateDoc"));
    HNSM_LOG_FN_ENTRY();


    /*Copy Region data from UBYTE to ULONG variables for sending to UPNP XML*/
    ptr_src = (UBYTE*)&caDrmFingerPrint.region_data;
    ptr_dest = (UBYTE*)&fpregiondata_part1;

    for(loop=0; loop<sizeof(uint32_t); loop++)
    {
       *(ptr_dest+loop) = *ptr_src++;
    }

    ptr_dest = (UBYTE*)&fpregiondata_part2;
    for(loop=0; loop<sizeof(uint32_t); loop++)
    {
       *(ptr_dest+loop) = *ptr_src++;
    }

    ptr_dest = (UBYTE*)&fpregiondata_part3;
    for(loop=0; loop<3; loop++)
    {
       *(ptr_dest+loop) = *ptr_src++;
    }

    ptr_src = (UBYTE*)&caDrmFingerPrint.region_data;


    /* create a document for the eit value */
    if(SYSTEMUTIL_STATUS_OK != (system_status = SYSTEMUTIL_XML_Document_createDocument(&cadrm_finger_print_doc,
        HNSM_Mem_GetContextHandle())))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Document_createDocument failure for CADRM system_status %d",
            system_status));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) ((void *) cadrm_finger_print_doc),
                                    (const DOMString) "FingerPrint" ,
                                    (const DOMString) "xmlns:u",
                                    (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                    &root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS failure for CARDRM status %d", hnsm_status));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t) root_element,
                            (const DOMString) "FPsource",
                            (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                            (UBYTE )caDrmFingerPrint.ofp_source,
                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttrInt failure for ofp_source status %d", hnsm_status));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t) root_element,
                            (const DOMString) "Fpactive",
                            (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                            (UBYTE )caDrmFingerPrint.ofp_active,
                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttrInt failure for ofp_active status %d", hnsm_status));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t) root_element,
                            (const DOMString) "fptxtlength",
                            (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                            (UBYTE )caDrmFingerPrint.text_length,
                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttrInt failure for text_length status %d", hnsm_status));
    }
   else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrUInt((SYSTEMUTIL_XML_Node_t) root_element,
                            (const DOMString) "fpregiondata1",
                            (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                            (ULONG) fpregiondata_part1,
                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttr failure for fpregiondata status %d", hnsm_status));
    }
   else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrUInt((SYSTEMUTIL_XML_Node_t) root_element,
                            (const DOMString) "fpregiondata2",
                            (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                            (ULONG) fpregiondata_part2,
                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttr failure for fpregiondata status %d", hnsm_status));
    }
   else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrUInt((SYSTEMUTIL_XML_Node_t) root_element,
                            (const DOMString) "fpregiondata3",
                            (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                            (ULONG) fpregiondata_part3,
                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttr failure for fpregiondata status %d", hnsm_status));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) root_element,
                            (const DOMString) "fptext",
                            (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                            (const BYTE *) caDrmFingerPrint.text,
                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttr failure for text status %d", hnsm_status));
    }
    else
    {
        cadrm_finger_print_str = SYSTEMUTIL_XML_DocumenttoString(cadrm_finger_print_doc, HNSM_Mem_GetContextHandle());

        hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) instance_elem,
                                            (const DOMString) HNSM_XML_STATE_VARIABLE_CADRM_FINGER_PRINT,
                                            (const DOMString) "val",
                                            (const DOMString) cadrm_finger_print_str,
                                            NULL);

        if( NULL != cadrm_finger_print_str)
        {
            SYSTEMUTIL_XML_FreeDOMString(cadrm_finger_print_str,HNSM_Mem_GetContextHandle());
        }
    }

    if( NULL != cadrm_finger_print_doc)
    {
        SYSTEMUTIL_XML_Document_free(cadrm_finger_print_doc);
    }
    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO," return status : %d", hnsm_status ));
    HNSM_LOG_FN_EXIT();

    return hnsm_status;
}

/*----------------------------------------------------------------------------*/
/* state variable functions */
/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_CADRMStatusGenerateDoc(
                                                        HNSM_XML_VariableState_CADRMStatus caDRMStatus,
                                                        SYSTEMUTIL_XML_Element_t instance_elem)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Document_t cadrm_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    DOMString cadrm_str = NULL;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEM_STATUS system_status = SYSTEMSTRING_STATUS_FAILED;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_CADRMStatusGenerateDoc"));
    HNSM_LOG_FN_ENTRY();

    /*For PCLint; system_status not accessed*/
    system_status = system_status;

    /* create a document for the eit value */
    if(SYSTEMUTIL_STATUS_OK != (system_status = SYSTEMUTIL_XML_Document_createDocument(&cadrm_doc,
        HNSM_Mem_GetContextHandle())))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Document_createDocument failure for CADRM system_status %d",
            system_status));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) ((void *) cadrm_doc),
                                    (const DOMString) "NewCADRMStatus" ,
                                    (const DOMString) "xmlns:u",
                                    (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                    &root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS failure for CARDRM status %d", hnsm_status));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t) root_element,
                            (const DOMString) "CaVeiwngProblem",
                            (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                            (LONG)caDRMStatus.ca_viewing_problem,
                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttrInt failure for viewing problem status %d", hnsm_status));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t) root_element,
                            (const DOMString) "DrmVeiwngProbelm",
                            (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                            (LONG)caDRMStatus.drm_viewing_problem,
                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttrInt failure for drm viewing prb status %d", hnsm_status));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t) root_element,
                            (const DOMString) "CaCardError",
                            (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                            (LONG)caDRMStatus.ca_card_error,
                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttrInt failure for ca error status %d", hnsm_status));
    }
    else
    {
        cadrm_str = SYSTEMUTIL_XML_DocumenttoString(cadrm_doc, HNSM_Mem_GetContextHandle());

        hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) instance_elem,
                                            (const DOMString) HNSM_XML_STATE_VARIABLE_CADRM_STATUS,
                                            (const DOMString) "val",
                                            (const DOMString) cadrm_str,
                                            NULL);

        if( NULL != cadrm_str)
        {
            SYSTEMUTIL_XML_FreeDOMString(cadrm_str,HNSM_Mem_GetContextHandle());
        }
    }

    if( NULL != cadrm_doc)
    {
        SYSTEMUTIL_XML_Document_free(cadrm_doc);
    }
    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO," return status : %d", hnsm_status ));
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}
/*----------------------------------------------------------------------------*/
/* state variable functions */
/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_NewLicenseDataUpdateGenerateDoc(HNSM_XML_VariableState_LicenseData license_data,
                                                  SYSTEMUTIL_XML_Element_t instance_elem)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    SYSTEMUTIL_XML_Document_t license_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    DOMString license_str = NULL;
    SYSTEMSTRING_Handle lb_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle license_id_handle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t *base64_buffer = NULL;
    uint32_t length = 0U;
    uint32_t actualLength = 0U;
    SYSTEM_STATUS system_status = SYSTEMSTRING_STATUS_FAILED;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_NewLicenseDataUpdateGenerateDoc"));
    HNSM_LOG_FN_ENTRY();

    /*For PCLint; system_status not accessed*/
    system_status = system_status;

    /* create a document for the eit value */
    system_status = SYSTEMUTIL_XML_Document_createDocument(&license_doc, HNSM_Mem_GetContextHandle());


    status = HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) ((void *) license_doc),
                                    (const DOMString) "LicenseData" ,
                                    (const DOMString) "xmlns:u",
                                    (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                    &root_element);

    /*convert the PMT into base64 encoding*/
    system_status =  SYSTEMSTRING_CreateLong((uint8_t *) license_data.license_blob,
                                      (uint16_t) license_data.license_blob_size,
                                      SYSTEMSTRING_ENCODING_ASCII, SYSTEMLANG_ANY,
                                      true, &lb_handle);

    system_status = SYSTEMSTRING_GetByteLength(lb_handle, SYSTEMSTRING_ENCODING_BASE64, &length);

    base64_buffer = (uint8_t *) HNSM_Mem_Alloc(sizeof(uint8_t) * (length + 1U));

    system_status = SYSTEMSTRING_GetBytes(lb_handle, SYSTEMSTRING_ENCODING_BASE64,
                                          length, &actualLength, base64_buffer);


    /* We do not need the handle any more */
    SYSTEMSTRING_Destroy(lb_handle);
    lb_handle = SYSTEMSTRING_NULL_HANDLE;

    base64_buffer[actualLength] = (uint8_t) '\0';


    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) root_element,
                                (const DOMString) "LicenseBlob" ,
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (const DOMString) base64_buffer,
                                NULL);

    HNSM_Mem_Free(base64_buffer);



    /*convert the PMT into base64 encoding*/
    system_status =  SYSTEMSTRING_CreateLong((uint8_t *) license_data.license_id,
                                      (uint16_t) license_data.license_id_size,
                                      SYSTEMSTRING_ENCODING_ASCII, SYSTEMLANG_ANY,
                                      true, &license_id_handle);

    system_status = SYSTEMSTRING_GetByteLength(license_id_handle, SYSTEMSTRING_ENCODING_BASE64, &length);

    base64_buffer = (uint8_t *) HNSM_Mem_Alloc(sizeof(uint8_t) * (length + 1U));

    system_status = SYSTEMSTRING_GetBytes(license_id_handle, SYSTEMSTRING_ENCODING_BASE64,
                                          length, &actualLength, base64_buffer);


    /* We do not need the handle any more */
    SYSTEMSTRING_Destroy(license_id_handle);
    license_id_handle = SYSTEMSTRING_NULL_HANDLE;

    base64_buffer[actualLength] = (uint8_t) '\0';

    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) root_element,
                                (const DOMString) "LicenseId" ,
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (const DOMString) base64_buffer,
                                NULL);


    license_str = SYSTEMUTIL_XML_DocumenttoString(license_doc, HNSM_Mem_GetContextHandle());

    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) instance_elem,
                                        (const DOMString) HNSM_XML_STATE_VARIABLE_LICENSE_DATA_UPDATE,
                                        (const DOMString) "val",
                                        (const DOMString) license_str,
                                        NULL);


    /* need to free memory here*/
    HNSM_Mem_Free(base64_buffer);
    /* HNSM Memleak analysis -DONE */
    if( NULL != license_str)
    {
        SYSTEMUTIL_XML_FreeDOMString(license_str,HNSM_Mem_GetContextHandle());
    }
    if( NULL != license_doc)
    {
        SYSTEMUTIL_XML_Document_free(license_doc);
    }

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"system status : %d", system_status ));
    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}

/*----------------------------------------------------------------------------*/
/* state variable functions */
/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_NewPMTGenerateDoc(HNSM_XML_VariableState_PMTData pmtData,
                                                     SYSTEMUTIL_XML_Element_t instance_elem)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    SYSTEMUTIL_XML_Document_t psi_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t psi_root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    DOMString psi_str = NULL;
    SYSTEMSTRING_Handle pmt_handle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t *base64_buffer = NULL;
    uint32_t length = 0U;
    uint32_t actualLength = 0U;
    SYSTEM_STATUS system_status = SYSTEMSTRING_STATUS_FAILED;

    /*For PCLint; system_status not accessed*/
    system_status = system_status;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_NewPMTGenerateDoc"));
    HNSM_LOG_FN_ENTRY();

    /* create a document for the eit value */
    system_status = SYSTEMUTIL_XML_Document_createDocument(&psi_doc, HNSM_Mem_GetContextHandle());

    status = HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) ((void *) psi_doc),
                                                    (const DOMString) "NewPSI" ,
                                                    (const DOMString) "xmlns:u",
                                                    (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                                    &psi_root_element);


    /*convert the PMT into base64 encoding*/
    system_status =  SYSTEMSTRING_CreateLong((uint8_t *) pmtData.pmt_data,
                                      (uint16_t) pmtData.pmt_data_size,
                                      SYSTEMSTRING_ENCODING_ASCII, SYSTEMLANG_ANY,
                                      true, &pmt_handle);

    system_status = SYSTEMSTRING_GetByteLength(pmt_handle, SYSTEMSTRING_ENCODING_BASE64, &length);

    base64_buffer = (uint8_t *) HNSM_Mem_Alloc(sizeof(uint8_t) * (length + 1U));

    system_status = SYSTEMSTRING_GetBytes(pmt_handle, SYSTEMSTRING_ENCODING_BASE64,
                                length, &actualLength, base64_buffer);


    /* We do not need the handle any more */
    SYSTEMSTRING_Destroy(pmt_handle);
    pmt_handle = SYSTEMSTRING_NULL_HANDLE;

    base64_buffer[actualLength] = (uint8_t) '\0';


    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) psi_root_element,
                                (const DOMString) "BA_PMT" ,
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (const DOMString) base64_buffer,
                                NULL);



    psi_str = SYSTEMUTIL_XML_DocumenttoString(psi_doc, HNSM_Mem_GetContextHandle());

    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) instance_elem,
                                        (const DOMString) HNSM_XML_STATE_VARIABLE_NDS_NEW_PSI,
                                        (const DOMString) "val",
                                        (const DOMString) psi_str,
                                        NULL);




    /* need to free memory here*/
    HNSM_Mem_Free(base64_buffer);

    /* HNSM Memleak analysis -DONE */
    if( NULL != psi_str)
    {
        SYSTEMUTIL_XML_FreeDOMString(psi_str,HNSM_Mem_GetContextHandle());
    }
    if( NULL != psi_doc)
    {
        SYSTEMUTIL_XML_Document_free(psi_doc);
    }

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"system status : %d", system_status ));
    HNSM_LOG_FN_EXIT();

    return status;
}

/*----------------------------------------------------------------------------*/
/* state variable functions */
/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_NewEitPfUpdateGenerateDoc(HNSM_XML_VariableState_EitPfData eit_pf_data,
                                                  SYSTEMUTIL_XML_Element_t instance_elem)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    SYSTEMUTIL_XML_Document_t eit_pf_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    DOMString eit_pf_str = NULL;
    SYSTEMSTRING_Handle eit_pf_section_zero_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle eit_pf_section_one_handle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t *base64_buffer = NULL;
    uint32_t length = 0U;
    uint32_t actualLength = 0U;
    SYSTEM_STATUS system_status = SYSTEMSTRING_STATUS_FAILED;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_NewEitPfUpdateGenerateDoc"));
    HNSM_LOG_FN_ENTRY();

    /*For PCLint; system_status not accessed*/
    system_status = system_status;

    /* create a document for the eit value */
    system_status = SYSTEMUTIL_XML_Document_createDocument(&eit_pf_doc, HNSM_Mem_GetContextHandle());


    status = HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) ((void *) eit_pf_doc),
                                    (const DOMString) "EitPfData" ,
                                    (const DOMString) "xmlns:u",
                                    (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                    &root_element);

    /*convert the PMT into base64 encoding*/
    system_status =  SYSTEMSTRING_CreateLong((uint8_t *) eit_pf_data.eit_pf_section_zero,
                                      (uint16_t) eit_pf_data.eit_pf_section_zero_size,
                                      SYSTEMSTRING_ENCODING_ASCII, SYSTEMLANG_ANY,
                                      true, &eit_pf_section_zero_handle);

    system_status = SYSTEMSTRING_GetByteLength(eit_pf_section_zero_handle, SYSTEMSTRING_ENCODING_BASE64, &length);

    base64_buffer = (uint8_t *) HNSM_Mem_Alloc(sizeof(uint8_t) * (length + 1U));

    system_status = SYSTEMSTRING_GetBytes(eit_pf_section_zero_handle, SYSTEMSTRING_ENCODING_BASE64,
                                          length, &actualLength, base64_buffer);


    /* We do not need the handle any more */
    SYSTEMSTRING_Destroy(eit_pf_section_zero_handle);
    eit_pf_section_zero_handle = SYSTEMSTRING_NULL_HANDLE;

    base64_buffer[actualLength] = (uint8_t) '\0';


    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) root_element,
                                (const DOMString) "EitPfSectionZero" ,
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (const DOMString) base64_buffer,
                                NULL);

    HNSM_Mem_Free(base64_buffer);



    /*convert the PMT into base64 encoding*/
    system_status =  SYSTEMSTRING_CreateLong((uint8_t *) eit_pf_data.eit_pf_section_one,
                                      (uint16_t) eit_pf_data.eit_pf_section_one_size,
                                      SYSTEMSTRING_ENCODING_ASCII, SYSTEMLANG_ANY,
                                      true, &eit_pf_section_one_handle);

    system_status = SYSTEMSTRING_GetByteLength(eit_pf_section_one_handle, SYSTEMSTRING_ENCODING_BASE64, &length);

    base64_buffer = (uint8_t *) HNSM_Mem_Alloc(sizeof(uint8_t) * (length + 1U));

    system_status = SYSTEMSTRING_GetBytes(eit_pf_section_one_handle, SYSTEMSTRING_ENCODING_BASE64,
                                          length, &actualLength, base64_buffer);


    /* We do not need the handle any more */
    SYSTEMSTRING_Destroy(eit_pf_section_one_handle);
    eit_pf_section_one_handle = SYSTEMSTRING_NULL_HANDLE;

    base64_buffer[actualLength] = (uint8_t) '\0';

    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) root_element,
                                (const DOMString) "EitPfSectionOne" ,
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (const DOMString) base64_buffer,
                                NULL);


    eit_pf_str = SYSTEMUTIL_XML_DocumenttoString(eit_pf_doc, HNSM_Mem_GetContextHandle());

    status = HNSM_XML_UTIL_AppendChildElementWithAttr((SYSTEMUTIL_XML_Node_t) instance_elem,
                                        (const DOMString) HNSM_XML_STATE_VARIABLE_EIT_PF_DATA_UPDATE,
                                        (const DOMString) "val",
                                        (const DOMString) eit_pf_str,
                                        NULL);


    /* need to free memory here*/
    HNSM_Mem_Free(base64_buffer);
    /* HNSM Memleak analysis -DONE */
    if( NULL != eit_pf_str)
    {
        SYSTEMUTIL_XML_FreeDOMString(eit_pf_str,HNSM_Mem_GetContextHandle());
    }
    if( NULL != eit_pf_doc)
    {
        SYSTEMUTIL_XML_Document_free(eit_pf_doc);
    }

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"system status : %d", system_status ));
    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}

/*----------------------------------------------------------------------------*/
static HNSM_INT_STATUS HNSM_XML_PRGenerateDoc(HNSM_XML_VariableState_PRData pr_da,
                                                     SYSTEMUTIL_XML_Element_t instance_elem) {
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_PRGenerateDoc"));
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Generating doc for state variable pr_data %d",
                   pr_da.pr_data));

    status = HNSM_XML_UTIL_AppendChildElementWithAttrInt((SYSTEMUTIL_XML_Node_t) instance_elem,
                                (const DOMString) HNSM_XML_STATE_VARIABLE_PR_RATING,
                                (const DOMString) HNSM_XML_INSTANCE_ID_VAL,
                                (LONG) pr_da.pr_data,
                                NULL);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}

/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
/* Conversion functions */
/*----------------------------------------------------------------------------*/
/* This function converts a VRM status to its xml representation. */
static char *ConvertStatusIntoStr(HNSM_INT_STATUS status)
{
    char *stat_str = NULL;

    switch (status)
    {
        case HNSM_INT_STATUS_OK:
            stat_str = HNSM_XML_STATUS_STR_OK;
        break;

        case HNSM_INT_STATUS_COMMUNICATION_ERROR:
            stat_str = HNSM_XML_STATUS_STR_COMMUNICATION_ERROR;
        break;

        case HNSM_INT_STATUS_WRITE_DELAY_ERROR:
            stat_str = HNSM_XML_STATUS_STR_WRITE_DELAY_ERROR;
        break;

        default:
            stat_str = HNSM_XML_STATUS_STR_ERROR_OCCURED;
        break;
    }
    return stat_str;
}

static const char* ConvertRBStatusEnumIntoStr(E_HNSM_XML_RB_STATUS rbStatus)
{
    char* ts_str = NULL;

    HNSM_DECLARE_FUNCTION(("ConvertRBStatusEnumIntoStr"));
    HNSM_LOG_FN_ENTRY();

    switch (rbStatus)
    {
        case E_HNSM_XML_RB_STATUS_UNDEF:
            ts_str = "UNDEF";
            break;

        case E_HNSM_XML_RB_STATUS_STARTED:
            ts_str = HNSM_XML_RB_STATUS_STARTED;
            break;

        case E_HNSM_XML_RB_STATUS_STOPPED:
            ts_str = HNSM_XML_RB_STATUS_STOPPED;
            break;

        case E_HNSM_XML_RB_STATUS_LAST:
            ts_str = "LAST";
            break;
    }

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"ts_str : %s", ts_str ));
    return ts_str;
}

static const char* ConvertTransportStateEnumIntoStr(E_HNSM_XML_TRANSPORT_STATE transportState)
{
    char* ts_str = NULL;

    HNSM_DECLARE_FUNCTION(("ConvertTransportStateEnumIntoStr"));
    HNSM_LOG_FN_ENTRY();

    switch (transportState)
    {
        case E_HNSM_XML_TRANSPORT_STATE_UNDEF:
            ts_str = "UNDEF";
            break;

        case E_HNSM_XML_TRANSPORT_STATE_STOPPED:
            ts_str = HNSM_XML_TRANSPORT_STATE_STOPPED;
            break;

        case E_HNSM_XML_TRANSPORT_STATE_PLAYING:
            ts_str = HNSM_XML_TRANSPORT_STATE_PLAYING;
            break;

        case E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING:
            ts_str = HNSM_XML_TRANSPORT_STATE_TRANSITIONING;
            break;

        case E_HNSM_XML_TRANSPORT_STATE_PAUSED_PLAYBACK:
            ts_str = HNSM_XML_TRANSPORT_STATE_PAUSED_PLAYBACK;
            break;

        case E_HNSM_XML_TRANSPORT_STATE_PAUSED_RECORDING:
            ts_str = HNSM_XML_TRANSPORT_STATE_PAUSED_RECORDING;
            break;

        case E_HNSM_XML_TRANSPORT_STATE_RECORDING:
            ts_str = HNSM_XML_TRANSPORT_STATE_RECORDING;
            break;

        case E_HNSM_XML_TRANSPORT_STATE_NO_MEDIA_PRESENT:
            ts_str = HNSM_XML_TRANSPORT_STATE_NO_MEDIA_PRESENT;
            break;

        case E_HNSM_XML_TRANSPORT_STATE_LAST:
            ts_str = "LAST";
            break;
    }

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"ts_str : %s", ts_str ));
    return ts_str;
}

static const char* ConvertSignalStatusEnumIntoStr(HNSM_MGW_STATUS signalStatus)
{
    char* ts_str = NULL;

    HNSM_DECLARE_FUNCTION(("ConvertSignalStatusEnumIntoStr"));
    HNSM_LOG_FN_ENTRY();

    switch (signalStatus)
    {
        case HNSM_MGW_STATUS_UNDEF:
            ts_str = "UNDEF";
            break;

        case HNSM_MGW_STATUS_SIGNAL_LOCKED:
            ts_str = HNSM_XML_SIGNAL_STATE_LOCKED;
            break;

        case HNSM_MGW_STATUS_SIGNAL_NOT_LOCKED:
            ts_str = HNSM_XML_SIGNAL_STATE_UNLOCKED;
            break;
      }

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"ts_str : %s", ts_str ));
    return ts_str;
}

HNSM_INT_STATUS HNSM_XML_HandleHNSMMetaInfo(SYSTEMUTIL_XML_Element_t metaURI_root, HNSM_XML_AVT_URIMetaData* pMetaURI)
{
    bool isURItag_Found = false;
    bool isJobType_Found = false;
    const DOMString element_name = NULL;
    BYTE *job_type_str = NULL;
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_HandleHNSMMetaInfo"));
    HNSM_LOG_FN_ENTRY();

    if (metaURI_root != NULL)
    {
        metaURI_root = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)metaURI_root);

        while (metaURI_root != NULL)
        {
            element_name = SYSTEMUTIL_XML_Node_getNodeName((SYSTEMUTIL_XML_Node_t)metaURI_root);

            if (!strcmp((const char *)element_name, HNSM_XML_URI_TAG))
            {
                pMetaURI->URI_tag = (ULONG)strtol((BYTE *)SYSTEMUTIL_XML_Element_getAttribute(metaURI_root,(const DOMString)HNSM_XML_INSTANCE_ID_VAL),NULL,10);
                HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Found URI tag vcal[%x]",pMetaURI->URI_tag));
                isURItag_Found = true;
            }
            else if (!strcmp((const char *)element_name, HNSM_XML_REMOTE_JOB_TYPE))
            {
                job_type_str = (BYTE *)SYSTEMUTIL_XML_Element_getAttribute(metaURI_root,(const DOMString)HNSM_XML_INSTANCE_ID_VAL);

                if (strcmp(job_type_str,"SYSTEMJOB_TYPE_LIVE_TO_HTTP") == 0)
                {
                    pMetaURI->job_params.job_type = SYSTEMJOB_TYPE_LIVE_TO_HTTP;

                    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Found JOBTYPEl[%x]",pMetaURI->job_params.job_type));
                    /*TO do job type specic parshing */
                    isJobType_Found = true;
                }
                else
                {
                    /* unsupported job */
                    status = HNSM_INT_STATUS_NOT_OK;
                    break;
                }
            }
            else if (!strcmp((const char *)element_name, HNSM_XML_VGDRM_TAG))
            {
                pMetaURI->vgdrm_tag = (ULONG)strtol((const char *)SYSTEMUTIL_XML_Element_getAttribute(metaURI_root, (const DOMString)HNSM_XML_INSTANCE_ID_VAL), NULL, 10);
                HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"VGDRM value retrieved:[%x]",pMetaURI->vgdrm_tag));
                status = HNSM_INT_STATUS_OK;
            }

            metaURI_root = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)metaURI_root);
        }
    }

    if (!isURItag_Found)
    {
        status = HNSM_INT_STATUS_NOT_OK;
    }
    else if (!isJobType_Found)
    {
        status = HNSM_INT_STATUS_NOT_OK;
    }

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status %d",status));

    HNSM_LOG_FN_EXIT();

    return status;
}


/* convert the string back to meta URI information. */
static HNSM_INT_STATUS HNSM_XML_ConvertStrToMetaURI(const DOMString metaURI_str,HNSM_XML_AVT_URIMetaData* pMetaURI)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    /*SYSTEM_STATUS free_stat = NSM_XML_STATUS_OK;*/
    SYSTEMUTIL_XML_Document_t metaURI_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t metaURI_root = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    const DOMString element_name = NULL;
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_ConvertStrToMetaURI");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"metaURI_str: [%s]", metaURI_str));

    system_status = SYSTEMUTIL_XML_ParseBuffer(metaURI_str, &metaURI_doc, HNSM_Mem_GetContextHandle());

    HNSM_XmlUtilPrintDoc(metaURI_doc, HNSM_Mem_GetContextHandle());

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_ConvertStrToMetaURI :  pas=rsing bufferstatus: = [%x]", status));

    if ( SYSTEM_STATUS_IS_OK(system_status))
    {

        /*Now that we have recreated the document, the first child is "HNSM_metaURI" in it */
        metaURI_root = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)metaURI_doc);

        while (metaURI_root != NULL)
        {
            element_name = SYSTEMUTIL_XML_Node_getNodeName((SYSTEMUTIL_XML_Node_t)metaURI_root);

            if (!strcmp((const char *)element_name, HNSM_XML_AVT_HNSM_META))
            {
                status = HNSM_XML_HandleHNSMMetaInfo(metaURI_root, pMetaURI);
            }

            metaURI_root = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)metaURI_root);
        }

    }

    SYSTEMUTIL_XML_Document_free(metaURI_doc);

    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}

/*This function converts a speed string in the xml format to its decimal value,whether it's a fraction or not , negative or positive value*/
static void HNSM_XML_ConvertFractionToSpeed(BYTE* speed_str,LONG* speed_val)
{

    LONG numerator = 0;
    LONG denominator = 1;
    BYTE* str;

    str = HNSM_XML_Strtok(speed_str,"/");
    numerator = strtol(str,NULL,10); /*use strtod here as it can be negative*/
    str= HNSM_XML_Strtok(NULL,"/");
    if(str!=NULL){
        denominator = strtol(str,NULL,10);
    }

    *speed_val = (numerator*1000)/denominator;
}

/*This function converts a postion string in the xml with below format to  separate values as startoffset and playposition from start offset */
/* position format : Offset/Position
*/
static void HNSM_XML_PositionStringToOffsetAndPosition(BYTE* position_str, UBYTE* offset, LONG * position)
{
    BYTE* str;

    str = HNSM_XML_Strtok(position_str,(BYTE *)"/");
    /* converting string str to decimal offset */
    *offset = strtol((const char*)str,NULL,10);
    str= HNSM_XML_Strtok(NULL,(BYTE*)"/");

    if(str!=NULL){
        /* converting string str to decimal position */
        *position = strtol((const char*)str,NULL,10);
    }
}

/**
* Get next token from string s (0 on 2nd, 3rd, etc. calls),
* where tokens are nonempty strings separated by runs of
* BYTEs from delim.  Writes NULs into s to end tokens.  delim need not
* remain constant from call to call.
*/
BYTE * HNSM_XML_Strtok(BYTE *str, register const BYTE *delim)
{
    register BYTE *scan;
    BYTE *tok;
    register const BYTE *dscan;

    if ((str == (BYTE*)0) && (f_scan_point == (BYTE*)0))
     {
        return((BYTE*)0);
    }
    if (str != (BYTE*)0)
    {
        scan = str;
    }
    else
    {
        scan = f_scan_point;
    }


    /*
    * Scan leading delimiters.
    */
    for (; *scan != '\0'; scan++)
    {
        for (dscan = delim; *dscan != '\0'; dscan++)
        {
            if (*scan == *dscan)
             {
                break;
            }
        }/*end of for */
        if (*dscan == '\0')
        {
            break;
        }
    }
    if (*scan == '\0')
    {
        f_scan_point = (BYTE*)0;
        return((BYTE*)0);
    }

    tok = scan;

    /*
    * Scan token.
    */
    for (; *scan != '\0'; scan++)
     {
        for (dscan = delim; *dscan != '\0';)
        {   /* ++ moved down. */
            if (*scan == *dscan++)
            {
                f_scan_point = scan+1;
                *scan = '\0';
                return(tok);
            }
        }
    }

    /*
    * Reached end of string.
    */
    f_scan_point = (BYTE*)0;
    return(tok);
}
#endif



#ifdef ENABLE_MEDIA_GATEWAY_CLIENT

static const char* HNSM_XmlJobType2Str(
                                    _HNSM_IN_ SYSTEMJOB_Type job_type)
{
    switch(job_type)
    {
        case SYSTEMJOB_TYPE_LIVE_TO_HTTP:
            return "SYSTEMJOB_TYPE_LIVE_TO_HTTP";

        default:
            return "SYSTEMJOB_Type_INVALID";
    }
}


SYSTEMJOB_Type HNSM_JobType2SystemJob(HNSMC_JOB_TYPE hnsm_job_type)
{
    switch(hnsm_job_type)
    {
        case HNSMC_JOB_STREAM_FROM_HTTP:
            return SYSTEMJOB_TYPE_LIVE_TO_HTTP;
        default:
            return SYSTEMJOB_TYPE_UNDEF;
    }
}

HNSM_INT_STATUS HNSM_XML_FillActionParams(
                                         _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                         _HNSM_IN_ const HNSM_XML_Action* action,
                                         _HNSM_IN_ const BYTE** action_name,
                                         _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_FillActionParams");
    HNSM_LOG_FN_ENTRY();

    switch (action->action_type)
    {
        case HNSM_XML_ActionType_CM_PrepareForConnection:
            status = HNSM_XmlPrepareForConnectionGenerateDoc(doc, action, action_name, caller_ctx);
            break;

        case HNSM_XML_ActionType_CM_ConnectionComplete:
            status = HNSM_XmlConnectionCompleteGenerateDoc(doc, action, action_name);
            break;

        case HNSM_XML_ActionType_AVT_SetNextAVTransportURI:
        case HNSM_XML_ActionType_AVT_SetAVTransportURI:
            status = HNSM_XmlAvTransportUriGenerateDoc(doc, action, action_name, caller_ctx);
            break;

        case HNSM_XML_ActionType_AVT_Play:
            /* play and set speed are very similar, but not identical */
            status = HNSM_XmlPlayGenerateDoc(doc, action, action_name);
            break;

        case HNSM_XML_ActionType_AVT_StartRB:
        case HNSM_XML_ActionType_AVT_Stop:
            status = HNSM_XmlGeneralGenerateDoc(doc, action, action_name);
            break;

        case HNSM_XML_ActionType_AVT_SetKeepAlive:
            status = HNSM_XmlKeepAliveGenerateDoc(doc, action, action_name);
            break;

        case HNSM_XML_ActionType_BMS_GetServiceListUpdate:
            status = HNSM_XmlServiceListUpdateGenerateDoc(doc, action, action_name);
            break;

        case HNSM_XML_ActionType_AVT_Pause:
            status = HNSM_XmlAVTPauseGenerateDoc(doc, action, action_name);
            break;

        case HNSM_XML_ActionType_AVT_GetPlaybackInfo:
            status = HNSM_XmlAVTGetPlaybackInfoGenerateDoc(doc, action, action_name);
            break;

        case HNSM_XML_ActionType_AVT_SetPosition:
            status = HNSM_XmlAVTSetPositionGenerateDoc(doc, action, action_name);
            break;


        default:
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Unknown action type: [%x]", action->action_type));
            break;
    }
    return status;
}

HNSM_INT_STATUS HNSM_XML_ActionGenerateDoc(
                                         _HNSM_OUT_  SYSTEMUTIL_XML_Document_t* doc_param,
                                         _HNSM_IN_   const HNSM_XML_Action* action,
                                         _HNSM_IN_   const BYTE** action_name,
                                         _HNSM_IN_   SYSTEMUTIL_CTX_Context caller_ctx)
{
    /* function return status */
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Document_t doc;

    HNSM_DECLARE_FUNCTION("HNSM_XML_ActionGenerateDoc");
    HNSM_LOG_FN_ENTRY();

    if(HNSM_INT_STATUS_OK != (status = MAP_SYSUTIL_STATUS_TO_HNSM_STATUS(
                                                SYSTEMUTIL_XML_Document_createDocument(
                                                                                    &doc,
                                                                                    caller_ctx))))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"SYSTEMUTIL_XML_Document_createDocument  failure"));
    }
    else
    {
        *doc_param = doc;
        status = HNSM_XML_FillActionParams(doc, action, action_name, caller_ctx);
    }

    /*print the document - DEBUG*/
    HNSM_XmlUtilPrintDoc(doc, (const SYSTEMUTIL_CTX_Context)caller_ctx);

    return status;
}


static HNSM_INT_STATUS HNSM_XmlPrepareForConnectionGenerateDoc(
                                                        _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                                        _HNSM_IN_ const HNSM_XML_Action *action,
                                                        _HNSM_IN_ const BYTE **action_name,
                                                        _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    HNSM_DECLARE_FUNCTION("HNSM_XmlPrepareForConnectionGenerateDoc");
    HNSM_LOG_FN_ENTRY();

    *action_name = HNSM_XML_ActionNames[action->action_type];

    if(HNSM_INT_STATUS_OK != (status = HNSM_XML_UTIL_AppendNewChildElementNS(
                                                        (SYSTEMUTIL_XML_Node_t) ((void *) doc),
                                                        (const DOMString) HNSM_XML_ActionNames[action->action_type],
                                                        (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                                                        (const DOMString) HNSM_XML_CM_SERVICE_TEMPLATE,
                                                        &root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Appending action string failed"));
    }
    else if(HNSM_INT_STATUS_OK != (status = HNSM_XML_UTIL_AppendChildElementAndTextNode((
                                                        SYSTEMUTIL_XML_Node_t) root_element,
                                                        (const DOMString) HNSM_XML_CM_REMOTE_PROTOCOL_INFO,
                                                        (const DOMString) action->params.cm_prepare.remoteProtocolInfo,
                                                        NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Appending RemoteProtocolInfo failed"));
    }
    else if(HNSM_INT_STATUS_OK != (status = HNSM_XML_UTIL_AppendChildElementAndTextNode(
                                                                    (SYSTEMUTIL_XML_Node_t) root_element,
                                                                    (const DOMString) HNSM_XML_CM_PEER_CONNECTION_MANAGER,
                                                                    (const DOMString) action->params.cm_prepare.PeerConnectionManager,
                                                                    NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Appending PeerConnectionManager failed"));
    }
    else if(HNSM_INT_STATUS_OK != (status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt(
                                                            (SYSTEMUTIL_XML_Node_t) root_element,
                                                            (const DOMString) HNSM_XML_CM_PEER_CONNECTION_ID,
                                                            action->params.cm_prepare.PeerConnectionID,
                                                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Appending PeerConnectionID failed"));
    }
    else if(HNSM_INT_STATUS_OK != (status = HNSM_XML_UTIL_AppendChildElementAndTextNode(
                                                        (SYSTEMUTIL_XML_Node_t) root_element,
                                                        (const DOMString) HNSM_XML_CM_DIRECTION,
                                                        (const DOMString) action->params.cm_prepare.Direction,
                                                        NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Appending Direction failed"));
    }
    else
    {
        status = HNSM_INT_STATUS_OK;
    }

    return status;
}

static HNSM_INT_STATUS HNSM_XmlConnectionCompleteGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                         const HNSM_XML_Action *action,
                                                         const BYTE **action_name)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    HNSM_DECLARE_FUNCTION("HNSM_XmlConnectionCompleteGenerateDoc");
    HNSM_LOG_FN_ENTRY();


    *action_name = HNSM_XML_ActionNames[action->action_type];

    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS(
                                                    (SYSTEMUTIL_XML_Node_t) doc,
                                                    (const DOMString) HNSM_XML_ActionNames[action->action_type],
                                                    (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                                                    (const DOMString) HNSM_XML_CM_SERVICE_TEMPLATE,
                                                    &root_element)))
    {
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt(
                                                                    (SYSTEMUTIL_XML_Node_t) root_element,
                                                                    (const DOMString) HNSM_XML_CM_CONNECTION_ID,
                                                                    action->params.cm_comp.ConnectionID,
                                                                    NULL)))
    {
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    return hnsm_status;
}


static HNSM_INT_STATUS HNSM_XmlAvTransportUriGenerateDoc(
                                                    _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                                    _HNSM_IN_ const HNSM_XML_Action *action,
                                                    _HNSM_IN_ const BYTE **action_name,
                                                    _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    DOMString CSVstr = NULL;

    HNSM_DECLARE_FUNCTION("HNSM_XmlAvTransportUriGenerateDoc");
    HNSM_LOG_FN_ENTRY();
    *action_name = HNSM_XML_ActionNames[action->action_type];

    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS(
                                                        (SYSTEMUTIL_XML_Node_t) doc,
                                                        (const DOMString) HNSM_XML_ActionNames[action->action_type],
                                                        (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                                                        (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                                        &root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS for action name failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt(
                                                                (SYSTEMUTIL_XML_Node_t) root_element,
                                                                (const DOMString) HNSM_XML_INSTANCE_ID,
                                                                action->InstanceID,
                                                                NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNodeInt for InstanceID failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNode(
                                                    (SYSTEMUTIL_XML_Node_t) root_element,
                                                    (action->action_type == HNSM_XML_ActionType_AVT_SetAVTransportURI) ?
                                                    (const DOMString) HNSM_XML_AVT_CURRENT_URI :
                                                    (const DOMString) HNSM_XML_AVT_NEXT_URI,
                                                    (const DOMString) action->params.avt_url.URI,
                                                    NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNode for CurrentURI/NextURI failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XmlFormMetaDataXML(
                                                        &(action->params.avt_url.URIMetaData),
                                                        &CSVstr,
                                                        caller_ctx)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XmlFormMetaDataXML failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNode(
                                                                (SYSTEMUTIL_XML_Node_t) root_element,
                                                                (action->action_type == HNSM_XML_ActionType_AVT_SetAVTransportURI) ?
                                                                (const DOMString)HNSM_XML_AVT_CURRENT_URI_METADATA :
                                                                (const DOMString)HNSM_XML_AVT_NEXT_URI_METADATA,
                                                                (const DOMString) CSVstr,
                                                                NULL)))    /*send the URIMetaData as a CSV string here*/
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNode for CurrentURIMetaData/NextURIMetaData failure"));
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }
    if(NULL != CSVstr)
    {
        SYSTEMUTIL_XML_FreeDOMString(CSVstr, caller_ctx);
    }

    return hnsm_status;
}


HNSM_INT_STATUS HNSM_XmlAVTPauseGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                   const HNSM_XML_Action *action,
                                                   const BYTE  **action_name)
{

        HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
        SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

        HNSM_DECLARE_FUNCTION("HNSM_XmlSetSpeedGenerateDoc");
        HNSM_LOG_FN_ENTRY();

        *action_name = HNSM_XML_ActionNames[action->action_type];
        if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS(
                                                    (SYSTEMUTIL_XML_Node_t) doc,
                                                    (const DOMString) HNSM_XML_ActionNames[action->action_type],
                                                    (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                                                    (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                                    &root_element)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS for action name failure"));
        }
        else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt(
                                                            (SYSTEMUTIL_XML_Node_t) root_element,
                                                            (const DOMString) HNSM_XML_INSTANCE_ID,
                                                            action->InstanceID,
                                                            NULL)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNodeInt for InstanceID failure"));
        }
        else
        {
            hnsm_status = HNSM_INT_STATUS_OK;
        }

        return hnsm_status;
    }


HNSM_INT_STATUS HNSM_XmlAVTGetPlaybackInfoGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                   const HNSM_XML_Action *action,
                                                   const BYTE  **action_name)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    HNSM_DECLARE_FUNCTION("HNSM_XmlAVTGetPlaybackInfoGenerateDoc");
    HNSM_LOG_FN_ENTRY();

    *action_name = (BYTE*)HNSM_XML_ActionNames[action->action_type];
    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS(
                                                (SYSTEMUTIL_XML_Node_t) doc,
                                                (const DOMString) HNSM_XML_ActionNames[action->action_type],
                                                (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                                                (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                                &root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS for action name failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt(
                                                        (SYSTEMUTIL_XML_Node_t) root_element,
                                                        (const DOMString) HNSM_XML_INSTANCE_ID,
                                                        action->InstanceID,
                                                        NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNodeInt for InstanceID failure"));
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    return hnsm_status;
}


HNSM_INT_STATUS HNSM_XmlAVTSetPositionGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                   const HNSM_XML_Action *action,
                                                   const BYTE  **action_name)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    BYTE position_str[HNSM_XML_POSITION_STR_SIZE];

    HNSM_DECLARE_FUNCTION("HNSM_XmlAVTSetPositionGenerateDoc");
    HNSM_LOG_FN_ENTRY();

    *action_name = (BYTE*)HNSM_XML_ActionNames[action->action_type];
    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS(
                                                (SYSTEMUTIL_XML_Node_t) doc,
                                                (const DOMString) HNSM_XML_ActionNames[action->action_type],
                                                (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                                                (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                                &root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS for action name failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt(
                                                        (SYSTEMUTIL_XML_Node_t) root_element,
                                                        (const DOMString) HNSM_XML_INSTANCE_ID,
                                                        action->InstanceID,
                                                        NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNodeInt for InstanceID failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XmlUtil_GetOffsetAndPositionString(
                                                                    action->params.play.Origin,
                                                                    action->params.play.Position,
                                                                    position_str,
                                                                    HNSM_XML_POSITION_STR_SIZE)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XmlUtil_GetPositionString failed for position string"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNode(
                                                                    (SYSTEMUTIL_XML_Node_t) root_element,
                                                                    (const DOMString) HNSM_XML_AVT_POSITION,
                                                                    (const DOMString) position_str,
                                                                    NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNode for Speed failure"));
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    return hnsm_status;
}

/* position wil be send to MGW in "offset/position" format  */
HNSM_INT_STATUS HNSM_XmlUtil_GetOffsetAndPositionString(
                                            _HNSM_IN_ UBYTE  play_offset,
                                            _HNSM_IN_ LONG   play_position,
                                            _HNSM_IN_ BYTE*  position_str,
                                            _HNSM_IN_ ULONG  buf_len)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XmlUtil_GetOffsetAndPositionString");
    HNSM_LOG_FN_ENTRY();
    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"play_offset = [%d] play_position = [%ld]", play_offset,play_position));

    int str_size = -1;
    if((position_str != NULL) && (buf_len > 0))
    {
        memset(position_str, 0x00, buf_len);

        str_size = snprintf((char *)position_str, buf_len,"%u/%ld",play_offset ,play_position);

        /* check for buffer overflows! */
        if((str_size < 0) || (str_size >= (int) buf_len))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"snprintf returned overflow value %d", str_size));
        }
        else
        {
            hnsm_status = HNSM_INT_STATUS_OK;
        }
    }

    HNSM_LOG_FN_EXIT();

    return hnsm_status;
}


HNSM_INT_STATUS HNSM_XmlUtil_GetPlaySpeedString(
                                            _HNSM_IN_ LONG  speed,
                                            _HNSM_IN_ BYTE* speed_str,
                                            _HNSM_IN_ ULONG buf_len)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XmlUtil_GetPlaySpeedString");
    HNSM_LOG_FN_ENTRY();
    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"speed = [%ld]", speed));

    int str_size = -1,numerator = 1,denominator = 1;
    memset(speed_str, 0x00, buf_len);
    if(speed != 0)
    {       /* fractional speed handling 1/2, 1/10 */
        if((speed > -1000) && (speed < 1000))
        {
            HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"AVT_Play, speed: %d", speed ));
            if(speed < 0)
            {
                numerator = -1;
            }
            denominator = (numerator*1000)/speed;
            str_size = snprintf((char *)speed_str, buf_len,"%d/%u",numerator ,denominator);
        }
        else if((speed >= 1000) || (speed <= -1000))
            {
                str_size = snprintf((char *)speed_str, buf_len,"%ld", (speed / 1000));
            }
    }
    else
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"AVT_Play, speed: %d", speed ));
        str_size = snprintf((char *)speed_str, buf_len, "%ld", speed);
    }

    /* check for buffer overflows! */
    if((str_size < 0) || (str_size >= (int) buf_len))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"snprintf returned overflow value %d", str_size));
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }
    HNSM_LOG_FN_EXIT();

    return hnsm_status;
}


static HNSM_INT_STATUS HNSM_XmlGeneralGenerateDoc(
                                    _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                    _HNSM_IN_ const HNSM_XML_Action *action,
                                    _HNSM_IN_ const BYTE **action_name)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    HNSM_DECLARE_FUNCTION("HNSM_XmlGeneralGenerateDoc");
    HNSM_LOG_FN_ENTRY();
    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"action type  = [%x]", action->action_type));

    *action_name = HNSM_XML_ActionNames[action->action_type];

    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS(
                                                    (SYSTEMUTIL_XML_Node_t) doc,
                                                    (const DOMString) HNSM_XML_ActionNames[action->action_type],
                                                    (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                                                    (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                                    &root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS failure for action type"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt(
                                                                (SYSTEMUTIL_XML_Node_t) root_element,
                                                                (const DOMString) HNSM_XML_INSTANCE_ID,
                                                                action->InstanceID,
                                                                NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNodeInt failure for InstanceID"));
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    return hnsm_status;
}

static HNSM_INT_STATUS HNSM_XmlPlayGenerateDoc(
                                            _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                            _HNSM_IN_ const HNSM_XML_Action *action,
                                            _HNSM_IN_ const BYTE **action_name)
{

    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    BYTE speed_str[HNSM_XML_SPEED_STR_SIZE]; /* Should be enough to represent any 32 bits */
    BYTE position_str[HNSM_XML_SPEED_STR_SIZE]; /* Should be enough to represent any 32 bits */

    HNSM_DECLARE_FUNCTION("HNSM_XmlPlayGenerateDoc");
    HNSM_LOG_FN_ENTRY();

    *action_name = HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_Play];

    memset(position_str, 0x00, HNSM_XML_SPEED_STR_SIZE);

    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS(
                                                (SYSTEMUTIL_XML_Node_t) doc,
                                                (const DOMString) HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_Play],
                                                (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                                                (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                                                &root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS for action name failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt(
                                                        (SYSTEMUTIL_XML_Node_t) root_element,
                                                        (const DOMString) HNSM_XML_INSTANCE_ID,
                                                        action->InstanceID,
                                                        NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNodeInt for InstanceID failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XmlUtil_GetPlaySpeedString(
                                                                    action->params.play.Speed,
                                                                    speed_str,
                                                                    HNSM_XML_SPEED_STR_SIZE)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XmlUtil_GetPlaySpeedString for speed_str failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNode(
                                                                    (SYSTEMUTIL_XML_Node_t) root_element,
                                                                    (const DOMString) HNSM_XML_AVT_SPEED,
                                                                    (const DOMString) speed_str,
                                                                    NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNode for Speed failure"));
    }
    else if(0 == (snprintf((char *)position_str, HNSM_XML_SPEED_STR_SIZE, "%ld", action->params.play.Position)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XmlUtil_GetPlaySpeedString for position_str failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNode(
                                                                    (SYSTEMUTIL_XML_Node_t) root_element,
                                                                    (const DOMString) HNSM_XML_AVT_POSITION,
                                                                    (const DOMString) position_str,
                                                                    NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNode for Position failure"));
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    return hnsm_status;
}


static HNSM_INT_STATUS HNSM_XmlKeepAliveGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                   const HNSM_XML_Action *action,
                                                   const BYTE  **action_name)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    HNSM_DECLARE_FUNCTION("HNSM_XmlKeepAliveGenerateDoc");
    HNSM_LOG_FN_ENTRY();

    *action_name = HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_SetKeepAlive];

    if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) doc,
                (const DOMString) HNSM_XML_ActionNames[HNSM_XML_ActionType_AVT_SetKeepAlive],
                (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                (const DOMString) HNSM_XML_AVT_SERVICE_TEMPLATE,
                &root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS for keep Alive failure"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNodeInt((SYSTEMUTIL_XML_Node_t) root_element,
                (const DOMString) "InstanceID",
                action->InstanceID,
                NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNode for keep Alive failure"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementAndTextNodeUInt((SYSTEMUTIL_XML_Node_t) root_element,
                (const DOMString) HNSM_XML_AVT_KEEP_ALIVE,
                action->params.keep_alive.keep_alive_type,
                NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementAndTextNode for Speed failure"));
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }
    return hnsm_status;
}

static HNSM_INT_STATUS HNSM_XmlServiceListUpdateGenerateDoc(SYSTEMUTIL_XML_Document_t doc,
                                                         const HNSM_XML_Action *action,
                                                         const BYTE **action_name)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    HNSM_DECLARE_FUNCTION("HNSM_XmlServiceListUpdateGenerateDoc");
    HNSM_LOG_FN_ENTRY();

    *action_name = HNSM_XML_ActionNames[action->action_type];

    if(HNSM_INT_STATUS_OK != (status = HNSM_XML_UTIL_AppendNewChildElementNS(
                                                        (SYSTEMUTIL_XML_Node_t) ((void *) doc),
                                                        (const DOMString) HNSM_XML_ActionNames[action->action_type],
                                                        (const DOMString) HNSM_XML_ATTR_NS_NAME_STR,
                                                        (const DOMString) HNSM_XML_BMS_SERVICE_TEMPLATE,
                                                        &root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Appending action string failed"));
    }
    else
    {
        status = HNSM_INT_STATUS_OK;
    }

    return status;
}
/*Activity done as part of ULive02368063 and will be updated with the new US for BMS action request-response*/
HNSM_INT_STATUS HNSM_XML_FillServiceListUpdateStatusResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_FillServiceListUpdateStatusResults");
    HNSM_LOG_FN_ENTRY();

    if(child_elem)
    {

    results->action_type = HNSM_XML_ActionType_BMS_GetServiceListUpdate;

    results->params.serviceListUpdate.source = strtol((BYTE*)HNSM_XmlUtilGetTextElemValue(
                                                                                (SYSTEMUTIL_XML_Node_t)child_elem), NULL, 10);

    results->params.serviceListUpdate.status = strtol((BYTE*)HNSM_XmlUtilGetNextElemTextValue(
                                                                                (SYSTEMUTIL_XML_Node_t*)&child_elem), NULL, 10);

    results->params.serviceListUpdate.table_mask = strtol((BYTE*)HNSM_XmlUtilGetNextElemTextValue(
                                                                                        (SYSTEMUTIL_XML_Node_t*)&child_elem), NULL, 10);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," results->params.serviceListUpdate.source [%d]  results->params.serviceListUpdate.status  [%d] "
                                "results->params.serviceListUpdate.table_mask [%d]",
                                results->params.serviceListUpdate.source,
                                results->params.serviceListUpdate.status,
                                results->params.serviceListUpdate.table_mask));

    hnsm_status = HNSM_INT_STATUS_OK;

    }

    return hnsm_status;
}

HNSM_INT_STATUS HNSM_XML_FillConnectionCompleteResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_FillConnectionCompleteResults");
    HNSM_LOG_FN_ENTRY();

    results->action_type = HNSM_XML_ActionType_CM_ConnectionComplete;

    hnsm_status = HNSM_INT_STATUS_OK;

    return hnsm_status;
}


HNSM_INT_STATUS HNSM_XML_FillSetNextTransportURIResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_FillSetNextTransportURIResults");
    HNSM_LOG_FN_ENTRY();

    results->action_type = HNSM_XML_ActionType_AVT_SetNextAVTransportURI;
    hnsm_status = HNSM_INT_STATUS_OK;

    return hnsm_status;
}

HNSM_INT_STATUS HNSM_XML_FillSetTransportURIResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_FillSetTransportURIResults");
    HNSM_LOG_FN_ENTRY();

    results->action_type = HNSM_XML_ActionType_AVT_SetAVTransportURI;

    hnsm_status = HNSM_INT_STATUS_OK;

    return hnsm_status;
}

HNSM_INT_STATUS HNSM_XML_FillAVTPlayResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_FillAVTPlayResults");
    HNSM_LOG_FN_ENTRY();

    results->action_type = HNSM_XML_ActionType_AVT_Play;
    hnsm_status = HNSM_INT_STATUS_OK;

    return hnsm_status;
}

HNSM_INT_STATUS HNSM_XML_FillAVTStopResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_FillAVTStopResults");
       HNSM_LOG_FN_ENTRY();

    results->action_type = HNSM_XML_ActionType_AVT_Stop;

    hnsm_status = HNSM_INT_STATUS_OK;

    return hnsm_status;
}

HNSM_INT_STATUS HNSM_XML_FillAVTStartRbResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION("HNSM_XML_FillAVTStopResults");
   HNSM_LOG_FN_ENTRY();
    results->action_type = HNSM_XML_ActionType_AVT_StartRB;
    hnsm_status = HNSM_INT_STATUS_OK;
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

HNSM_INT_STATUS HNSM_XML_FillAVTPauseResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION("HNSM_XML_FillAVTPauseResults");
    HNSM_LOG_FN_ENTRY();
    results->action_type = HNSM_XML_ActionType_AVT_Pause;
    hnsm_status = HNSM_INT_STATUS_OK;
    return hnsm_status;
    HNSM_LOG_FN_EXIT();
}

HNSM_INT_STATUS HNSM_XML_FillAVTGetPlaybackInfoResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_FillAVTGetPlaybackInfoResults");
    HNSM_LOG_FN_ENTRY();

    if(child_elem)
    {
        results->action_type = HNSM_XML_ActionType_AVT_GetPlaybackInfo;

        results->params.avt_play_res.position = strtol((char *)HNSM_XmlUtilGetTextElemValue(
                                                                        (SYSTEMUTIL_XML_Node_t)child_elem), NULL, 10);
        results->params.avt_play_res.duration = strtol((char *)HNSM_XmlUtilGetNextElemTextValue(
                                                                        (SYSTEMUTIL_XML_Node_t*)&child_elem), NULL, 10);
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    return hnsm_status;

}


HNSM_INT_STATUS HNSM_XML_FillAVTSetPlayPositionResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION("HNSM_XML_FillAVTSetPlayPositionResults");
    HNSM_LOG_FN_ENTRY();

    results->action_type = HNSM_XML_ActionType_AVT_SetPosition;
    hnsm_status = HNSM_INT_STATUS_OK;

    return hnsm_status;
}

HNSM_INT_STATUS HNSM_XML_FillPrepareForConnectionResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_FillPrepareForConnectionResults");
    HNSM_LOG_FN_ENTRY();
    if(child_elem)
    {
        results->action_type = HNSM_XML_ActionType_CM_PrepareForConnection;

        results->params.cm_prepare_res.ConnectionID = strtol((BYTE*)HNSM_XmlUtilGetTextElemValue(
                                                                        (SYSTEMUTIL_XML_Node_t)child_elem), NULL, 10);

        results->params.cm_prepare_res.AVTransportID = strtol((BYTE*)HNSM_XmlUtilGetNextElemTextValue(
                                                                        (SYSTEMUTIL_XML_Node_t*)&child_elem), NULL, 10);

        results->params.cm_prepare_res.RcsID = strtol((BYTE*)HNSM_XmlUtilGetNextElemTextValue(
                                                                        (SYSTEMUTIL_XML_Node_t*)&child_elem), NULL, 10);
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    return hnsm_status;
}

HNSM_INT_STATUS HNSM_XML_FillResultStructure(
                                        _HNSM_IN_ HNSM_XML_ActionType action_type,
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t root_element,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_XML_FillResultStructure");
    HNSM_LOG_FN_ENTRY();

    switch(action_type)
    {
        case HNSM_XML_ActionType_CM_PrepareForConnection:
            hnsm_status = HNSM_XML_FillPrepareForConnectionResults(root_element, results);
            break;

        case HNSM_XML_ActionType_CM_ConnectionComplete:
            hnsm_status = HNSM_XML_FillConnectionCompleteResults(root_element, results);
            break;

        case HNSM_XML_ActionType_AVT_SetNextAVTransportURI:
            hnsm_status = HNSM_XML_FillSetNextTransportURIResults(root_element, results);
            break;

        case HNSM_XML_ActionType_AVT_SetAVTransportURI:
            hnsm_status = HNSM_XML_FillSetTransportURIResults(root_element, results);
            break;

        case HNSM_XML_ActionType_AVT_Play:
            hnsm_status = HNSM_XML_FillAVTPlayResults(root_element, results);
            break;

        case HNSM_XML_ActionType_AVT_Stop:
            hnsm_status = HNSM_XML_FillAVTStopResults(root_element, results);
            break;

        case HNSM_XML_ActionType_BMS_GetServiceListUpdate:
            hnsm_status = HNSM_XML_FillServiceListUpdateStatusResults(root_element, results);
            break;

        case HNSM_XML_ActionType_AVT_StartRB:
            hnsm_status = HNSM_XML_FillAVTStartRbResults(root_element, results);
            break;

        case HNSM_XML_ActionType_AVT_Pause:
            hnsm_status = HNSM_XML_FillAVTPauseResults(root_element, results);
            break;

        case HNSM_XML_ActionType_AVT_GetPlaybackInfo:
            hnsm_status = HNSM_XML_FillAVTGetPlaybackInfoResults(root_element, results);
            break;

        case HNSM_XML_ActionType_AVT_SetPosition:
            hnsm_status = HNSM_XML_FillAVTSetPlayPositionResults(root_element, results);
            break;

        default:
            break;
    }

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Ended.Results parsed for action %x, status 0x%x.\n",action_type, hnsm_status));

    return hnsm_status;

}

HNSM_INT_STATUS HNSM_XML_ActionRes_ParseDoc(
                                        _HNSM_IN_ HNSM_XML_ActionType action_type,
                                        _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                        _HNSM_OUT_ HNSM_XML_Results* results)
{
    /* function return status */
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t root_element, child_elem;
    const BYTE* action_name;

    HNSM_DECLARE_FUNCTION("HNSM_XML_ActionRes_ParseDoc");
    HNSM_LOG_FN_ENTRY();

    root_element = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)doc);

    child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)root_element);

    action_name = (BYTE *) SYSTEMUTIL_XML_Node_getNodeName((SYSTEMUTIL_XML_Node_t) root_element);

    if((action_name == NULL) || (strcmp((const char *)HNSM_XML_ActionResponseNames[action_type],(const char *)action_name) != 0))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, "NULL aciton name or action name  is not the expected one [%s]",
            action_name));
    }
    else
    {
        hnsm_status = HNSM_XML_FillResultStructure(action_type, child_elem, results);
    }

    return hnsm_status;
}

static HNSM_INT_STATUS HNSM_AddSignalStatusStateVariableToOutputBuffer(
                                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                            _HNSM_OUT_ HNSM_XML_VariableState* output_buf)
{
    HNSM_DECLARE_FUNCTION("HNSM_AddSignalStatusStateVariableToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    output_buf->specific.signalStatus = ConvertSignalStatusStateStrIntoEnum(
                                                (const char *)SYSTEMUTIL_XML_Element_getAttribute(
                                                                                    child_elem,
                                                                                    (const DOMString)HNSM_XML_INSTANCE_ID_VAL));
    output_buf->variable_type = E_HNSM_XML_VariableType_AVT_SSI;

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Signal Status state = [%x]", output_buf->specific.signalStatus));

    return HNSM_INT_STATUS_OK;
}

HNSM_INT_STATUS HNSM_AddTransportStateVariableToOutputBuffer(
                                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                            _HNSM_OUT_ HNSM_XML_VariableState* output_buf)
{
    HNSM_DECLARE_FUNCTION("HNSM_AddTransportStateVariableToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    output_buf->specific.transportState = ConvertTransportStateStrIntoEnum(
                                                (const char *)SYSTEMUTIL_XML_Element_getAttribute(
                                                                                    child_elem,
                                                                                    (const DOMString)HNSM_XML_INSTANCE_ID_VAL));
    output_buf->variable_type = E_HNSM_XML_VariableType_AVT_TransportState;

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Transport state = [%x]", output_buf->specific.transportState));

    return HNSM_INT_STATUS_OK;
}

HNSM_INT_STATUS HNSM_AddReviewBufferStateVariableToOutputBuffer(
                                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                            _HNSM_OUT_ HNSM_XML_VariableState* output_buf)
{
    HNSM_DECLARE_FUNCTION("HNSM_AddReviewBufferStateVariableToOutputBuffer");
    HNSM_LOG_FN_ENTRY();
    output_buf->specific.rbStatus = ConvertRBStatusStateStrIntoEnum(
                                                (const char *)SYSTEMUTIL_XML_Element_getAttribute(
                                                                                    child_elem,
                                                                                    (const DOMString)HNSM_XML_INSTANCE_ID_VAL));
    output_buf->variable_type = E_HNSM_XML_VariableType_AVT_RBStatus;
    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"rb state = [%x]", output_buf->specific.rbStatus));
    return HNSM_INT_STATUS_OK;
}
HNSM_INT_STATUS HNSM_AddTransportStatusVariableToOutputBuffer(
                                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                            _HNSM_OUT_ HNSM_XML_VariableState* output_buf)
{
    HNSM_DECLARE_FUNCTION("HNSM_AddTransportStatusVariableToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    output_buf->specific.transportStatus = ConvertStrToStatus(
                                                (const char *)SYSTEMUTIL_XML_Element_getAttribute(
                                                                                        child_elem,
                                                                                        (const DOMString)HNSM_XML_INSTANCE_ID_VAL));
    output_buf->variable_type = E_HNSM_XML_VariableType_AVT_TransportStatus;

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Transport status = [%x]", output_buf->specific.transportStatus));

    return HNSM_INT_STATUS_OK;
}

HNSM_INT_STATUS HNSM_AddLicenseDataUpdateVariableToOutputBuffer(
                                                _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                                _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                                _HNSM_OUT_  HNSM_XML_VariableState* output_buf)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Document_t license_data_doc = NULL;
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    UBYTE * ascii_buffer = NULL;
    const DOMString attr = NULL;
    ULONG actual_length = 0;

    /*For PCLitn; system status not accessed*/
    system_status = system_status;

    HNSM_DECLARE_FUNCTION("HNSM_AddLicenseDataUpdateVariableToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    output_buf->variable_type = E_HNSM_XML_VariableType_AVT_LicenseDataUpdate;

    if(SYSTEMUTIL_STATUS_OK != (system_status = SYSTEMUTIL_XML_ParseBuffer(
                                        (const uint8_t *)SYSTEMUTIL_XML_Element_getAttribute(
                                                                                child_elem,
                                                                                (const DOMString)HNSM_XML_INSTANCE_ID_VAL ),
                                         &license_data_doc,
                                         caller_ctx)))
    {
        HNSM_LOG_XML((
            HNSM_TRACE_INFO_INFO,
            "Parse buffer failure for PSI variable license data: system status:[%x]",
            system_status));
    }
    else if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild(
                                                                            (SYSTEMUTIL_XML_Node_t)license_data_doc)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                    "SYSTEMUTIL_XML_Node_getFirstChild Failure "));
    }
    else if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild(
                                                                        (SYSTEMUTIL_XML_Node_t)(child_elem))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                    "SYSTEMUTIL_XML_Node_getFirstChild Failure "));
    }
    else if(NULL == (attr = SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                    "SYSTEMUTIL_XML_Element_getAttribute Failure "));
    }
    else if(NULL == (ascii_buffer = HNSM_XML_ConvertBase64toByteArray(attr, strlen((char *)attr), &actual_length)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                    "HNSM_XML_ConvertBase64toByteArray Failure for attr[%s] ", attr));
    }
    else
    {
        ascii_buffer[actual_length] = '\0';

        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"License blob as converted top ASCII:[%s], length[%x]", ascii_buffer, actual_length));

        hnsm_status = HNSM_INT_STATUS_OK;
        output_buf->specific.licenseData.license_blob = ascii_buffer;
        output_buf->specific.licenseData.license_blob_size = actual_length;
    }

    if(hnsm_status == HNSM_INT_STATUS_OK)
    {
        hnsm_status = HNSM_INT_STATUS_NOT_OK;

        if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
        {
            HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                        "SYSTEMUTIL_XML_Node_getNextSibling Failure"));
        }
        else if(NULL == (attr = SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)))
        {
            HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                        "SYSTEMUTIL_XML_Element_getAttribute Failure"));
        }
        else if(NULL == (ascii_buffer = HNSM_XML_ConvertBase64toByteArray(attr, strlen((char *)attr), &actual_length)))
        {
            HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                        "HNSM_XML_ConvertBase64toByteArray Failure for attr[%s]", attr));
        }
        else
        {
            ascii_buffer[actual_length] = '\0';

            HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Licwee ID as converted top ASCII:[%s], length[%x]", ascii_buffer, actual_length));

            hnsm_status = HNSM_INT_STATUS_OK;
            output_buf->specific.licenseData.license_id = ascii_buffer;
            output_buf->specific.licenseData.license_id_size = actual_length;
        }
    }

    if(license_data_doc != NULL)
    {
       SYSTEMUTIL_XML_Document_free(license_data_doc);
    }
   return hnsm_status;
}

static HNSM_INT_STATUS HNSM_AddEitPfDataUpdateVariableToOutputBuffer(
                                                _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                                _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                                _HNSM_OUT_  HNSM_XML_VariableState* output_buf)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Document_t eit_pf_data_doc = NULL;
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    UBYTE * ascii_buffer = NULL;
    const DOMString attr = NULL;
    ULONG actual_length = 0;

    /*For PCLitn; system status not accessed*/
    system_status = system_status;

    HNSM_DECLARE_FUNCTION("HNSM_AddEitPfDataUpdateVariableToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    output_buf->variable_type = E_HNSM_XML_VariableType_AVT_EitPfUpdate;

    if(SYSTEMUTIL_STATUS_OK != (system_status = SYSTEMUTIL_XML_ParseBuffer(
                                        (const uint8_t *)SYSTEMUTIL_XML_Element_getAttribute(
                                                                                child_elem,
                                                                                (const DOMString)HNSM_XML_INSTANCE_ID_VAL ),
                                         &eit_pf_data_doc,
                                         caller_ctx)))
    {
        HNSM_LOG_XML((
            HNSM_TRACE_INFO_INFO,
            "Parse buffer failure for PSI variable eit_pf data: system status:[%x]",
            system_status));
    }
    else if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild(
                                                                            (SYSTEMUTIL_XML_Node_t)eit_pf_data_doc)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                    "SYSTEMUTIL_XML_Node_getFirstChild Failure "));
    }
    else if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild(
                                                                        (SYSTEMUTIL_XML_Node_t)(child_elem))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                    "SYSTEMUTIL_XML_Node_getFirstChild Failure "));
    }
    else if(NULL == (attr = SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                    "SYSTEMUTIL_XML_Element_getAttribute Failure "));
    }
    else if(NULL == (ascii_buffer = HNSM_XML_ConvertBase64toByteArray(attr, strlen((char *)attr), &actual_length)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                    "HNSM_XML_ConvertBase64toByteArray Failure for attr[%s] ", attr));
    }
    else
    {
        ascii_buffer[actual_length] = '\0';

        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"eit_pf_section_zero as converted top ASCII:[%s], length[%x]", ascii_buffer, actual_length));

        hnsm_status = HNSM_INT_STATUS_OK;
        output_buf->specific.eitpfData.eit_pf_section_zero = ascii_buffer;
        output_buf->specific.eitpfData.eit_pf_section_zero_size = actual_length;
    }

    if(hnsm_status == HNSM_INT_STATUS_OK)
    {
        hnsm_status = HNSM_INT_STATUS_NOT_OK;

        if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
        {
            HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                        "SYSTEMUTIL_XML_Node_getNextSibling Failure"));
        }
        else if(NULL == (attr = SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)))
        {
            HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                        "SYSTEMUTIL_XML_Element_getAttribute Failure"));
        }
        else if(NULL == (ascii_buffer = HNSM_XML_ConvertBase64toByteArray(attr, strlen((char *)attr), &actual_length)))
        {
            HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,
                        "HNSM_XML_ConvertBase64toByteArray Failure for attr[%s]", attr));
        }
        else
        {
            ascii_buffer[actual_length] = '\0';

            HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"eit_pf_section_one as converted top ASCII:[%s], length[%x]", ascii_buffer, actual_length));

            hnsm_status = HNSM_INT_STATUS_OK;
            output_buf->specific.eitpfData.eit_pf_section_one = ascii_buffer;
            output_buf->specific.eitpfData.eit_pf_section_one_size = actual_length;
        }
    }

    if(eit_pf_data_doc != NULL)
    {
       SYSTEMUTIL_XML_Document_free(eit_pf_data_doc);
    }
   return hnsm_status;
}



/****************************************************************************
*
*  Function Name :  HNSM_AddNewPSIVariableToOutputBuffer
*  Description      :Handles UPNP State Variable CHange; state variable change XML is notified frokm SSM UPNP
*  Parameters     :  payload: UPNP state variable change payload whcih consists of state variable change XML
*  Returns           : None
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_AddNewPSIVariableToOutputBuffer(
                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                            _HNSM_OUT_  HNSM_XML_VariableState* output_buf)
{
    SYSTEMUTIL_XML_Document_t psi_doc;
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    UBYTE* ascii_buffer = NULL;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    const DOMString attr = NULL;
    SYSTEMSTRING_Handle pmt_handle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t length = 0;
    uint32_t actualLength = 0;

    /*For PCLint; system_status not accessed*/
    system_status = system_status;

    HNSM_DECLARE_FUNCTION("HNSM_AddNewPSIVariableToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    output_buf->variable_type = E_HNSM_XML_VariableType_AVT_NewPSI;

    if(SYSTEMUTIL_STATUS_OK != (system_status = SYSTEMUTIL_XML_ParseBuffer(
                                    (const uint8_t *)SYSTEMUTIL_XML_Element_getAttribute(
                                                                                    child_elem,
                                                                                    (const DOMString)HNSM_XML_INSTANCE_ID_VAL),
                                    &psi_doc,
                                    caller_ctx)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Parse buffer failure for PSI variable: system status:[%x]", system_status));
    }
    else if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)psi_doc)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Getting forst child elem of PSUI doc failure:"));
    }
    /*convert the PAT into base64 encoding*/
    else if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)(child_elem))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Getting forst child elem of child elem failure:"));
    }
    else if(NULL == (attr = SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Element_getAttribute failure:"));
    }
    else if(SYSTEMSTRING_STATUS_OK != (system_status = SYSTEMSTRING_CreateLong(
                                                                (const uint8_t*)attr,
                                                                (uint16_t)strlen((const char *)attr),
                                                                SYSTEMSTRING_ENCODING_BASE64,
                                                                SYSTEMLANG_ANY,
                                                                true,
                                                                &pmt_handle)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMSTRING_CreateLong failure:string[%s]status[%x]", attr, system_status));
    }
    else if(SYSTEMSTRING_STATUS_OK !=   (system_status = SYSTEMSTRING_GetByteLength(pmt_handle, SYSTEMSTRING_ENCODING_ASCII, (uint32_t*)&length)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMSTRING_GetByteLength failure:status[%x]", system_status));
    }
    else if(NULL == (ascii_buffer = (UBYTE*)HNSM_Mem_Alloc(sizeof(uint32_t) * length)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Mem allc failure for length[%x]", length));
    }
    else if(SYSTEMSTRING_STATUS_OK != (system_status = SYSTEMSTRING_GetBytes(pmt_handle,
                                                                SYSTEMSTRING_ENCODING_ASCII,
                                                                length,
                                                                &actualLength,
                                                                (uint8_t*)ascii_buffer)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMSTRING_GetBytes failyre status[%x]", system_status));
    }
    else
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"PMT data as converted top ASCII:[%s], length[%x]", ascii_buffer, length));

        output_buf->specific.pmtData.pmt_data = ascii_buffer;
        output_buf->specific.pmtData.pmt_data_size = length;
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    if(pmt_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(pmt_handle);
    }

    if(psi_doc != NULL)
    {
       SYSTEMUTIL_XML_Document_free(psi_doc);
    }

    HNSM_LOG_FN_EXIT();

    return hnsm_status;

}

/****************************************************************************
*
*  Function Name :  HNSM_AddNewServiceListUpdateStatusVariableToOutputBuffer
*  Description      :Handles UPNP State Variable CHange; state variable change XML is notified from SSM UPNP
*  Parameters     :  payload: UPNP state variable change payload whcih consists of state variable change XML
*  Returns           : None
*
*****************************************************************************/
static HNSM_INT_STATUS HNSM_AddNewServiceListUpdateStatusVariableToOutputBuffer(
                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                            _HNSM_OUT_  HNSM_XML_VariableState* output_buf)
{
    SYSTEMUTIL_XML_Document_t psi_doc;
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMSTRING_Handle pmt_handle = SYSTEMSTRING_NULL_HANDLE;

    /*For PCLint; system_status not accessed*/
    system_status = system_status;

    HNSM_DECLARE_FUNCTION("HNSM_AddNewServiceListUpdateStatusVariableToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    output_buf->variable_type = E_HNSM_XML_VariableType_BMS_ServiceListUpdate;

    if(SYSTEMUTIL_STATUS_OK != (system_status = SYSTEMUTIL_XML_ParseBuffer(
                                                                              (const uint8_t *)SYSTEMUTIL_XML_Element_getAttribute(
                                                                                child_elem,
                                                                                (const DOMString)HNSM_XML_INSTANCE_ID_VAL),
                                                                                &psi_doc,
                                                                                caller_ctx)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Parse buffer failure for PSI variable: system status:[%x]", system_status));
    }
    else if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)psi_doc)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Getting forst child elem of PSUI doc failure:"));
    }

    else if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)(child_elem))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Getting forst child elem of child elem failure:"));
    }
    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2Int(\
                                                                        (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                        &(output_buf->specific.serviceListUpdate.source))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure"));
    }
    if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Node_getNextSibling Failure"));
    }
    else if( HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2Int(\
                                                                                    (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                                    &(output_buf->specific.serviceListUpdate.status))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure"));
    }
    if(NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Node_getNextSibling Failure"));
    }
    else if( HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2Int(\
                                                                                    (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                                    &(output_buf->specific.serviceListUpdate.table_mask))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure"));
    }

    if(pmt_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(pmt_handle);
    }

    if(psi_doc != NULL)
    {
        SYSTEMUTIL_XML_Document_free(psi_doc);
    }

    HNSM_LOG_FN_EXIT();

    return hnsm_status;

}

/****************************************************************************
*
*  Function Name :  HNSM_AddCADRMFingerPrintToOutputBuffer
*  Description      : Introduced for IPC, parses the finger print received from gateway.
*                     Handles UPNP State Variable CHange; state variable change XML is notified from SSM UPNP
*  Parameters     :  payload: UPNP state variable change payload whcih consists of state variable change XML
*  Returns           : None
*
*****************************************************************************/
static HNSM_INT_STATUS HNSM_AddCADRMFingerPrintToOutputBuffer(
                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                            _HNSM_OUT_  HNSM_XML_VariableState* output_buf)
{
    SYSTEMUTIL_XML_Document_t cadrm_finperprint_doc;
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    ULONG fpregiondata_part1 = 0;
    ULONG fpregiondata_part2 = 0;
    ULONG fpregiondata_part3 = 0;
    UBYTE loop = 0;
    UBYTE * ptr_dest = 0;
    UBYTE * ptr_src = 0;
    LONG ofp_source = 0;
    LONG ofp_active = 0;
    LONG text_length = 0;

    /*For PCLint; system_status not accessed*/
    system_status = system_status;

    HNSM_DECLARE_FUNCTION("HNSM_AddCADRMFingerPrintToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    output_buf->variable_type = E_HNSM_XML_VariableType_AVT_CADRM_FingerPrint;

    if (SYSTEMUTIL_STATUS_OK != (system_status = SYSTEMUTIL_XML_ParseBuffer(
                                                                          (const uint8_t *)SYSTEMUTIL_XML_Element_getAttribute(
                                                                            child_elem,
                                                                            (const DOMString)HNSM_XML_INSTANCE_ID_VAL),
                                                                            &cadrm_finperprint_doc,
                                                                            caller_ctx)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Parse buffer failure for PSI variable: system status:[%x]", system_status));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)cadrm_finperprint_doc)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Getting first child elem failure:"));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)(child_elem))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Getting first child elem of child failure:"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2Int(\
                                                                    (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                    &(ofp_source))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int for ofp_source "));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Node_getNextSibling Failure"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2Int(\
                                                                                (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                                &(ofp_active))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure for ofp_active"));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Node_getNextSibling Failure"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2Int(\
                                                                                (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                                &(text_length))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure for text_length"));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Node_getNextSibling Failure"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2UInt(\
                                                                                (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                                (ULONG *)&(fpregiondata_part1))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure for fpregiondata_part1"));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Node_getNextSibling Failure"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2UInt(\
                                                                                (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                                (ULONG *)&(fpregiondata_part2))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure for fpregiondata_part2"));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Node_getNextSibling Failure"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2UInt(\
                                                                                (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                                (ULONG *)&(fpregiondata_part3))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure for fpregiondata_part3"));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Node_getNextSibling Failure"));
    }

    output_buf->specific.caDrmFingerPrint.text_length = (UBYTE)text_length;
    output_buf->specific.caDrmFingerPrint.ofp_active = (UBYTE)ofp_active;
    output_buf->specific.caDrmFingerPrint.ofp_source = (UBYTE)ofp_source;


    strncpy_s(output_buf->specific.caDrmFingerPrint.text, MAX_OFP_TEXT_LENGTH,SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL),strlen(SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)));


    ptr_dest = (UBYTE*)&output_buf->specific.caDrmFingerPrint.region_data;

    ptr_src = (UBYTE*)&fpregiondata_part1;


    for(loop=0; loop<sizeof(uint32_t); loop++)
    {
        *ptr_dest++ = *(ptr_src+loop);
    }

    ptr_src = (UBYTE*)&fpregiondata_part2;
    for(loop=0; loop<sizeof(uint32_t); loop++)
    {
        *ptr_dest++ = *(ptr_src+loop);
    }

    ptr_src = (UBYTE*)&fpregiondata_part3;
    for(loop=0; loop<3; loop++)
    {
        *ptr_dest++ = *(ptr_src+loop);
    }

    ptr_dest = (UBYTE*)&output_buf->specific.caDrmFingerPrint.region_data;

    if(cadrm_finperprint_doc != NULL)
    {
        SYSTEMUTIL_XML_Document_free(cadrm_finperprint_doc);
    }

    HNSM_LOG_FN_EXIT();
    return hnsm_status;

}




/****************************************************************************
*
*  Function Name :  HNSM_AddPRDataToOutputBuffer
*  Description      : Introduced for IPC, parses the finger print received from gateway.
*                     Handles UPNP State Variable CHange; state variable change XML is notified from SSM UPNP
*  Parameters     :  payload: UPNP state variable change payload whcih consists of state variable change XML
*  Returns           : None
*
*****************************************************************************/
static HNSM_INT_STATUS HNSM_AddPRDataToOutputBuffer(
                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                            _HNSM_OUT_  HNSM_XML_VariableState* output_buf)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_AddPRDataPrintToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2Int(\
                                (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                (LONG *)&(output_buf->specific.prData.pr_data))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure"));
    }

    output_buf->variable_type = E_HNSM_XML_VariableType_AVT_PRUpdate;


    HNSM_LOG_FN_EXIT();
    return hnsm_status;

}


/****************************************************************************
*
*  Function Name :  HNSM_AddCADRMStatusVariableToOutputBuffer
*  Description      :Handles UPNP State Variable CHange; state variable change XML is notified frokm SSM UPNP
*  Parameters     :  payload: UPNP state variable change payload whcih consists of state variable change XML
*  Returns           : None
*
*****************************************************************************/
static HNSM_INT_STATUS HNSM_AddCADRMStatusVariableToOutputBuffer(
                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                            _HNSM_OUT_  HNSM_XML_VariableState* output_buf)
{
    SYSTEMUTIL_XML_Document_t cadrm_doc;
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    /*For PCLint; system_status not accessed*/
    system_status = system_status;

    HNSM_DECLARE_FUNCTION("HNSM_AddCADRMStatusVariableToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    output_buf->variable_type = E_HNSM_XML_VariableType_AVT_CADRMStatus;

    if (SYSTEMUTIL_STATUS_OK != (system_status = SYSTEMUTIL_XML_ParseBuffer(
                                                                              (const uint8_t *)SYSTEMUTIL_XML_Element_getAttribute(
                                                                                child_elem,
                                                                                (const DOMString)HNSM_XML_INSTANCE_ID_VAL),
                                                                                &cadrm_doc,
                                                                                caller_ctx)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Parse buffer failure for PSI variable: system status:[%x]", system_status));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)cadrm_doc)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Getting first child elem failure:"));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)(child_elem))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Getting first child elem of child failure:"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2Int(\
                                                                        (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                        (LONG *)&(output_buf->specific.caDrmStatus.ca_viewing_problem))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int for ca veiwng problem "));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Node_getNextSibling Failure"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2Int(\
                                                                                    (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                                    (LONG *)&(output_buf->specific.caDrmStatus.drm_viewing_problem))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure for drm veiwng problem"));
    }
    else if (NULL == (child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)child_elem)))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"SYSTEMUTIL_XML_Node_getNextSibling Failure"));
    }
    else if (HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_ConvertString2Int(\
                                                                                    (SYSTEMUTIL_XML_Element_getAttribute(child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL)),
                                                                                    (LONG *)&(output_buf->specific.caDrmStatus.ca_card_error))))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"HNSM_XML_UTIL_ConvertString2Int Failure for card error"));
    }

    if(cadrm_doc != NULL)
    {
        SYSTEMUTIL_XML_Document_free(cadrm_doc);
    }

    HNSM_LOG_FN_EXIT();
    return hnsm_status;

}

HNSM_INT_STATUS HNSM_AddToOutputBuffer(
                                _HNSM_IN_ BYTE* node_name,
                                _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                _HNSM_IN_ LONG InstanceID,
                                _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                _HNSM_OUT_ HNSM_XML_VariableState* output_buf)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_AddToOutputBuffer");
    HNSM_LOG_FN_ENTRY();

    output_buf->InstanceID = InstanceID;

    if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_TRANSPORT_STATE))
    {
        hnsm_status = HNSM_AddTransportStateVariableToOutputBuffer(child_elem, caller_ctx, output_buf);
    }
    else if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_TRANSPORT_STATUS))
    {
        hnsm_status = HNSM_AddTransportStatusVariableToOutputBuffer(child_elem, caller_ctx, output_buf);
    }
    else if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_NDS_NEW_PSI))
    {
        hnsm_status = HNSM_AddNewPSIVariableToOutputBuffer(child_elem, caller_ctx, output_buf);
    }
    else if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_LICENSE_DATA_UPDATE))
    {
        hnsm_status = HNSM_AddLicenseDataUpdateVariableToOutputBuffer(child_elem, caller_ctx, output_buf);
    }
    else if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_EIT_PF_DATA_UPDATE))
    {
        hnsm_status = HNSM_AddEitPfDataUpdateVariableToOutputBuffer(child_elem, caller_ctx, output_buf);
    }
    else if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_SIGNAL_STATUS))
    {
        hnsm_status = HNSM_AddSignalStatusStateVariableToOutputBuffer(child_elem, caller_ctx, output_buf);
     }
    else if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_GET_SERVICE_LIST_UPDATE))
    {
        hnsm_status = HNSM_AddNewServiceListUpdateStatusVariableToOutputBuffer(child_elem, caller_ctx, output_buf);
    }
    else if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_CADRM_STATUS))
    {
        hnsm_status = HNSM_AddCADRMStatusVariableToOutputBuffer(child_elem, caller_ctx, output_buf);
    }
    else if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_CADRM_FINGER_PRINT))
    {
        hnsm_status = HNSM_AddCADRMFingerPrintToOutputBuffer(child_elem, caller_ctx, output_buf);
    }
    else if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_RB_STATUS))
    {
        hnsm_status = HNSM_AddReviewBufferStateVariableToOutputBuffer(child_elem, caller_ctx, output_buf);
    }
    else if (!strcmp((const char *)node_name, HNSM_XML_STATE_VARIABLE_PR_RATING))
    {
        hnsm_status = HNSM_AddPRDataToOutputBuffer(child_elem, caller_ctx, output_buf);
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"THis node type is not handled: node name[%s]", node_name));
    }

    return hnsm_status;
}

/*TODO: chack parsing of multiple state variables*/
HNSM_INT_STATUS HNSM_XML_ParseStateVariables(
                                                _HNSM_IN_ SYSTEMUTIL_XML_Node_t root_node,
                                                _HNSM_OUT_ HNSM_XML_VariableState variable_state_arr[],
                                                _HNSM_OUT_ ULONG* num_of_state_variables,
                                                _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t main_child_elem;
    BYTE* node_name;
    ULONG num_variables_loc = 0U;
    LONG InstanceID = 0;SYSTEMUTIL_XML_Element_t child_elem;

    HNSM_DECLARE_FUNCTION("HNSM_XML_ParseStateVariables");
    HNSM_LOG_FN_ENTRY();

    if(NULL ==  (main_child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild(root_node)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Node_getFirstChild from root node failure"));
    }
    else
    {
        InstanceID = strtol((BYTE*)SYSTEMUTIL_XML_Element_getAttribute(main_child_elem, (const DOMString)HNSM_XML_INSTANCE_ID_VAL), NULL, 10);
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Instance ID = [%x]", InstanceID));

        /* get the first variable state here*/
        main_child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)main_child_elem);
    }

    while (main_child_elem != NULL)
    {
        node_name = (BYTE*)SYSTEMUTIL_XML_Node_getNodeName((SYSTEMUTIL_XML_Node_t)main_child_elem);

        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Parsing state variable %s",  node_name));

        /*Not enough memory have been allocated*/
        if(*num_of_state_variables ==  num_variables_loc)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Caller has not provided enough memory to parse the state variables; mem provided for [%x]",
                *num_of_state_variables));
        }
        else
        {
            child_elem = main_child_elem;

            hnsm_status = HNSM_AddToOutputBuffer(node_name, child_elem, InstanceID, caller_ctx, &variable_state_arr[num_variables_loc]);

            num_variables_loc++;

            main_child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)main_child_elem);
        }

    }

    *num_of_state_variables = num_variables_loc;

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"number of state variables parsed [%x], ret status [%x]", num_variables_loc, hnsm_status));
    HNSM_LOG_FN_EXIT();

    return hnsm_status;
}


HNSM_INT_STATUS HNSM_XML_StateVariable_ParseDoc(
                                                _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                                _HNSM_IN_ HNSM_XML_VariableState variable_state_arr[],
                                                _HNSM_IN_ ULONG* num_of_state_variables,
                                                _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx)
{
    /* function return status */
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_NodeList_t node_list = NULL;
    SYSTEMUTIL_XML_Node_t root_node;

    HNSM_DECLARE_FUNCTION("HNSM_XML_StateVariable_ParseDoc");
    HNSM_LOG_FN_ENTRY();

    /*print the document - DEBUG*/
    HNSM_XmlUtilPrintDoc(doc, (const SYSTEMUTIL_CTX_Context)caller_ctx);

    if(NULL == (node_list = SYSTEMUTIL_XML_Document_getElementsByTagName(
                                                    doc,
                                                    (const DOMString)HNSM_XML_STATE_VARIABLE_LAST_CHANGE)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Document_getElementsByTagName - last change state variable node list fetching failure"));
    }
    else if(SYSTEMUTIL_XML_NodeList_length(node_list) != 1U)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Node list length not proepr: [%x]", SYSTEMUTIL_XML_NodeList_length(node_list)));
    }
    else if(NULL == (root_node = SYSTEMUTIL_XML_NodeList_item(node_list,0U)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_NodeList_item: fetching root node failure"));
    }
    else
    {
        hnsm_status = HNSM_XML_ParseStateVariables(
                                            root_node,
                                            variable_state_arr,
                                            num_of_state_variables,
                                            caller_ctx);
    }

    if (node_list != NULL) {
        SYSTEMUTIL_XML_NodeList_free(node_list);
    }

    HNSM_LOG_FN_EXIT();
    return hnsm_status;

}

static HNSM_INT_STATUS HNSM_XmlFormMetaDataXML(
                                        _HNSM_IN_ const HNSM_XML_AVT_URIMetaData* pMetaURI,
                                        _HNSM_IN_ DOMString* metaURI_str,
                                        _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Document_t metaURI_doc = NULL;
    SYSTEMUTIL_XML_Element_t metaURI_root_element;

    /*TODO: chck why job_type_element is required*/
    SYSTEMUTIL_XML_Element_t job_type_element;

    HNSM_DECLARE_FUNCTION("HNSM_XmlFormMetaDataXML");
    HNSM_LOG_FN_ENTRY();

    if(HNSM_INT_STATUS_OK != MAP_SYSTEM_STATUS_TO_HNSM_STATUS(
                                    SYSTEMUTIL_XML_Document_createDocument(
                                                                &metaURI_doc, caller_ctx)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Document_createDocument failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendNewChildElementNS(
                                                (SYSTEMUTIL_XML_Node_t) ((void*)metaURI_doc),
                                                (const DOMString)HNSM_XML_AVT_HNSM_META,
                                                (const DOMString)HNSM_XML_ATTR_NS_NAME_STR,
                                                (const DOMString)HNSM_XML_AVT_SERVICE_TEMPLATE,
                                                &metaURI_root_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewChildElementNS  HNSM_meta failure"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrUInt(
                                                        (SYSTEMUTIL_XML_Node_t) ((void*)metaURI_root_element),
                                                        (const DOMString)HNSM_XML_URI_TAG,
                                                        (const DOMString)HNSM_XML_INSTANCE_ID_VAL,
                                                        pMetaURI->URI_tag,
                                                            NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttrUInt URI_tag failure"));
    }
    /*Append job type specific attributes*/
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttr(
                                                (SYSTEMUTIL_XML_Node_t) ((void*)metaURI_root_element),
                                                (const DOMString)HNSM_XML_REMOTE_JOB_TYPE,
                                                (const DOMString)HNSM_XML_INSTANCE_ID_VAL,
                                                (const DOMString)HNSM_XmlJobType2Str(pMetaURI->job_params.job_type),
                                                &job_type_element)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendChildElementWithAttr remote_job_type failure"));
    }
    /*Put Additional metadata for VG DRM session ID */
    /*VGDRM tag is put under HNSM Meta as there can be only 1 root node in XML */
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSM_XML_UTIL_AppendChildElementWithAttrUInt(
                                                        (SYSTEMUTIL_XML_Node_t) ((void*)metaURI_root_element),
                                                        (const DOMString)HNSM_XML_VGDRM_TAG,
                                                        (const DOMString)HNSM_XML_INSTANCE_ID_VAL,
                                                         pMetaURI->vgdrm_tag,
                                                         NULL)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XmlUtilAppendChildElementWithAttrUInt VGDRM_tag failure"));
    }

    /*Allocation for string is done by SYSTEMUTIL_XML_DocumenttoString funciton*/
    *metaURI_str = SYSTEMUTIL_XML_DocumenttoString(metaURI_doc, caller_ctx);

    SYSTEMUTIL_XML_Document_free(metaURI_doc);

    return hnsm_status;
}

static UBYTE* HNSM_XML_ConvertBase64toByteArray(
                                        _HNSM_IN_ const UBYTE* buffer_base64,
                                        _HNSM_IN_ ULONG buffer_length,
                                        _HNSM_OUT_ ULONG* actual_length)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    ULONG length = 0U;
    SYSTEMSTRING_Handle long_str_handle = SYSTEMSTRING_NULL_HANDLE;
    UBYTE * ascii_buffer = NULL;

    /*For PCLint ; sys_status not accessed*/
    sys_status = sys_status;

    HNSM_DECLARE_FUNCTION("HNSM_XML_ConvertBase64toByteArray");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO," buffer_base64=%s buffer_length=%d ",buffer_base64, buffer_length));

    if(SYSTEMSTRING_STATUS_OK != (sys_status =  SYSTEMSTRING_CreateLong(
                                                                (uint8_t*)buffer_base64,
                                                                (uint16_t)strlen((BYTE *)buffer_base64),
                                                                SYSTEMSTRING_ENCODING_BASE64,
                                                                SYSTEMLANG_ANY,
                                                                true,
                                                                &long_str_handle)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_INFO,"SYSTEMSTRING_CreateLong failure with status :[%x]", sys_status));
    }
    else if(SYSTEMSTRING_STATUS_OK != (sys_status = SYSTEMSTRING_GetByteLength(
                                                                    long_str_handle,
                                                                    SYSTEMSTRING_ENCODING_ASCII,
                                                                    (uint32_t *)&length)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_INFO,"SYSTEMSTRING_GetByteLength failure with status :[%x]", sys_status));
    }
    else if(NULL == (ascii_buffer = (UBYTE*)HNSM_Mem_Alloc(sizeof(UBYTE)*length)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc failure for length :[%x]", sizeof(UBYTE)*length));
    }
    else if(SYSTEMSTRING_STATUS_OK != (sys_status = SYSTEMSTRING_GetBytes(
                                                                    long_str_handle,
                                                                    SYSTEMSTRING_ENCODING_ASCII,
                                                                    length,
                                                                    (uint32_t*)actual_length,
                                                                    ascii_buffer)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_INFO,"SYSTEMSTRING_GetByteLength failure with status :[%x]", sys_status));
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;

    }

    if(hnsm_status != HNSM_INT_STATUS_OK)
    {
        if (ascii_buffer != NULL)
        {
            (void)HNSM_Mem_Free(ascii_buffer);
            ascii_buffer = NULL;
        }
    }

    /* We do not need the handle any more */
    if (long_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(long_str_handle);
    }

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Ended with buffer=%s length=%d, internal status[%x]",ascii_buffer,*actual_length, hnsm_status));
    return ascii_buffer;
}

static HNSM_INT_STATUS ConvertStrToStatus(const char *StatusStr)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("ConvertStrToStatus"));
    HNSM_LOG_FN_ENTRY();

    if (StatusStr == NULL) {
        return status;
    }

    if (!strcmp(StatusStr, HNSM_XML_STATUS_STR_OK))
    {
        status = HNSM_INT_STATUS_OK;
    }
    else if (!strcmp(StatusStr, HNSM_XML_STATUS_STR_ERROR_OCCURED))
    {
        status = HNSM_INT_STATUS_NOT_OK;
    }
    else if (!strcmp(StatusStr, HNSM_XML_STATUS_STR_COMMUNICATION_ERROR))
    {
        status = HNSM_INT_STATUS_COMMUNICATION_ERROR;
    }
    else if (!strcmp(StatusStr, HNSM_XML_STATUS_STR_WRITE_DELAY_ERROR))
    {
        status = HNSM_INT_STATUS_WRITE_DELAY_ERROR;
    }
    else
    {
        /* do nothing */
    }
    HNSM_LOG_XML ((HNSM_TRACE_INFO_INFO,"status : %d", status ));
    HNSM_LOG_FN_EXIT();
    return status;
}

static E_HNSM_XML_TRANSPORT_STATE ConvertTransportStateStrIntoEnum(const char *transportState)
{
    E_HNSM_XML_TRANSPORT_STATE ts_enum = E_HNSM_XML_TRANSPORT_STATE_UNDEF;
    HNSM_DECLARE_FUNCTION(("ConvertTransportStateStrIntoEnum"));

    if (transportState == NULL)
    {
        return ts_enum;
    }

    if (!strcmp(transportState, HNSM_XML_TRANSPORT_STATE_STOPPED))
    {
        ts_enum = E_HNSM_XML_TRANSPORT_STATE_STOPPED;
    }
    else if (!strcmp(transportState, HNSM_XML_TRANSPORT_STATE_PLAYING))
    {
        ts_enum = E_HNSM_XML_TRANSPORT_STATE_PLAYING;
    }
    else if (!strcmp(transportState, HNSM_XML_TRANSPORT_STATE_TRANSITIONING))
    {
        ts_enum = E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING;
    }
    else if (!strcmp(transportState, HNSM_XML_TRANSPORT_STATE_PAUSED_PLAYBACK))
    {
        ts_enum = E_HNSM_XML_TRANSPORT_STATE_PAUSED_PLAYBACK;
    }
    else if (!strcmp(transportState, HNSM_XML_TRANSPORT_STATE_PAUSED_RECORDING))
    {
        ts_enum = E_HNSM_XML_TRANSPORT_STATE_PAUSED_RECORDING;
    }
    else if (!strcmp(transportState, HNSM_XML_TRANSPORT_STATE_RECORDING))
    {
        ts_enum = E_HNSM_XML_TRANSPORT_STATE_RECORDING;
    }
    else if (!strcmp(transportState, HNSM_XML_TRANSPORT_STATE_NO_MEDIA_PRESENT))
    {
        ts_enum = E_HNSM_XML_TRANSPORT_STATE_NO_MEDIA_PRESENT;
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"transport state not recognized :[%s]", transportState));
    }
    return ts_enum;
}

static HNSM_MGW_STATUS ConvertSignalStatusStateStrIntoEnum(const char *signalStatus)
{

    HNSM_MGW_STATUS ss_enum = HNSM_MGW_STATUS_UNDEF;
    HNSM_DECLARE_FUNCTION(("ConvertSignalStatusStateStrIntoEnum"));

    if (signalStatus == NULL)
    {
        return ss_enum;
    }

    if (!strcmp(signalStatus, HNSM_XML_SIGNAL_STATE_LOCKED))
    {
        ss_enum = HNSM_MGW_STATUS_SIGNAL_LOCKED;
    }
    else if (!strcmp(signalStatus, HNSM_XML_SIGNAL_STATE_UNLOCKED))
    {
        ss_enum = HNSM_MGW_STATUS_SIGNAL_NOT_LOCKED;
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"signal status state not recognized :[%s]", signalStatus));
    }
    return ss_enum;
}
static HNSM_MGW_STATUS ConvertRBStatusStateStrIntoEnum(const char *RBStatus)
{
    E_HNSM_XML_RB_STATUS rb_enum = E_HNSM_XML_RB_STATUS_UNDEF;
    HNSM_DECLARE_FUNCTION(("ConvertSignalStatusStateStrIntoEnum"));
    if (RBStatus == NULL)
    {
        return rb_enum;
    }
    if (!strcmp(RBStatus, HNSM_XML_RB_STATUS_STARTED))
    {
        rb_enum = E_HNSM_XML_RB_STATUS_STARTED;
    }
    else if (!strcmp(RBStatus, HNSM_XML_RB_STATUS_STOPPED))
    {
        rb_enum = E_HNSM_XML_RB_STATUS_STOPPED;
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"rb status state not recognized :[%s]", RBStatus));
    }
    return rb_enum;
}
#endif

void HNSM_XmlUtilPrintDoc(const SYSTEMUTIL_XML_Document_t doc, const SYSTEMUTIL_CTX_Context ctx)
{
#ifdef HNSM_XML_DEBUG

    DOMString doc_str = NULL;

    /* do not use SYSTEMUTIL_XML_printDoc in order to avoid leaks see CQ1081981 */
    doc_str = SYSTEMUTIL_XML_DocumenttoString(doc, ctx);

    if(NULL != doc_str){
        HNSM_XmlUtilPrintDomString(doc_str);
        SYSTEMUTIL_XML_FreeDOMString(doc_str,ctx);
    }
#endif
}

 void HNSM_XmlUtilPrintNode(const SYSTEMUTIL_XML_Node_t node, const SYSTEMUTIL_CTX_Context vrmCtx)
{
#ifdef HNSM_XML_DEBUG

    DOMString node_str = NULL;

    /* do not use SYSTEMUTIL_XML_printNode in order to avoid leaks see CQ1081981 */
    node_str = SYSTEMUTIL_XML_NodetoString(node,vrmCtx);

    if(NULL != node_str){
        HNSM_XmlUtilPrintDomString(node_str);
        SYSTEMUTIL_XML_FreeDOMString(node_str,vrmCtx);
    }
#endif
}

 void HNSM_XmlUtilPrintDomString(DOMString str)
{
#ifdef HNSM_XML_DEBUG
    BYTE *pCurrent = (BYTE *)str;
    BYTE *endLine = NULL;
    ULONG line_num = 0u;

    HNSM_DECLARE_FUNCTION("HNSM_XmlUtilPrintDomString");

    /* this function was written under the assumption that at the end of the string there is \n\0 (new line and null termination).
    if there is no new line at the end then last line will not be pronted*/
    while (1)
    {
        /*locate BYTEacter in string. return a pointer  to  the  matched
        BYTEacter or NULL if the BYTEacter is not found*/
        endLine = strchr(pCurrent,'\n');
        if (endLine == NULL)
        {
            break;
        }
        *endLine = '\0';

        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"L%d: %s",line_num, pCurrent));

        pCurrent  = endLine;
        pCurrent ++;
        line_num++;

    }
#endif
}

