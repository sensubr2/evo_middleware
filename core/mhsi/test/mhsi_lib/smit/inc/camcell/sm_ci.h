/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File :	sm_ci.h
//  Purpose :	CI api
//  History :
//			 2005-11-29 created by pmy
//              2008-12-29 modified by Dennis Meng
//              2008-12-29 modified by Penghui Liu/LPH
---------------------------------------------------------------------------*/

#ifndef __SM_CI_H
#define __SM_CI_H

#define CI_PLUS_VERSION_1_3_1

#define CI_ERROR_BASE  			0x00300000

#define MAX_APDU_HEAD_LEN		150

// 协议栈本身并不使用以下两个宏，但cap_mmi.c会使用，为了保持兼容暂时先保留。
#define MAX_APDU_LEN 			1024
#define MMI_HIGH_LEVEL           	0x01


/****************************************************************************
//
//  Resource ID Defined by Spec
//
****************************************************************************/
#define RESOURCE_ID_CAS_V1				0x00030041  // Conditional Access Support
#define RESOURCE_ID_MMI_V1				0x00400041  // MMI
#define RESOURCE_ID_PROFILE_V1			0x008F1001  // Operator Profile
#define RESOURCE_ID_CC_V1					0x008C1001  // CI+ Content Control v1
#define RESOURCE_ID_CC_V2					0x008C1002  // CI+ Content Control v2
#define RESOURCE_ID_APPMMI_V1				0x00410041  // resource id of application MMI V1
#define RESOURCE_ID_APPMMI_V2				0x00410042  // resource id of application MMI V2
#define RESOURCE_ID_CP_V1					0x00B000C1  // COPY PROTECTION Support
#define RESOURCE_ID_CAM_UPGRADE_V1		0x008E1001  // resource id of CAM upgrade
#define RESOURCE_ID_SAS_V1					0x00961001  // SAS
#define RESOURCE_ID_CAPVR_V1				0x00971001  // CA PVR
#define RESOURCE_ID_HLC_V1				0x008D1001  // Host Language & Country
#define RESOURCE_ID_DATETIME_V1			0x00240041  // Date-Time
#define RESOURCE_ID_RM_V1					0x00010041  // Resource Manager
#define RESOURCE_ID_RM_V2					0x00010042  // Resource Manager version 2
#define RESOURCE_ID_HC_V1					0x00200041  // host control
#define RESOURCE_ID_HC_V2 					0x00200042  // host control v2
#define RESOURCE_ID_LSC_V2					0x00606002  // lsc v2
#define RESOURCE_ID_LSC_V3					0x00606003  // lsc v3
#define RESOURCE_ID_AI_V1					0x00020041  // Application Information
#define RESOURCE_ID_AI_V2					0x00020042  // Application Information version 2
#define RESOURCE_ID_AI_V3					0x00020043  // Application Information version 3
#define RESOURCE_ID_EPG_FUTURE_EVENT 	0x00780041


/****************************************************************************
//
//  Resources supported by CAM
//
****************************************************************************/
#define CI_PLUS_RESOURCE_NUMBER				13
#define CI_STACK_RESOURCE_ID_RM				RESOURCE_ID_RM_V2
#define CI_STACK_RESOURCE_ID_AI				RESOURCE_ID_AI_V3
#define CI_STACK_RESOURCE_ID_CAS				RESOURCE_ID_CAS_V1
#define CI_STACK_RESOURCE_ID_HC				RESOURCE_ID_HC_V2
#define CI_STACK_RESOURCE_ID_DATETIME		RESOURCE_ID_DATETIME_V1
#define CI_STACK_RESOURCE_ID_MMI				RESOURCE_ID_MMI_V1
#define CI_STACK_RESOURCE_ID_LSC				RESOURCE_ID_LSC_V3
#define CI_STACK_RESOURCE_ID_CC				RESOURCE_ID_CC_V2
#define CI_STACK_RESOURCE_ID_HLC				RESOURCE_ID_HLC_V1
#define CI_STACK_RESOURCE_ID_FIRM_UPGRADE	RESOURCE_ID_CAM_UPGRADE_V1
#define CI_STACK_RESOURCE_ID_OP				RESOURCE_ID_PROFILE_V1
#define CI_STACK_RESOURCE_ID_SAS				RESOURCE_ID_SAS_V1
#define CI_STACK_RESOURCE_ID_APPMMI			RESOURCE_ID_APPMMI_V2


/****************************************************************************
//
// TPDU tags
//
****************************************************************************/
#define CI_TPDU_TAG_TSB				0x80
#define CI_TPDU_TAG_RCV				0x81
#define CI_TPDU_TAG_CREATE_T_C		0x82
#define CI_TPDU_TAG_C_T_C_REPLY		0x83
#define CI_TPDU_TAG_DELETE_T_C		0x84
#define CI_TPDU_TAG_D_T_C_REPLY		0x85
#define CI_TPDU_TAG_REQUEST_T_C		0x86
#define CI_TPDU_TAG_NEW_T_C			0x87
#define CI_TPDU_TAG_T_C_ERROR		0x88
#define CI_TPDU_TAG_DATA_LAST			0xA0
#define CI_TPDU_TAG_DATA_MORE		0xA1

/****************************************************************************
//
// SPDU tags
//
****************************************************************************/
#define CI_SPDU_TAG_SESSION_NUMBER				0X90
#define CI_SPDU_TAG_OPEN_SESSION_REQUEST		0x91
#define CI_SPDU_TAG_OPEN_SESSION_RESPONSE		0x92
#define CI_SPDU_TAG_CREATE_SESSION				0x93
#define CI_SPDU_TAG_CREATE_SESSION_RESPONSE		0x94
#define CI_SPDU_TAG_CLOSE_SESSION_REQUEST		0x95
#define CI_SPDU_TAG_CLOSE_SESSION_RESPONSE		0x96

/****************************************************************************
//
// APDU tags
//
****************************************************************************/
// Resource Manager
#define CI_APDU_TAG_PROFILE_ENQ					0x9F8010  // resource mgr. <--->
#define CI_APDU_TAG_PROFILE						0x9F8011  // resource mgr. <--->
#define CI_APDU_TAG_PROFILE_CHANGE				0x9F8012  // resource mgr. <--->
#define CI_APDU_TAG_MODULE_ID_SEND          			0x9F8013
#define CI_APDU_TAG_MODULE_ID_COMMAND			0x9F8014
// Application Information
#define CI_APDU_TAG_APPLICATION_INFO_ENQ		0x9F8020  // application info. --->
#define CI_APDU_TAG_APPLICATION_INFO				0x9F8021  // application info. <---
#define CI_APDU_TAG_ENTER_MENU					0x9F8022  // application info. --->
#define CI_APDU_TAG_REQUEST_CICAM_RESET			0x9F8023  // Reset      CAM ---> Host
#define CI_APDU_TAG_DATA_RATE_INFO				0x9F8024  // data rate  CAM <--- Host  CAM pcmcia
// Application MMI
#define CI_APDU_TAG_APPMMI_REQ_START         		0x9F8000  // HOST <--- CAM
#define CI_APDU_TAG_APPMMI_REQ_START_ACK		0x9F8001  // HOST ---> CAM
#define CI_APDU_TAG_APPMMI_FILE_REQ          		0x9F8002  // HOST ---> CAM
#define CI_APDU_TAG_APPMMI_FILE_ACK          		0x9F8003  // HOST <--- CAM
#define CI_APDU_TAG_APPMMI_APPABORT_REQ     	 	0x9F8004  // HOST <--> CAM
#define CI_APDU_TAG_APPMMI_APPABORT_ACK     	 	0x9F8005  // HOST <--> CAM
// Content Control
#define CI_APDU_TAG_CC_OPENREQ 					0x9F9001  // cc_open_req       CAM ---> HOST  Host capability evaluation
#define CI_APDU_TAG_CC_OPENCNF					0x9F9002  // cc_open_cnf       CAM <--- HOST  Host capability evaluation
#define CI_APDU_TAG_CC_DATAREQ					0x9F9003  // cc_data_req       CAM ---> HOST  Authentication :Auth key verification :SAC key calculation
#define CI_APDU_TAG_CC_DATACNF					0x9F9004  // cc_data_cnf       CAM <--- HOST  Authentication :Auth key verification :SAC key calculation
#define CI_APDU_TAG_CC_SYNCREQ					0x9F9005  // cc_sync_req       CAM ---> HOST  SAC key calculation
#define CI_APDU_TAG_CC_SYNCCNF	      				0x9F9006  // cc_sync_cnf       CAM <--- HOST  SAC key calculation
#define CI_APDU_TAG_CC_SAC_DATAREQ	  			0x9F9007  // cc_sac_data_req   CAM ---> HOST  CC key calculation :URI transmission and acknowledgement :URI version negotiation
#define CI_APDU_TAG_CC_SAC_DATACNF	  			0x9F9008  // cc_sac_data_cnf   CAM <--- HOST  CC key calculation :URI transmission and acknowledgement :URI version negotiation
#define CI_APDU_TAG_CC_SAC_SYNCREQ	  			0x9F9009  // cc_sac_sync_req   CAM ---> HOST  CC key calculation
#define CI_APDU_TAG_CC_SAC_SYNCCNF	  			0x9F9010  // cc_sac_sync_cnf   CAM <--- HOST  CC key calculation
#define CI_APDU_TAG_CC_PIN_CAP_REQ 	  			0x9F9011  //cc_PIN_capabilities_req  CAM <--- HOST
#define CI_APDU_TAG_CC_PIN_CAP_REPLY  			0x9F9012  //cc_PIN_capabilities_reply  CAM --- >HOST
#define CI_APDU_TAG_CC_PIN_CMD 	      				0x9F9013  //cc_PIN_cmd  CAM <--- HOST
#define CI_APDU_TAG_CC_PIN_REPLY 	  				0x9F9014  //cc_PIN_reply  CAM --- >HOST
#define CI_APDU_TAG_CC_PIN_EVENT	  				0x9F9015  //cc_PIN_event  CAM --- >HOST
#define CI_APDU_TAG_CC_PIN_PLAYBACK   			0x9F9016  //cc_PIN_capabilities_req  CAM <--- HOST
#define CI_APDU_TAG_CC_PIN_MMI_REQ	  			0x9F9017  //cc_PIN_capabilities_req  CAM <--- HOST
// Operator Profile
#define CI_APDU_TAG_OPERATOR_STATUS_REQ		0x9F9C00  // HOST -> CAM, Enter profile and/or request current profile information.
#define CI_APDU_TAG_OPERATOR_STATUS				0x9F9C01  // HOST <- CAM, The current profile status information.
#define CI_APDU_TAG_OPERATOR_NIT_REQ			0x9F9C02  // HOST -> CAM, Request the current CICAM NIT sections.
#define CI_APDU_TAG_OPERATOR_NIT					0x9F9C03  // HOST <- CAM, The current CICAM NIT sections.
#define CI_APDU_TAG_OPERATOR_INFO_REQ			0x9F9C04  // HOST -> CAM, Request the Operator information
#define CI_APDU_TAG_OPERATOR_INFO				0x9F9C05  // HOST <- CAM, The Operator information
#define CI_APDU_TAG_OPERATOR_SEARCH_START		0x9F9C06  // HOST -> CAM, Host permission to initiate a network search.
#define CI_APDU_TAG_OPERATOR_SEARCH_STATUS		0x9F9C07  // HOST <- CAM, CICAM notification that the search has completed.
#define CI_APDU_TAG_OPERATOR_EXIT				0x9F9C08  // HOST -> CAM, The Host has left the service operator profile.
#define CI_APDU_TAG_OPERATOR_TUNE				0x9F9C09  // HOST <- CAM, Request to tune to a specific multiplex location.
#define CI_APDU_TAG_OPERATOR_TUNE_STATUS		0x9F9C0A  // HOST -> CAM, Host tune request has completed.
#define CI_APDU_TAG_OPERATOR_ENTITLEMENT_ACK	0x9F9C0B  // HOST -> CAM, Confirmation that entitlement change has been enacted.
#define CI_APDU_TAG_OPERATOR_SEARCH_CANCEL		0x9F9C0C  // HOST -> CAM, Cancel the current network search.
// Host Control
#define CI_APDU_TAG_TUNE							0x9F8400
#define CI_APDU_TAG_REPLACE						0x9F8401
#define CI_APDU_TAG_CLEAR_REPLACE				0x9F8402
#define CI_APDU_TAG_ASK_RELEASE					0x9F8403
#define CI_APDU_TAG_TUNE_BROADCAST_REQ			0x9F8404
#define CI_APDU_TAG_TUNE_REPLY					0x9F8405
#define CI_APDU_TAG_ASK_RELEASE_REPLY			0x9F8406
// Low Speed Communication
#define CI_APDU_TAG_COMMS_CMD					0x9F8C00
#define CI_APDU_TAG_CONNECTION_DESCRIPTOR		0x9F8C01
#define CI_APDU_TAG_COMMS_REPLY					0x9F8C02
#define CI_APDU_TAG_COMMS_SEND_LAST				0x9F8C03
#define CI_APDU_TAG_COMMS_SEND_MORE			0x9F8C04
#define CI_APDU_TAG_COMMS_RCV_LAST				0x9F8C05
#define CI_APDU_TAG_COMMS_RCV_MORE				0x9F8C06
// Conditional Access Support
#define CI_APDU_TAG_CA_INFO_ENQ					0x9F8030  // CA Support --->
#define CI_APDU_TAG_CA_INFO						0x9F8031  // CA Support <---
#define CI_APDU_TAG_CA_PMT						0x9F8032  // CA Support --->
#define CI_APDU_TAG_PMT_REPLY						0x9F8033  // CA Support <---
// CAM Firmware Upgrade
#define CI_APDU_TAG_CAM_UPGRADE        				0x9F9D01  // HOST <-- CAM
#define CI_APDU_TAG_CAM_UPGRADE_REPLY  			0x9F9D02  // HOST --> CAM
#define CI_APDU_TAG_CAM_UPGRADE_PROGR  			0x9F9D03  // HOST <-- CAM
#define CI_APDU_TAG_CAM_UPGRADE_COMPL 			0x9F9D04  // HOST <-- CAM
// Host Language & Country
#define CI_APDU_TAG_COUNTRY_ENQ					0x9F8100  // country   CAM ---> Host
#define CI_APDU_TAG_COUNTRY				    		0x9F8101  // country   CAM <--- Host
#define CI_APDU_TAG_LANGUAGE_ENQ					0x9F8110  // language  CAM ---> Host
#define CI_APDU_TAG_LANGUAGE						0x9F8111  // language  CAM <--- Host
// Date-Time
#define CI_APDU_TAG_DATE_TIME_ENQ				0x9F8440  // Date-time <---
#define CI_APDU_TAG_DATE_TIME						0x9F8441  // Date-time --->
// MMI
#define CI_APDU_TAG_CLOSE_MMI						0x9F8800  // MMI --->
#define CI_APDU_TAG_DISPLAY_CONTROL				0x9F8801  // MMI <---
#define CI_APDU_TAG_DISPLAY_REPLY					0x9F8802  // MMI --->
#define CI_APDU_TAG_TEXT_LAST						0x9F8803  // MMI <---
#define CI_APDU_TAG_TEXT_MORE					0x9F8804  // MMI <---
#define CI_APDU_TAG_KEYPAD_CONTROL				0x9F8805  // MMI <---
#define CI_APDU_TAG_KEYPRESS						0x9F8806  // MMI --->
#define CI_APDU_TAG_ENQ							0x9F8807  // MMI <---
#define CI_APDU_TAG_ANSW							0x9F8808  // MMI --->
#define CI_APDU_TAG_MENU_LAST						0x9F8809  // MMI <---
#define CI_APDU_TAG_MENU_MORE					0x9F880A  // MMI <---
#define CI_APDU_TAG_MENU_ANSW					0x9F880B  // MMI --->
#define CI_APDU_TAG_LIST_LAST						0x9F880C  // MMI <---
#define CI_APDU_TAG_LIST_MORE						0x9F880D  // MMI <---
#define CI_APDU_TAG_SUBTITLE_SEGMENT_LAST		0x9F880E  // MMI <---
#define CI_APDU_TAG_SUBTITLE_SEGMENT_MORE		0x9F880F  // MMI --->
#define CI_APDU_TAG_DISPLAY_MESSAGE				0x9F8810  // MMI <---
#define CI_APDU_TAG_SCENE_END_MARK				0x9F8811  // MMI <---
#define CI_APDU_TAG_SCENE_DONE					0x9F8812  // MMI <---
#define CI_APDU_TAG_SCENE_CONTROL				0x9F8813  // MMI --->
#define CI_APDU_TAG_SUBTITLE_DOWNLOAD_LAST		0x9F8814  // MMI <---
#define CI_APDU_TAG_SUBTITLE_DOWNLOAD_MORE	0x9F8815  // MMI --->
#define CI_APDU_TAG_FLUSH_DOWNLOAD				0x9F8816  // MMI <---
#define CI_APDU_TAG_DOWNLOAD_REPLY				0x9F8817  // MMI <---
//SAS
#define CI_APDU_TAG_CA_SAS_CONNECT_CNF			0x9F9A01
#define CI_APDU_TAG_CA_SAS_ASYNC_MSG			0x9F9A07

/****************************************************************************
//
//  Structure and Enum define
//
****************************************************************************/
typedef int (*sessionHandler)(unsigned long params, unsigned char *i_pdata, unsigned long i_datalen,  void *extParams);
typedef void (*appCallback_t)(void);
typedef unsigned long (*CloseSessionCallback)(unsigned long value1, unsigned long value2);
typedef unsigned long (*SessionCloseCallback)(unsigned long i_dwSessionNum, unsigned long i_dwValue1, unsigned long i_dwValue2);
typedef unsigned long (*SessionApduRecvCallback)(unsigned long i_dwSessionNum, 
												    	unsigned char *i_pbApduData, 
												    	unsigned long i_dwApduSize, 
												   	unsigned long *o_pdwIsProcessed,  	//TURE表示协议栈不用将APDU传给应用, FALSE表示协议栈要将APDU传给应用
												  	unsigned long i_dwValue1,
												   	unsigned long i_dwValue2);
typedef unsigned long (*SM_CIFuncGetDateTimeCallback_t)(int *o_year, int *o_month, int *o_day,
															int *o_hour, int *o_minitue, int *o_second);

typedef enum
{
	CI_ERROR_ARGUMENT = CI_ERROR_BASE,
	CI_ERROR_RESOURCE_NOT_EXISTS,
	CI_ERROR_RESOURCE_NOT_AVAILABLE,
	CI_ERROR_RESOURCE_LOWER_VERSION,
	CI_ERROR_RESOURCE_BUSY,
	CI_ERROR_SESSION_NOT_ALLOCATED,
	CI_ERROR_SESSION_ALREADY_OPENED,
	CI_ERROR_UNEXPECTED_TAG,
	CI_ERROR_NO_DATA,
	CI_ERROR_TIMEOUT,
	CI_ERROR_MEMORY_MALLOC,
	CI_ERROR_SESSION_FORCED_CANCEL,
}ci_error_code_t;

typedef enum //index value of the resource in the resource list
{
	LIST_IDX_RM = 0,
	LIST_IDX_AP,
	LIST_IDX_CAS,
	LIST_IDX_HC,
	LIST_IDX_DATETIME,
	LIST_IDX_MMI,
	LIST_IDX_LSC,
	LIST_IDX_CC,
	LIST_IDX_HLC,
	LIST_IDX_UPGRADE,
	LIST_IDX_OP,
	LIST_IDX_SAS,
	LIST_IDX_APPMMI,
}ci_resource_idx_t;

typedef enum
{
	CI_EVENT_SESSION_HOST_RESPONSE = 0x00000001,
	CI_EVENT_SESSION_FORCED_CANCEL = 0x00000002,
	CI_EVENT_SESSION_RESPONSE_MATCH = 0x00000004,
	CI_EVENT_SESSION_APDU_LIST_NOT_EMPTY = 0x00000008,
	CI_EVENT_SESSION_READ_PRIORITY_0 = 0x0000,
	CI_EVENT_SESSION_READ_PRIORITY_1 = 0X0100,
	CI_EVENT_SESSION_READ_PRIORITY_2 = 0X0200,
	CI_EVENT_SESSION_READ_PRIORITY_3 = 0X0400,
	CI_EVENT_SESSION_READ_PRIORITY_4 = 0X0800
}ci_session_event_t;

//ADPU结构定义
//m_memory_type指定APDU主体的存放介质，LIB可能需要根据此来判断读数据的驱动方式，
//MEMORY_TYPE_RAM_DYN是上层动态分配的内存，LIB在将数据发送出去后会自动释放它。
//MEMORY_TYPE_RAM是堆栈区，无需LIB去释放它，但要求timeout为-1.
typedef enum
{
	MEMORY_TYPE_RAM_NO_FREE,  //Stack area don't need to be free.
	MEMORY_TYPE_RAM_AUTO_FREE,  //Dynamic area will be free automatically.
	MEMORY_TYPE_NVM,  // Non-volatile Memory, e.g. Flash.
	MEMORY_TYPE_SRAM,
	MEMORY_TYPE_SD  //Not used
}ci_mem_type_t;

typedef enum  //CI probe mask
{
	CI_PROBE_LPDU	= 0x0001,	//trace lpdu
	CI_PROBE_TPDU	= 0x0002,	//trace tpdu
	CI_PROBE_SPDU	= 0x0004,	//trace spdu
	CI_PROBE_APDU	= 0x0008,	//trace apdu
	CI_PROBE_LIVE	= 0x0010,	//trace live status
	CI_PROBE_ALL	= 0x00FF,	//trace all
}ci_trace_opt_t;

typedef enum 
{
	CI_OPT_PROBE,  //set ci probe mask
	CI_OPT_FUNC_MALLOC,  //set ci memory allocate and free function
	CI_OPT_FUNC_FREE,  //set ci memory allocate and free function
	CI_OPT_LINK_TASK_PRIORITY,  //set ci link task priority
	CI_OPT_SESSION_CLOSE_CALLBACK,  //set the close_session callback
	CI_OPT_GET_DATE_TIME_CALLBACK,  //set the callback function for getting date and time
}ciOption_t;

typedef struct
{
	unsigned char m_appType;
	unsigned long	m_appManufacturer;
	unsigned long  m_manufCode;
	unsigned char *m_infoText;
	appCallback_t m_onAppStart;
	appCallback_t m_onMenuEnter;
	unsigned long *m_hostRsrcList;
	unsigned long m_hostRsrcMax;
	unsigned long *m_hostRsrcNumber;
}ciInfo_t;

typedef struct
{
	char *m_data;
	int m_length;
}DU;

typedef struct
{
	int m_memoryType;
	unsigned char m_apduHeader[MAX_APDU_HEAD_LEN];
	unsigned long m_apduHeaderLen;
	unsigned char *m_pApduBody;
	unsigned long m_apduBodySize;
}apdu_t;

typedef struct
{
	unsigned long m_dwResourceId;
	unsigned long m_dwMaxRecvApduCount;
	unsigned long m_dwTimeout;
	SessionApduRecvCallback m_callbackSessionApduRecv; //协议栈收到APDU时调用该回调函数。
	SessionCloseCallback m_callbackSessionClose; //协议栈收到主机的会话关闭请求并发出响应之后调用该函数。
}session_open_param_t;


/****************************************************************************
//
//  API
//
****************************************************************************/
unsigned long SM_CIInit(const ciInfo_t*  i_ciInfo);
unsigned long SM_CISetOptions(ciOption_t i_optId, unsigned long i_value1, unsigned long i_value2);
unsigned char SM_HostResourcesQuery(unsigned long *io_maxVersion);
unsigned char SM_WaitSpduReady(unsigned long i_dwTimeout);
unsigned long SM_SessionOpen(unsigned long i_resourceId, unsigned long* o_sessionNumber, unsigned long i_timeout);
unsigned long SM_SessionOpenEx(session_open_param_t *i_pSessionOpenParam, unsigned long *o_pdwSessionNum);
unsigned long SM_SessionClose(unsigned long i_sessionNumber, unsigned long i_timeout);
unsigned long SM_SessionDataReady(unsigned long i_sessionNumber, unsigned long* o_thereIsData);
unsigned long SM_SessionRead(unsigned long i_sessionNumber, DU* o_apdu, unsigned long i_timeout); //unit is ms
unsigned long SM_SessionReadEx(unsigned long	 i_sessionNumber,
									DU *o_apdu,
									unsigned long i_timeout,
									const unsigned long *i_apdu_tag_list,
									const unsigned long i_apdu_tag_list_len,
									unsigned long i_sessionReadPriority);
unsigned long SM_SessionWrite(unsigned long i_sessionNumber, const DU *i_apdu);
unsigned long SM_SessionWriteEx(unsigned long	i_sessionNumber, apdu_t *i_apdu, unsigned char i_is_wait);
unsigned long SM_SessionForcedCancel(unsigned long i_sessionNumber,unsigned long i_cancelFlag);
unsigned long SM_SessionHandlerSet(unsigned long i_sessionID, const sessionHandler i_funcHandler, void *i_funcExtParams);
unsigned long SM_ApduLengthFieldRead(const DU *i_apdu, unsigned long i_startIndex, unsigned long *o_endIndex);
unsigned long SM_ApduLengthFieldWrite(DU *o_apdu, unsigned long i_length);
unsigned long SM_ApduTagRead(const DU*  	i_apdu, unsigned long  i_startIndex, unsigned long *o_endIndex);
unsigned long SM_ApduTagWrite(DU *o_apdu, unsigned long i_tag);
unsigned long SM_SessionForcedCancel(unsigned long i_sessionNumber, unsigned long i_cancelFlag);
void SM_CiCamResetREQ();

// SM1660的ramdon.c需要使用此函数
unsigned long CI_GetHostDateTime(int *o_year,	int *o_month, int *o_day,
									int *o_hour, int *o_minitue, int *o_second);


#endif // __SM_CI_H

