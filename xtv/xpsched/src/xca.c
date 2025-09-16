/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: XCA.c $    $Revision: 10 $
  VSS last change:    $Author: Skroner $    $Date: 7/12/04 5:20p $    $Modtime: 7/12/04 2:40p $

\*****************************************************************************/



/******************************************************************************\
  \Include files
\******************************************************************************/

#include "xdebug_ng.h"
#include "pscser_common.h"
#include "ndstypes.h"
#include "n3t009.h"

#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
#include "n3t060.h"
#endif

#include "ca_psc.h"
#include "xca.h"
#include "xmwinit.h"
#include "xca_purchase.h"
#include "xinit_int.h"

XDEBUG_DEFINE_FILE(__FILE__, XPSCHED)
/******************************************************************************\
  \Definitions
\******************************************************************************/



/* verifier msg parts */
#define CA_MSG_ID       info.l[0]
#define CA_MSG_PAYLOAD  info.l[1]

/* CA message base which is added to the original id from n3t009.h */
#define XCA_MSG_ID_BASE	0x8000

/* unique payload sent to the verifier in order to get the-
   last msg payload from the verifier: */
#define CA_MSG_PAYLOAD_GET_LAST_PAYLOAD 0xFFFFFFFF

/* verifier message parsing macros */
#define JUMP_AND_CHECK(x)    { desc_offset+= (x);                                       \
                              if ( desc_offset-data_offset-1 > data[data_offset+1] )  \
                              { XDEBUG_ASSERT_ZERO (("\t TOO SHORT descriptor! \n")); \
                                 stat = X_ERROR; break; } }

/* Tells whether bit b in number n is set or not */
#define BITSET(n,b)   (((n)&(1<<(b)))!=0)
#define BITMAPSET(m,b)  BITSET(m[(b)/8],(b)%8)

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
#define XCA_RE_PURCHASABLE_DEFAULT_VALUE	XFALSE /* =do not keep until med */
#elif defined XTVSER_CONFIG_PROJECT_MOR
#define XCA_RE_PURCHASABLE_DEFAULT_VALUE	XFALSE /* =do not keep until med */
#elif defined XTVSER_CONFIG_PROJECT_DIRECTV
#define XCA_RE_PURCHASABLE_DEFAULT_VALUE	XTRUE
#else
#error "Not implemented for this project"
#endif


#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
#define XTVSER_CA_APP_ID	0x20
#define XTVSER_CA_PROVIDER_ID	0x01
#endif /* XTVSER_CONFIG_PROJECT_SKY_PLUS */


/* Descriptor parts */
#define DESCRIPTOR_TAG_INDEX      0
#define DESCRIPTOR_LENGTH_INDEX   1

/* Size of array used for allocating memory for verifier payload output. */

#define CA_MAX_PAYLOAD_SIZE  (MW_MAX_PURCHASE_DATA_SIZE + 100) /* = 1124 , the payload size - it's on the stack,
																it was 100, make sure there is enough stack room */

/* Position of XTV subscriber bit */
#ifdef XTVSER_CONFIG_PROJECT_SKYIT /* KTAL: SKIT must be first since it defines also the SKY_PLUS macro */
/* no bit offset - use verifier descriptor only */

#elif defined (XTVSER_CONFIG_PROJECT_SKY_PLUS)
#define MYSKY_BIT_OFFSET  225

#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)
/* no bit offset - use verifier descriptor only */

#elif defined(XTVSER_CONFIG_PROJECT_MOR)
/* should work with verifier descriptor and not read the region bits directly */
/* see NDSqc00128579 - xca.c: remove MYSKY_BIT_OFFSET definition for MOR */
/* in tha past the bit was defined as 200 */

#else
#error "Not implemented for this project"
#endif


/* Size of region bits block */
#define REGION_BLOCK_SIZE 32

/* Length of ca service id */
#define CA_SERVICE_ID_LEN 4


#ifndef EXTENDED_CONFIG_INFO_DESCRIPTOR_TAG
#define EXTENDED_CONFIG_INFO_DESCRIPTOR_TAG           0x36
#endif /* EXTENDED_CONFIG_INFO_DESCRIPTOR_TAG */

#ifndef CA_EV_PURCHASE_PACKET_DATA
#define CA_EV_PURCHASE_PACKET_DATA           17
#endif /* CA_EV_PURCHASE_PACKET_DATA */

#ifndef MAXIMUM_EXTENSION_DATE_DESCRIPTOR_TAG
#define MAXIMUM_EXTENSION_DATE_DESCRIPTOR_TAG     0x38
#endif /* MAXIMUM_EXTENSION_DATE_DESCRIPTOR_TAG */

#ifndef FINAL_EXPIRY_DATE_DESCRIPTOR_TAG
#define FINAL_EXPIRY_DATE_DESCRIPTOR_TAG         0x39
#endif /* FINAL_EXPIRY_DATE_DESCRIPTOR_TAG */

#ifndef PURCHASE_PACKET_DESCRIPTOR_TAG
#define PURCHASE_PACKET_DESCRIPTOR_TAG         0x3A
#endif /* PURCHASE_PACKET_DESCRIPTOR_TAG */

#ifndef ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR_TAG
#define ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR_TAG  0x37
#endif /* ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR_TAG */

#ifndef PREPARE_TO_SAVE
#define PREPARE_TO_SAVE                   6
#endif /* PREPARE_TO_SAVE */


/******************************************************************************\
  \Constants
\******************************************************************************/

/******************************************************************************\
  \Variables
\******************************************************************************/

/* the following two variables are updated according to-
   the state change messages come from the verifier */
static XBOOL isXTVEntitled = XFALSE; /* whether the user is entitled to XTV functionality */
static XBOOL isCACardPresent = XFALSE; /* whether there is a card present in the STB */
/*Variable to store the CA system id*/
#ifdef XTVSER_FEATURE_BDL
static XUSHORT xca_system_id = 0xFFFF;
#endif
/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

PRVFUNC XSTATUS XcaHandleMsgEventStatus (_in_ XMSG *msg);
PRVFUNC XSTATUS XcaHandleMsgModuleConfig (_in_ XMSG *msg);
PRVFUNC XSTATUS XcaHandleMsgCardStatus (_in_ XMSG *msg);
PRVFUNC XSTATUS XcaHandleMsgSlotUpdate (_in_ XMSG *msg);
PRVFUNC XSTATUS XcaSendPPVUpdateMsg (void);
PRVFUNC XSTATUS XcaGetCaPayload(_in_ XMSG *msg, _out_ XUCHAR *msg_payload, _in_out_ XLONG *msg_payload_len);
PRVFUNC XSTATUS XcaBuildProgramTypeDescriptor (_in_ XCONNECTION xcon, _in_ E_CAPSC_PROGRAM_TYPE program_type, _out_ XUCHAR *program_type_descriptor, _out_ int *prog_type_desc_size);
PRVFUNC XSTATUS XcaBuildRecordStatusDescriptor (_in_ E_CAPSC_RECORD_STATUS rec_status, _out_ XUCHAR *record_status_descriptor, _out_ int *rec_status_desc_size);
PRVFUNC void XcaPrintCaPayload (_in_ XLONG length, _in_ XUCHAR *payload) ;
PRVFUNC XSTATUS XcaXtimeToCaTime (_in_ XTIME *xtime, _out_ CAPSC_DATE_TIME *system_time);
PRVFUNC XSTATUS XcaCaTimeToXtime (_in_ XUCHAR *system_time, _out_ XTIME *xtime);
PRVFUNC XULONG XcaTranslate2Num (_in_ XUCHAR *arr, _in_ XULONG length);
PRVFUNC void XcaTranslate2Char (_in_ XULONG in, _out_ XUCHAR *out, _in_ XULONG length);

PRVFUNC XSTATUS XCA_BuildAppIdDesc (_out_ XUCHAR  *app_id_descriptor);
PRVFUNC XSTATUS XCA_BuildDataSourceDescriptor (_in_ XCONNECTION xcon, _out_ XUCHAR *data_source_descriptor);
PRVFUNC XSTATUS XCA_BuildServiceIdentifierDescriptor (_in_ XSERVICE_REF *serv_ref, _out_ XUCHAR *service_identifier_descriptor);
PRVFUNC XSTATUS XCA_BuildStreamReferenceDescriptor (_in_ XSTREAM_REF *stream_ref, _out_ XUCHAR *stream_reference_descriptor);
/* mean time no need - we give NULL to verifier */
/*PRVFUNC XSTATUS XCA_BuildFecmKeyDescriptor (XUSHORT fecm_key, XUCHAR *fecm_key_descriptor);*/
PRVFUNC XSTATUS XCA_BuildPurchaseInfoDescriptor (_in_ XUCHAR action, _in_ XUCHAR option_num, _in_ XULONG request_tag, _out_ XUCHAR *purchase_info_descriptor);
PRVFUNC XSTATUS XcaParseDescriptor(_in_ XUCHAR desc_tag, _in_ XUCHAR *data, _in_ XLONG data_len, _out_ void *parsed_desc);
PRVFUNC XSTATUS XCA_HandleNumberOfPO (_in_ XMSG *msg);
PRVFUNC XSTATUS XCA_HandlePurchaseOptionData (_in_ XMSG *msg);
PRVFUNC XSTATUS XCA_HandleProcessedPurchasePacketArrived (_in_ XMSG *msg);
PRVFUNC XSTATUS XCA_GenerateRequest (_in_ XULONG request_tag, _in_ XUCHAR action, _in_ XUCHAR option_num, _in_ XUCHAR * fecm);
PRVFUNC XSTATUS XCA_VerifierStat2Xstatus (_in_ NDS_STATUS verifier_stat);
PRVFUNC XBOOL   XCA_CheckCaModuleStatus_HasProblems (_in_ unsigned char ca_module_status);
PRVFUNC XBOOL   XCA_CheckPurchaseProblemByte0_HasProblems (_in_ unsigned char purchase_problem_byte_0);
PRVFUNC XSTATUS XCA_GetNumOfPOsFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len, _out_ int * numOfPOs);
PRVFUNC XSTATUS XCA_GetRequestTagFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len, _out_ XULONG * requestTag);
PRVFUNC XSTATUS XCA_GetPOindexFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len, _out_ int * POindex);
PRVFUNC XSTATUS XCA_GetPOdataFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len,
										_out_ int * entitelment_type,
										_out_ XTIME * expiration_date,
										_out_ unsigned char * ca_service_id);
PRVFUNC XSTATUS XCA_GetPOproblemsFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len,
										_out_ XBOOL * has_problems,
										_out_ XBOOL * is_authorized,
										_out_ XBOOL * is_re_purchasable );
PRVFUNC XSTATUS XCA_GetMEDFromMsg( _in_ XUCHAR *msg_payload, _in_ XLONG msg_len,_out_ XTIME * med );
PRVFUNC XSTATUS XCA_GetFEDFromMsg( _in_ XUCHAR *msg_payload, _in_ XLONG msg_len,_out_ XTIME * fed );

PRVFUNC XSTATUS XCA_GetRentOptionDataFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len, _out_ XULONG * rent_duration);

#ifdef XTVSER_RECALC_EXPIRY
PRVFUNC XSTATUS XCA_GetMEDFromEntitlementDescriptor(_in_ XUCHAR *msg_payload, _in_ XLONG msg_len,_out_ XTIME * med_from_entitlement_descriptor);
#endif
PRVFUNC XSTATUS XCA_GetProcessedPacketFromMsg( _in_ XUCHAR *msg_payload, _in_ XLONG msg_len,
											_out_ unsigned char * purchase_data );


/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*============================================================================*/
PKGFUNC XSTATUS XCA_Init(void) {
	XDEBUG_DEFINE_FUNC(XCA_Init)

	XSTATUS stat=X_OK;
	XMSG msg;

	XDEBUG_APIENTER_0(0u, "started");

#if !defined(XTVSER_FEATURE_IS_PAIRED_CHECK)

	/* KTAL: on STBS put CA allowed by default */
	isXTVEntitled = XTRUE; /* STUB whether the user is entitled to XTV functionality */
	isCACardPresent = XTRUE; /* STUB whether there is a card present in the STB */

	XDEBUG_WARNING_0(0u, "!!!!!!!!!!! WARNING! Working without SMART CARD !!!!!!!!!!!!!\n");
#else

	/* initilize isCACardPresent global variable: */
	msg.XCLASS = PSC_MSG_CLASS;
	msg.XTYPE = E_PSC_NOTIFY_INTERNAL_CA;
	msg.CA_MSG_ID = CA_EV_CARD_STATUS + XCA_MSG_ID_BASE;
	msg.CA_MSG_PAYLOAD = CA_MSG_PAYLOAD_GET_LAST_PAYLOAD;
	XcaHandleMsgCardStatus(&msg);

	/* initilize isXTVEntitled global variable: */
	msg.XCLASS = PSC_MSG_CLASS;
	msg.XTYPE = E_PSC_NOTIFY_INTERNAL_CA;
	msg.CA_MSG_ID = CA_EV_CA_MODULE_CONFIG + XCA_MSG_ID_BASE;
	msg.CA_MSG_PAYLOAD = CA_MSG_PAYLOAD_GET_LAST_PAYLOAD;
	XcaHandleMsgModuleConfig(&msg);
#endif /* XTVSER_FEATURE_IS_PAIRED_CHECK */

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS XCA_Shut(void)
{
	XDEBUG_DEFINE_FUNC(XCA_Shut)

	XSTATUS stat;

	

	stat = X_OK;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS XCA_TimeArrived(void) {
	XDEBUG_DEFINE_FUNC(XCA_TimeArrived)

	XSTATUS stat=X_OK;/*function status*/
    CAPSC_DATE_TIME ca_time;/*current time - ca format*/
	XTIME current_time=XTIME_NULL;/*current time*/

	XDEBUG_APIENTER_0(0u, "started");

    /* initialize verifier time */
	if (stat==X_OK){
		stat=TDATE_GetCurrent (&current_time);
	}
	if (stat==X_OK)
		stat=XcaXtimeToCaTime (&current_time,&ca_time);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	if (stat==X_OK)
	{
		XDEBUG_EXTBEFORE_0(0u, "CA_PSC_InitSystemTime");
        stat=CA_PSC_InitSystemTime (&ca_time);
		XDEBUG_EXTAFTER_7(0u, "CA_PSC_InitSystemTime, status = %d, time = %d/%d/%d %d:%d:%d", stat, ca_time.day, 
			ca_time.month, ca_time.year, ca_time.hours, ca_time.minutes, ca_time.seconds);

	}
#endif
	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS XCA_MonitorService (_in_ XCONNECTION play_xcon, _in_ XBOOL isStart, _in_ XBOOL isManualRecord, _in_ XBOOL is_recording, _in_ XCA_HANDLE_TYPE xcaHandle)
{
	XDEBUG_DEFINE_FUNC(XCA_MonitorService)

	XSTATUS    stat=X_OK;
    CAPSC_MONITOR *ca_monitor_handle_ptr;
    CAPSC_MONITOR ca_monitor_handle;
    E_CAPSC_PROGRAM_TYPE program_type;
	E_CAPSC_RECORD_STATUS record_status;
    CAPSC_PROGRAM_TYPE_DESCRIPTOR prog_type_desc;
	CAPSC_RECORD_STATUS_DESCRIPTOR rec_status_desc;
	XUCHAR	descriptors_buff[sizeof(CAPSC_PROGRAM_TYPE_DESCRIPTOR) + sizeof(CAPSC_RECORD_STATUS_DESCRIPTOR)];
    CAPSC_PROGRAM_INFO program_info;
	XCONN_MW_TAG mw_con_tag = 0;
	int prog_type_desc_size = 0; /* the size of what was really written into prog_type_desc */
	int rec_status_desc_size = 0; /* the size of what was really written into rec_status_desc */

	XDEBUG_APIENTER_4(0u, "play_xcon = %d, isStart = %d, isManualRecord = %d, is_recording = %d", 
		play_xcon, isStart, isManualRecord, is_recording);

	/* update program type */
	if (isManualRecord == XTRUE) { /* a manual record program */
		program_type=CAPSC_MANUAL_RECORD_PROGRAM;
	} else { /* not manual record */
   		program_type=CAPSC_REGULAR_PROGRAM;
	}

	/* update ca monitor */
	if (xcaHandle.ca_info_length != 0) {
		/* Handle PPV programs. */
		ca_monitor_handle.ca_info_length = xcaHandle.ca_info_length;
		ca_monitor_handle.ca_info = xcaHandle.ca_info;
		ca_monitor_handle_ptr = &ca_monitor_handle;
	} else { /* not a PPV program */
		ca_monitor_handle_ptr = XNULL;
    }

	if ( (isManualRecord == XTRUE) && (xcaHandle.ca_info_length != 0)) {
		XDEBUG_ASSERT_ZERO ("Manual recording could not be a PPV event.");
	}

	/* Build program type descriptor and call verifier. */
#ifdef XTVSER_CONFIG_PROJECT_HOT
	mw_con_tag = 6; /* stat = XMW_CONN_GetTag (play_xcon, &mw_con_tag); */
#else
	XDEBUG_EXTBEFORE_1(0u, "XMW_CONN_GetTag, play_xcon = %d", play_xcon);
	stat = XMW_CONN_GetTag (play_xcon, &mw_con_tag);
	XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetTag, status = %d, tag = %d", stat, mw_con_tag);
#endif
	if (stat == X_OK) {
		stat = XcaBuildProgramTypeDescriptor(mw_con_tag, program_type, (void *)&prog_type_desc, &prog_type_desc_size);
	}

	if (is_recording == XTRUE) {
		record_status = CAPSC_RECORDING_PROGRAM;
	} else {
		record_status = CAPSC_NON_RECORDING_PROGRAM;
	}

	/* Build record status descriptor and call verifier. */
if (stat == X_OK) {
    stat= XcaBuildRecordStatusDescriptor(record_status, (void *)&rec_status_desc, &rec_status_desc_size);
}
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
    if (stat==X_OK) 
	{
		memcpy ( &descriptors_buff[0], &prog_type_desc, prog_type_desc_size );
		memcpy ( &descriptors_buff[prog_type_desc_size], &rec_status_desc, rec_status_desc_size );
    	program_info.info = (void *)&descriptors_buff;
        program_info.info_length = prog_type_desc_size + rec_status_desc_size ; /* cperel fixed from :sizeof(CAPSC_PROGRAM_TYPE_DESCRIPTOR) + sizeof(CAPSC_RECORD_STATUS_DESCRIPTOR);*/

		XDEBUG_EXTBEFORE_2(0u, "CA_PSC_MonitorServiceRequest, isStart = %d, ca_monitor_handle_ptr = 0x%x", isStart, ca_monitor_handle_ptr);
        stat=CA_PSC_MonitorServiceRequest ((int)isStart, ca_monitor_handle_ptr,&program_info);
		XDEBUG_EXTAFTER_1(0u, "CA_PSC_MonitorServiceRequest, status = %d", stat);
    }
#endif
	XDEBUG_HIGH_REPORT_2(0u, "program_type= %d, isStart= %d",program_type,isStart);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS XCA_IsXTVEntitled(_out_ XBOOL *is_xtv_entitled) {

	XDEBUG_DEFINE_FUNC(XCA_IsXTVEntitled)

	XSTATUS status = X_OK;



	*is_xtv_entitled = isXTVEntitled;

#if !defined(XTVSER_FEATURE_IS_PAIRED_CHECK)
	XDEBUG_WARNING_0(0u, "!!!!!!!!!!! WARNING! Working without SMART CARD !!!!!!!!!!!!!\n");
#endif /* XTVSER_FEATURE_IS_PAIRED_CHECK */

	if (!isCACardPresent) {
		status = E_XCA_NO_CARD;
		*is_xtv_entitled = XFALSE;
	}

	XDEBUG_APIEXIT_2(0u, "finished. is_xtv_entitled=%d,status=%d\n",*is_xtv_entitled,status);

	return status;
}


/*============================================================================*/
#ifdef XTVSER_FEATURE_BDL
PKGFUNC XSTATUS XCA_GetCASystemID(_out_ XUSHORT *ca_sys_id) {

	XSTATUS stat = X_OK;
	if(ca_sys_id  == NULL)
	{
		stat = XSTATUS_ERROR;
	}
	else
	{
	*ca_sys_id = xca_system_id;
	}

	 return stat;
}
#endif

/*============================================================================*/
PKGFUNC XSTATUS XCA_IsPaired(_out_ XBOOL *is_paired) {

	/* KTAL - need to be implement this with a notification
	like in XTV Entitlement, and not the current way... */

	XDEBUG_DEFINE_FUNC(XCA_IsPaired)

	NDS_STATUS status = X_OK;

	int								data_len;
    XUCHAR							data_buffer[256];
	CAPSC_VIEWING_CARD_CONFIG_DESCRIPTOR	extended_config;

#define XTV_PROJECT_CA_BASE_EVENT	 0x8000  /* Base event for CA events in n3t009.h */

	*is_paired=XFALSE;

	if (!isCACardPresent)
		status = E_XCA_NO_CARD;

	if (status == X_OK)
	{
		XDEBUG_EXTBEFORE_2(0u, "CaApi_GetCaEventPayloadLength, event_id = %d, payload_handle = 0x%x", 
			CA_EV_CA_MODULE_CONFIG+XTV_PROJECT_CA_BASE_EVENT, 0xffffffff);
		status=CaApi_GetCaEventPayloadLength(CA_EV_CA_MODULE_CONFIG+XTV_PROJECT_CA_BASE_EVENT,
			0xffffffff,&data_len);
		XDEBUG_EXTAFTER_2(0u, "CaApi_GetCaEventPayloadLength, status = %d, Data length = %d", status, data_len);
	}
	if(status==X_OK)
	{
		XDEBUG_EXTBEFORE_3(0u, "CaApi_GetCaEventPayload, event_id = %d, payload_handle = 0x%x, buf_size = %d", 
			CA_EV_CA_MODULE_CONFIG+XTV_PROJECT_CA_BASE_EVENT, 0xffffffff, 256);
		status=CaApi_GetCaEventPayload(CA_EV_CA_MODULE_CONFIG+XTV_PROJECT_CA_BASE_EVENT,0xffffffff,
										   256,&data_len,data_buffer);
		XDEBUG_EXTAFTER_2(0u, "CaApi_GetCaEventPayload, status = %d, Data length = %d", status, data_len);
	}
	if(status==X_OK)
	{
		status = XcaParseDescriptor(VIEWING_CARD_CONFIG_DESCRIPTOR_TAG, data_buffer, data_len, &extended_config);
	}
	if (status==X_OK)
		*is_paired = (XBOOL)extended_config.paired;

	XDEBUG_LOW_REPORT_2(0u, "finished. is_paired=%d, status=%d.",*is_paired,status);

    if (status == CARD_ERROR) {
        status=E_XCA_NO_CARD;
    }

	return status;
}

/*============================================================================*/
PKGFUNC XSTATUS XCA_CancelProgram(_in_ XCA_HANDLE_TYPE xcaHandle)
{
	XDEBUG_DEFINE_FUNC(XCA_CancelProgram)

	XSTATUS    stat=X_OK;

	

	XDEBUG_EXTBEFORE_1(0u, "CaApi_CancelPurchase, card_id = %d", 0);
    stat=CaApi_CancelPurchase (0, xcaHandle.ca_info);
	XDEBUG_EXTAFTER_1(0u, "CaApi_CancelPurchase, status = %d", stat);

	if(stat != X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u, "returned stat= %d.",stat);
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status=%d\n",X_OK);

	return X_OK;
}

/*============================================================================*/
PKGFUNC XSTATUS XCA_IsEqualServiceId (_in_ XCA_HANDLE_TYPE xcaHandle, _in_ XUCHAR *caServiceId, _out_ XBOOL *isEqualId)
{
	XDEBUG_DEFINE_FUNC(XCA_IsEqualServiceId)

	XSTATUS stat;  /* function return status */
    CAPSC_IPPV_RECORD_HANDLE_DESCRIPTOR recordHandleDesc; /* parsed descriptor of record handle */

	

	stat = X_OK;
	*isEqualId = XFALSE;

    if (stat == X_OK) {
        stat = XcaParseDescriptor(IPPV_RECORD_HANDLE_DESCRIPTOR_TAG,xcaHandle.ca_info,xcaHandle.ca_info_length,(void *)&recordHandleDesc);
	}
	if (stat == X_OK) {
		if (!memcmp (recordHandleDesc.ca_service_id, caServiceId, CA_SERVICE_ID_LEN)) {
			*isEqualId = XTRUE;
		}
	}

	XDEBUG_APIEXIT_2(0u, "Finished with status=%d, isEqualId = %d",stat, isEqualId);

	return stat;
}

/*-------------------------------------------
NDS_STATUS CA_PSC_GetSystemTime (CAPSC_DATE_TIME *system_time) -
return to CA the System time they need (in CA_PSC.h)
--------------------------------------------*/
NDS_STATUS CA_PSC_GetSystemTime (_out_ CAPSC_DATE_TIME *system_time){

	XDEBUG_DEFINE_FUNC(CA_PSC_GetSystemTime)

	XTIME current_time=XTIME_NULL;
	XSTATUS stat=X_OK;

	/*get time*/
	if (stat==X_OK){
		stat=X_ERROR;
		current_time.time=0;
		current_time.milli=0;
		stat=TDATE_GetCurrent (&current_time);
	}
	if (stat==X_OK)
		stat=XcaXtimeToCaTime (&current_time,system_time);
	if (stat!=X_OK)
		stat=X_ERROR;

	XDEBUG_HIGH_REPORT_1(0u, "finished. stat= %d.",stat);

	return ((NDS_STATUS)stat);
}

/*============================================================================*/
PKGFUNC void XCA_MessageHandler (_in_ XMSG *msg) {

	XDEBUG_DEFINE_FUNC(XCA_MessageHandler)


	XINIT_STATE 		pState;

       XDEBUG_APIENTER_1(0u, "Message type = %d", msg->XTYPE);
	XINIT_GetState(&pState);

	if (msg->XTYPE == E_PSC_NOTIFY_INTERNAL_CA) { /* MULTI CLIENT */

		XDEBUG_HIGH_REPORT_2(0u, "Received CA event, event id = %x payload handle=%x \n",msg->CA_MSG_ID,msg->CA_MSG_PAYLOAD);

		switch (msg->CA_MSG_ID - XCA_MSG_ID_BASE) {

			case CA_EV_CA_MODULE_CONFIG:
				XcaHandleMsgModuleConfig(msg);
				break;

			case CA_EV_CARD_STATUS:
				XcaHandleMsgCardStatus(msg);
				break;

			case CA_EV_CA_EVENT_STATUS:
				XcaHandleMsgEventStatus(msg);
				break;

			
			case CA_EV_CARD_SLOT_UPDATE:
				XcaHandleMsgSlotUpdate(msg);
				break;

		   /* MSCQ625100-USB initializations fails on PPV channel*/
		   
			case CA_EV_NUMBER_OF_PURCHASE_OPTIONS:
#ifdef XTVSER_RECALC_EXPIRY
				XDEBUG_HIGH_REPORT_0(0u, "Received Purchase Options");
				if((pState == E_XINIT_STATE_PVR_MODE)||(pState == E_XINIT_STATE_INITIALIZED))
#else
				if(pState == E_XINIT_STATE_PVR_MODE)		
#endif
				{
					XCA_HandleNumberOfPO(msg);
				}
				break;
					
			case CA_EV_PURCHASE_OPTION_DATA:
#ifdef XTVSER_RECALC_EXPIRY
				if((pState == E_XINIT_STATE_PVR_MODE)||(pState == E_XINIT_STATE_INITIALIZED))
#else
				if(pState == E_XINIT_STATE_PVR_MODE)
#endif
				{
					XCA_HandlePurchaseOptionData(msg);
				}
				break;
					
			case CA_EV_PURCHASE_PACKET_DATA :
#ifdef XTVSER_RECALC_EXPIRY
				if((pState == E_XINIT_STATE_PVR_MODE)||(pState == E_XINIT_STATE_INITIALIZED))
#else
				if(pState == E_XINIT_STATE_PVR_MODE)
#endif
				{
		        	XCA_HandleProcessedPurchasePacketArrived(msg);
				}
		        break;
					
			default:
				break;
		} /* <-- end of switch */
    } /* <-- end of if */

	XDEBUG_APIEXIT_0(0u, "Finished");

	return;
}


/**************************** Private functions ***********************/

/*----------------------------------------------------------------------
Get the data about the event ca status if relevant for PSC
------------------------------------------------------------------------*/
/*we still need to decide what to do with the data.*/
PRVFUNC XSTATUS XcaHandleMsgEventStatus (_in_ XMSG *msg) {

	XDEBUG_DEFINE_FUNC(XcaHandleMsgEventStatus)


	XDEBUG_HIGH_REPORT_0(0u, "Received event status message\n");


	return X_OK;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS XcaHandleMsgCardStatus (_in_ XMSG *msg)
/*
  Description: Handle card status message.
     This message is sent by the verifier when the-
	 CA card status has changed.

  Returns    : None.
  Paremeters : msg - verifier message.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XcaHandleMsgCardStatus)

	XSTATUS stat = X_OK;
	XUCHAR msgPayload[CA_MAX_PAYLOAD_SIZE]; /* holds the verifier payload */
	XLONG msgLen = CA_MAX_PAYLOAD_SIZE;     /* holds the payload size */
	CAPSC_CARD_STATUS_DESCRIPTOR cardStatusDescriptor;

#if !defined(XTVSER_FEATURE_IS_PAIRED_CHECK)

	isCACardPresent = XTRUE; /* STUB whether there is a card present in the STB */

	XDEBUG_WARNING_0(0u, "!!!!!!!!!!! WARNING! Working without SMART CARD !!!!!!!!!!!!!\n");
#else /* XTVSER_FEATURE_IS_PAIRED_CHECK */

	XDEBUG_HIGH_REPORT_0(0u, "PSC_XCA: Received card status message\n");

	/* get the verifier msg payload: */
	stat = XcaGetCaPayload(msg, msgPayload, &msgLen);

	/* parse the payload to get the CAPSC_CARD_STATUS_DESCRIPTOR: */
	if (stat == X_OK)
		stat = XcaParseDescriptor(CARD_STATUS_DESCRIPTOR_TAG, msgPayload, msgLen, &cardStatusDescriptor);

	/* update the isCACardPresent global variable: */
	if (stat == X_OK)
		if (cardStatusDescriptor.card_type == VIEWING_CARD) {
			/* If the card status is removed or failed, flag as Card Not Present. */
			if (cardStatusDescriptor.card_status == CARD_REMOVED ||
				cardStatusDescriptor.card_status == CARD_FAILURE)
				isCACardPresent = XFALSE;
			else
				isCACardPresent = XTRUE;

		}

	XcaPrintCaPayload (msgLen, msgPayload);
#endif /* XTVSER_FEATURE_IS_PAIRED_CHECK */
	XDEBUG_HIGH_REPORT_1(0u, "isCACardPresent: %s\n",
		isCACardPresent == XFALSE ? "XFALSE" : "XTRUE");

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS XcaHandleMsgModuleConfig (_in_ XMSG *msg)
/*
  Description: Handle module config message.
     This message is sent by the verifier when the-
	 CA module configuration has changed.

  Returns    : None.
  Paremeters : msg - verifier message.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XcaHandleMsgModuleConfig)

	XSTATUS stat = X_OK;
	XUCHAR msgPayload[CA_MAX_PAYLOAD_SIZE]; /* holds the verifier payload */
	XLONG msgLen = CA_MAX_PAYLOAD_SIZE;     /* holds the payload size */
	CAPSC_EXTENDED_CONFIG_INFO_DESCRIPTOR extendedConfigInfoDescriptor;

#ifdef MYSKY_BIT_OFFSET
	/* local variable used in the old function body:
	NOTE - eventually the old function body (see below) will be removed. */
	XUCHAR region_data[REGION_BLOCK_SIZE];
	int num_blocks=0, block_length=0;
	NDS_STATUS nds_stat = NDS_OK;
#endif

	XDEBUG_HIGH_REPORT_0(0u, "PSC_XCA: Received module config message\n");

	/* get the verifier msg payload: */
	stat = XcaGetCaPayload(msg, msgPayload, &msgLen);

	/* parse the payload to get the CAPSC_EXTENDED_CONFIG_INFO_DESCRIPTOR: */
	if (stat == X_OK)
		stat = XcaParseDescriptor(EXTENDED_CONFIG_INFO_DESCRIPTOR_TAG, msgPayload, msgLen, &extendedConfigInfoDescriptor);

	/* update the isXTVEntitled global variable: */
	if (stat == X_OK)  {
	    /* the user is an XTV subscriber, if and only if bit 7 (the last bit)-
	       of extendedConfigInfoDescriptor.info_byte_1 is set to 1. */
		if (extendedConfigInfoDescriptor.info_byte_1 & (XUCHAR)0x80) {
			isXTVEntitled = XTRUE;
		} else {
#if !defined(XTVSER_FEATURE_IS_PAIRED_CHECK)

			/* KTAL: on STBS put CA allowed by default */
			isXTVEntitled = XTRUE; /* STUB whether the user is entitled to XTV functionality */
			XDEBUG_WARNING_0(0u, "!!!!!!!!!!! WARNING! Working without SMART CARD !!!!!!!!!!!!!\n");
#else /* XTVSER_FEATURE_IS_PAIRED_CHECK */
			isXTVEntitled = XFALSE;
#endif /* XTVSER_FEATURE_IS_PAIRED_CHECK */
		}
	}


#ifdef MYSKY_BIT_OFFSET
/* this is the old function body.
   use this body only if the new function body (above) didn't work. (stat != X_OK)
   NOTE - eventually the old function body will be removed. */
	XDEBUG_LOW_REPORT_1(0u, "MYSKY_BIT_OFFSET is defined as: %d\n", MYSKY_BIT_OFFSET);

	if (stat != X_OK) {
		/* preform the old function: */
		XDEBUG_EXTBEFORE_2(0u, "CaApi_ReadRegionBytes, action = %d, region_block = %d", 
			GET_NUMBER_AND_LENGTH_OF_REGION_BLOCKS, 0);
		nds_stat = CaApi_ReadRegionBytes(GET_NUMBER_AND_LENGTH_OF_REGION_BLOCKS, 0,
			&num_blocks, &block_length, region_data);
		XDEBUG_EXTAFTER_3(0u, "CaApi_ReadRegionBytes, status = %d, Blocks number = %d, Block length = %d", 
			nds_stat, num_blocks, block_length);

		if (nds_stat == NDS_OK)
		{
			XDEBUG_EXTBEFORE_2(0u, "CaApi_ReadRegionBytes, action = %d, region_block = %d", 
				GET_REGION_BLOCK_DATA, 0);
			nds_stat = CaApi_ReadRegionBytes(GET_REGION_BLOCK_DATA, 0, &num_blocks,
			    &block_length, region_data);
			XDEBUG_EXTAFTER_3(0u, "CaApi_ReadRegionBytes, status = %d, Blocks number = %d, Block length = %d", 
				nds_stat, num_blocks, block_length);
		}
		if (nds_stat == NDS_OK)
			isXTVEntitled = BITMAPSET(region_data, MYSKY_BIT_OFFSET) ? XTRUE : XFALSE;
		else
		{
#if !defined(XTVSER_FEATURE_IS_PAIRED_CHECK)
			/* KTAL: on STBS put CA allowed by default */
			isXTVEntitled = XTRUE; /* STUB whether the user is entitled to XTV functionality */
			XDEBUG_WARNING_0(0u, "!!!!!!!!!!! WARNING! Working without SMART CARD !!!!!!!!!!!!!\n");
#else /* XTVSER_FEATURE_IS_PAIRED_CHECK */
			isXTVEntitled = XFALSE;
#endif /* XTVSER_FEATURE_IS_PAIRED_CHECK */
		}

		if (nds_stat == CARD_ERROR)
		{
#if !defined(XTVSER_FEATURE_IS_PAIRED_CHECK)
			isCACardPresent = XTRUE; /* STUB whether there is a card present in the STB */
			XDEBUG_WARNING_0(0u, "!!!!!!!!!!! WARNING! Working without SMART CARD !!!!!!!!!!!!!\n");
#else /* XTVSER_FEATURE_IS_PAIRED_CHECK */
			isCACardPresent = XFALSE;
#endif /* XTVSER_FEATURE_IS_PAIRED_CHECK */
		}
	}
/* end of the old function body */
#endif /* <-- end of #ifdef XCA_CONFIG_XTVBIT_VIA_REGION_BITS  */
#ifdef XTVSER_FEATURE_BDL
      /*Parse the system configuration tag to get the ca system id*/
	stat = XcaParseDescriptor(SYSTEM_CONFIG_DESCRIPTOR_TAG, msgPayload, msgLen, (void *)&xca_system_id);
	if(stat == X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Got the the CA system ID = %d \n",xca_system_id);	  	
	}
#endif

	XcaPrintCaPayload (msgLen, msgPayload);
	XDEBUG_HIGH_REPORT_1(0u, "isXTVEntitled: %s\n", isXTVEntitled == XFALSE ? "XFALSE" : "XTRUE");

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS XcaHandleMsgSlotUpdate (_in_ XMSG *msg)
/*
  Description: Handle slot update message.
  Returns    : None.
  Paremeters : msg - verifier message.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XcaHandleMsgSlotUpdate)

	XSTATUS stat = X_OK;   /* function return status */

	XDEBUG_HIGH_REPORT_0(0u, "PSC_XCA: Received slot update message\n");

	stat = XcaSendPPVUpdateMsg();

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS XcaSendPPVUpdateMsg (void)
/*
  Description: Send PPV update message to the PSC.
  Returns    : XSTATUS_OK on success, other code on error.
  Paremeters : None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XcaSendUpdateMsg)

	XSTATUS stat;   /* function return status */
	XMSG	msgSend; /* message to send to ppv manager */

	stat = X_OK;

	XDEBUG_HIGH_REPORT_0(0u, "PSC_XCA: sending PPV update message.");

	msgSend.XCLASS = PSC_MSG_CLASS;
	msgSend.XTYPE = E_PSC_NOTIFY_INTERNAL_XCA_PPV_UPDATE;
	stat = XTV_SendMessage(&msgSend);

    return  stat;
}

/*---------------------------------
Convert xtime to ca time
------------------------------------*/
PRVFUNC XSTATUS XcaXtimeToCaTime (_in_ XTIME *xtime, _out_ CAPSC_DATE_TIME *system_time){

	XDEBUG_DEFINE_FUNC(XcaXtimeToCaTime)

	TDATE_GREGORIAN gtime;
	XSTATUS stat=X_OK;

	if (stat==X_OK){
		stat=TDATE_ToGregorian(*xtime,&gtime);
	}

	if (stat==X_OK){
		system_time->year=gtime.year;
        system_time->month=gtime.month-1;
        system_time->day=gtime.day;
		system_time->hours=gtime.hours;
		system_time->minutes=gtime.mins;
		system_time->seconds=gtime.secs;
	}
	return stat;
}
/*------------------------------
convert ca time to xtime
-----------------------------------*/
PRVFUNC XSTATUS XcaCaTimeToXtime (_in_ XUCHAR *system_time, _out_ XTIME *xtime){

	XDEBUG_DEFINE_FUNC(XcaCaTimeToXtime)

	TDATE_GREGORIAN gtime;
	XSTATUS stat=X_OK;
	XUCHAR offset=0;
	int i = 0;
	XBOOL valid_system_time = XTRUE;
	XTIME null_time = XTIME_NULL;

	/* size of CA time is: 12 chars */
	XDEBUG_ASSERT ( sizeof(CAPSC_DATE_TIME) >= 12 );
	valid_system_time = XTRUE;

	/* if CA time (from verifier) == 0xFFFF we should return null time */
	if (valid_system_time){
		valid_system_time = XFALSE;
		for (i = 0; i < sizeof(CAPSC_DATE_TIME); i++) {

			if ( system_time[i] != 0xFF ) {
				valid_system_time = XTRUE;
				break;
			}
		}
	}
	/* if CA time (from verifier) == 0x0000 we should return null time */
	if (valid_system_time){
		valid_system_time = XFALSE;
		for (i = 0; i < sizeof(CAPSC_DATE_TIME); i++) {

			if ( system_time[i] != 0x00 ) {
				valid_system_time = XTRUE;
				break;
			}
		}
	}


	if (valid_system_time) {
		XDEBUG_HIGH_REPORT_0(0u, "translating dates.");
		if (stat == X_OK){
			gtime.year=(XUSHORT)XcaTranslate2Num(system_time+offset,2);
			offset+=2;
	        gtime.month=(XUCHAR)XcaTranslate2Num(system_time+offset,2)+1;
			offset+=2;
	        gtime.day=(XUCHAR)XcaTranslate2Num(system_time+offset,2);
			offset+=2;
			gtime.hours=(XUCHAR)XcaTranslate2Num(system_time+offset,2);
			offset+=2;
			gtime.mins=(XUCHAR)XcaTranslate2Num(system_time+offset,2);
			offset+=2;
			gtime.secs=(XUCHAR)XcaTranslate2Num(system_time+offset,2);
			gtime.milli=0;
		}
	    if (stat == X_OK){
					/* valid Gregorian date:
						if (year < 1970 || year > LAST_SUPPORTED_YEAR
							|| month < 1 || month > 12
							|| day < 1 || day > 31) ==> ERROR */

			stat = TDATE_FromGregorian(&gtime,xtime);
		}
	} else { /* not valid sys_time */
		XDEBUG_HIGH_REPORT_0(0u, "not valid system time (all is 0xFF or 0x00).");
		(*xtime) = null_time;
		/* it's not an error ??? */
	}
	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS XCA_GetEventInfo (_in_ XCA_HANDLE_TYPE xcaHandle, _out_ XCA_INFO *xcaInfo)
{
	XDEBUG_DEFINE_FUNC(XCA_GetEventInfo)

	XSTATUS stat; /* function return status */
	XUCHAR caData [CA_MAX_PAYLOAD_SIZE]; /* data received from verifier */
    XLONG caLen;    /* length of data received from verifier */
    CAPSC_IPPV_SLOT_DESCRIPTOR ippvSlotDesc;  /* descriptor matching data */
    XTIME pscExpirationDate;  /* expiration date in PSC format */
	CAPSC_MONITOR caMonitorHandle;    /* Handle to verifier inforamtion */

	XDEBUG_APIENTER_0(0u, "started");

	stat = X_OK;
	caLen = 0;

	/* Obtaing information from verifier */
	caMonitorHandle.ca_info_length = xcaHandle.ca_info_length;
	caMonitorHandle.ca_info = xcaHandle.ca_info;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	if (stat == X_OK) 
	{
		XDEBUG_EXTBEFORE_0(0u, "CA_PSC_GetServiceStatus");
        stat = CA_PSC_GetServiceStatus (&caMonitorHandle,(int *)&caLen,(char *)caData);
		XDEBUG_EXTAFTER_1(0u, "CA_PSC_GetServiceStatus, status = %d", stat);

        /*  !!!! WORKARUOND for verifier bug.  */
        if  (stat == X_OK) {
            caLen = caData[1];
		}
    }
#endif
    XDEBUG_HIGH_REPORT_1(0u, "returned stat= %d.",stat);
    if (stat == X_OK) {
        XDEBUG_HIGH_REPORT_0(0u, "ca service data:");
        XcaPrintCaPayload(caLen,caData+2);
    }
    if (stat==X_OK) {
		stat=XcaParseDescriptor(IPPV_SLOT_DESCRIPTOR_TAG,caData,caLen,(void *)&ippvSlotDesc);
	}
	/* Fill xca information struct */
    if (stat==X_OK) {
		stat = XCA_IsEqualServiceId (xcaHandle, ippvSlotDesc.ca_service_id, &(xcaInfo->isValid));
	}
    if (stat == X_OK) {
		stat=XcaCaTimeToXtime(ippvSlotDesc.expiration_date,&pscExpirationDate);
	}

    if (stat==X_OK) {
        if (ippvSlotDesc.viewed) {
			xcaInfo->isViewed = XTRUE;
		} else {
			xcaInfo->isViewed = XFALSE;
        }
		xcaInfo->expirationTime = pscExpirationDate;
        if (ippvSlotDesc.cancelled) {
			xcaInfo->isCancelled = XTRUE;
		} else {
			xcaInfo->isCancelled = XFALSE;
        }
    }

	XDEBUG_APIEXIT_5(0u, "expiration time= %d, viewed= %d, cancelled= %d, valid= %d, stat= 0x%x.",
		xcaInfo->expirationTime.time, xcaInfo->isViewed, xcaInfo->isCancelled, xcaInfo->isValid, stat);

    return stat;
}

/*-----------------------------------
 Print message payload
 *------------------------------------*/
PRVFUNC void XcaPrintCaPayload (_in_ XLONG length, _in_ XUCHAR *payload) {
	XDEBUG_DEFINE_FUNC(XcaPrintCaPayload)

	int i = 0;
	char output_buffer[200]; /* buffer for printouts */
	int buffer_count = 0; /* count on allocated buffer length */

    XDEBUG_HIGH_REPORT_1(0u, "messages length= %d.",length);
	memset (output_buffer, 0, sizeof (output_buffer));
    if (length>0){
        XDEBUG_HIGH_REPORT_0(0u, "message payload:");
	}
	/* put payload into buffer and flush it in one piece to avoid debug library prefixes */
    for (i=0;i<(length);i++) {
        sprintf (output_buffer + buffer_count, "%2x_", payload[i]);
		buffer_count += 3;
		/* if buffer overruns - flush it */
		if (buffer_count >= (sizeof (output_buffer) - 4)) {
			XDEBUG_HIGH_REPORT_1(0u, "%s\n", output_buffer);
			memset (output_buffer, 0, sizeof (output_buffer));
			buffer_count = 0;
		}
	}
	XDEBUG_HIGH_REPORT_1(0u, "%s\n", output_buffer);

    return;
}
/*---------------------------------
Get the CA message payload.
-----------------------------------*/
PRVFUNC XSTATUS XcaGetCaPayload(_in_ XMSG *msg, _out_ XUCHAR *msg_payload,
								_in_out_ XLONG *msg_payload_len) {
	XDEBUG_DEFINE_FUNC(XcaGetCaPayload)

	NDS_STATUS verifier_stat = NDS_OK;
	int actual_msg_len = 0;

	if (verifier_stat == NDS_OK)
	{
		XDEBUG_EXTBEFORE_2(0u, "CaApi_GetCaEventPayloadLength, event_id = %d, payload_handle = 0x%x",
			msg->CA_MSG_ID,msg->CA_MSG_PAYLOAD);
		verifier_stat = CaApi_GetCaEventPayloadLength(msg->CA_MSG_ID,msg->CA_MSG_PAYLOAD,
											&actual_msg_len);
		XDEBUG_EXTAFTER_2(0u, "CaApi_GetCaEventPayloadLength, status = %d, message length = %d", 
			verifier_stat, actual_msg_len);
	}

	/* if the message length is to long */
	if ( ! XDEBUG_CHECK_ABORT( actual_msg_len >= 0 && actual_msg_len <= CA_MAX_PAYLOAD_SIZE &&
							  (actual_msg_len <= (*msg_payload_len)) )){
		return X_ERROR;
	}


	if (verifier_stat == NDS_OK)
	{
		XDEBUG_EXTBEFORE_3(0u, "CaApi_GetCaEventPayload, event_id = %d, payload_handle = 0x%x, buf_size = %d",
			msg->CA_MSG_ID,msg->CA_MSG_PAYLOAD, (int)(*msg_payload_len));
		verifier_stat = CaApi_GetCaEventPayload(msg->CA_MSG_ID,msg->CA_MSG_PAYLOAD,
						(int)(*msg_payload_len), &actual_msg_len,(unsigned char *)msg_payload);
		XDEBUG_EXTAFTER_2(0u, "CaApi_GetCaEventPayload, status = %d, message length = %d", 
			verifier_stat, actual_msg_len);
	}



	if ( verifier_stat == NDS_OK ){
		XcaPrintCaPayload(actual_msg_len, msg_payload);
		*msg_payload_len = actual_msg_len;
		return X_OK;

	} else { /* verifer_stat is NOT OK */
		*msg_payload_len = 0;
		return XCA_VerifierStat2Xstatus(verifier_stat);
	}
}

/*---------------------------------
Translate chars to number
-----------------------------------*/
PRVFUNC XULONG XcaTranslate2Num (_in_ XUCHAR *arr, _in_ XULONG length)
{
	XDEBUG_DEFINE_FUNC(XcaTranslate2Num)

	XULONG ret_value = 0;
    XULONG i;

    for  ( i=0; i < length; i++ )
         ret_value = (ret_value * 256) + (XULONG)(arr[i]);
    return ret_value;
}
/*---------------------------------
Translate number to char array
-----------------------------------*/
PRVFUNC void XcaTranslate2Char (_in_ XULONG in, _out_ XUCHAR *out, _in_ XULONG length)
{
	XDEBUG_DEFINE_FUNC(XcaTranslate2Char)

	XLONG i;

    for  ( i=(length-1); i >=0; i-- ) {
        out[i]=(XUCHAR)(in%256);
        in=in/256;
    }
    return;
}
/*------------------------------
Create program type descriptor from xcon and program type
	return the real size of the descriptor that was written in the char * buff
-----------------------------------*/
PRVFUNC XSTATUS XcaBuildProgramTypeDescriptor (_in_ XCONNECTION xcon, _in_ E_CAPSC_PROGRAM_TYPE program_type, _out_ XUCHAR *program_type_descriptor, _out_ int *prog_type_desc_size)
{
	XDEBUG_DEFINE_FUNC(XcaBuildProgramTypeDescriptor)

	program_type_descriptor[DESCRIPTOR_TAG_INDEX] = CAPSC_PROGRAM_TYPE_DESC_TAG;
    program_type_descriptor[DESCRIPTOR_LENGTH_INDEX] = 5;
    XcaTranslate2Char(xcon,program_type_descriptor+2 ,4);
    program_type_descriptor[6] = program_type;
    XDEBUG_HIGH_REPORT_2(0u, "finished xcon= %d, length= %d, descriptor:",xcon,program_type_descriptor[DESCRIPTOR_LENGTH_INDEX]);
    XDEBUG_LOW_REPORT_2(0u, "finished xcon= %d, length= %d, descriptor:",xcon,program_type_descriptor[DESCRIPTOR_LENGTH_INDEX]);
    XcaPrintCaPayload((XLONG)(program_type_descriptor[DESCRIPTOR_LENGTH_INDEX])+2,program_type_descriptor);

	*prog_type_desc_size = program_type_descriptor[DESCRIPTOR_LENGTH_INDEX]+2;

	return X_OK;
}

/*------------------------------
Create record status descriptor from record status
	return the real size of the descriptor that was written in the char * buff
-----------------------------------*/
PRVFUNC XSTATUS XcaBuildRecordStatusDescriptor (_in_ E_CAPSC_RECORD_STATUS rec_status, _out_ XUCHAR *record_status_descriptor, _out_ int *rec_status_desc_size)
{
	XDEBUG_DEFINE_FUNC(XcaBuildRecordStatusDescriptor)

	record_status_descriptor[DESCRIPTOR_TAG_INDEX] = CAPSC_RECORD_STATUS_DESC_TAG;
	record_status_descriptor[DESCRIPTOR_LENGTH_INDEX] = 1;
	record_status_descriptor[2] = rec_status;

	XDEBUG_LOW_REPORT_1(0u, "finished length= %d, descriptor:",record_status_descriptor[DESCRIPTOR_LENGTH_INDEX]);
	XcaPrintCaPayload((XLONG)(record_status_descriptor[DESCRIPTOR_LENGTH_INDEX])+2,record_status_descriptor);

	*rec_status_desc_size = record_status_descriptor[DESCRIPTOR_LENGTH_INDEX]+2;

    return X_OK;
}

/*---------------------------------
Create app_id descriptor
-----------------------------------*/
PRVFUNC XSTATUS  XCA_BuildAppIdDesc (_out_ XUCHAR  *app_id_descriptor)
{
	XDEBUG_DEFINE_FUNC(XCA_BuildAppIdDesc)
	XULONG app_id = XTVSER_CA_APP_ID;
	XULONG prov_id = XTVSER_CA_PROVIDER_ID;

	app_id_descriptor[DESCRIPTOR_TAG_INDEX] = APP_ID_DESCRIPTOR_TAG;
    app_id_descriptor[DESCRIPTOR_LENGTH_INDEX] = 8;

    XcaTranslate2Char(app_id, app_id_descriptor+2 ,4); /* XULONG = 4 chars */
	XcaTranslate2Char(prov_id ,app_id_descriptor+6 ,4); /* XULONG = 4 chars */

    /*  if we want default app_id we use this: 0xFF */
    /*      memset (app_id_descriptor+2, 0xFF, 8); */

    XDEBUG_HIGH_REPORT_1(0u, "finished length= %d, descriptor:",app_id_descriptor[DESCRIPTOR_LENGTH_INDEX]);
    XcaPrintCaPayload((XLONG)(app_id_descriptor[DESCRIPTOR_LENGTH_INDEX])+2,app_id_descriptor);
    return X_OK;
}

/*---------------------------------
Create data source descriptor from xcon
-----------------------------------*/
PRVFUNC XSTATUS  XCA_BuildDataSourceDescriptor (_in_ XCONNECTION xcon, _out_ XUCHAR *data_source_descriptor)
{
	XDEBUG_DEFINE_FUNC(XCA_BuildDataSourceDescriptor)

	data_source_descriptor[DESCRIPTOR_TAG_INDEX] = DATA_SOURCE_DESCRIPTOR_TAG;
    data_source_descriptor[DESCRIPTOR_LENGTH_INDEX] = 4;
    if (xcon != XCONNECTION_INVALID) {
		XcaTranslate2Char(xcon,data_source_descriptor+2 ,4);
	} else { /* invalid xconn so we put default = ff */
		memset (data_source_descriptor+2, 0xFF, 4);
		XDEBUG_HIGH_REPORT_0(0u, "did default data_source_descriptor");
	}
    XDEBUG_HIGH_REPORT_2(0u, "finished xcon= %d, length= %d, descriptor:",xcon,data_source_descriptor[DESCRIPTOR_LENGTH_INDEX]);
    XcaPrintCaPayload((XLONG)(data_source_descriptor[DESCRIPTOR_LENGTH_INDEX])+2,data_source_descriptor);
    return X_OK;
}

/*---------------------------------
Create service ref descriptor from service reference
-----------------------------------*/
PRVFUNC XSTATUS  XCA_BuildServiceIdentifierDescriptor (_in_ XSERVICE_REF *serv_ref, _out_ XUCHAR *service_identifier_descriptor)
{
	XDEBUG_DEFINE_FUNC(XCA_BuildServiceIdentifierDescriptor)

	service_identifier_descriptor[DESCRIPTOR_TAG_INDEX] = SERVICE_IDENTIFIER_DESCRIPTOR_TAG;
    service_identifier_descriptor[DESCRIPTOR_LENGTH_INDEX] = 16;
    if (serv_ref != NULL) {
		XcaTranslate2Char (serv_ref -> service_id, service_identifier_descriptor+2,2);
		XcaTranslate2Char (serv_ref -> transport_id, service_identifier_descriptor+4,2);
		XcaTranslate2Char (serv_ref -> network_id, service_identifier_descriptor+6,2);
		memset (service_identifier_descriptor+8, 0, 10);

		XDEBUG_HIGH_REPORT_3(0u, "service_ref=[0x%x,0x%x,0x%x]",
			serv_ref -> service_id,serv_ref -> transport_id,serv_ref -> network_id);

	} else { /* no serv_ref - so we put default = ff */
		memset (service_identifier_descriptor+2, 0xFF, 16);
		XDEBUG_HIGH_REPORT_0(0u, "did default service_identifier_descriptor");
	}

	XDEBUG_HIGH_REPORT_1(0u, "finished, length= %d, descriptor:", service_identifier_descriptor[DESCRIPTOR_LENGTH_INDEX]);
    XcaPrintCaPayload((XLONG)(service_identifier_descriptor[DESCRIPTOR_LENGTH_INDEX])+2,service_identifier_descriptor);
    return X_OK;
}

/*---------------------------------
Create stream ref descriptor from stream reference
-----------------------------------*/
PRVFUNC XSTATUS XCA_BuildStreamReferenceDescriptor (_in_ XSTREAM_REF *stream_ref,
                                                    _out_ XUCHAR *stream_reference_descriptor)
{
	XDEBUG_DEFINE_FUNC(XCA_BuildStreamReferenceDescriptor)

	stream_reference_descriptor[DESCRIPTOR_TAG_INDEX] =  STREAM_REFERENCE_DESCRIPTOR_TAG;
    stream_reference_descriptor[DESCRIPTOR_LENGTH_INDEX] = 8;
    if(stream_ref != NULL){
		XcaTranslate2Char (stream_ref->stream_number, stream_reference_descriptor+2,4);
		XcaTranslate2Char (stream_ref->stream_type, stream_reference_descriptor+6,4);
		if ( stream_ref->stream_number == 0xFF )
			memset (stream_reference_descriptor+2, 0xFF, 4);
		if ( stream_ref->stream_type   == 0xFF )
			memset (stream_reference_descriptor+6, 0xFF, 4);

		XDEBUG_HIGH_REPORT_2(0u, "stream_ref= [0x%x,0x%x]",
               stream_ref->stream_number,stream_ref->stream_type);

    }else { /* no stream_ref - so we put default = ff */
		memset (stream_reference_descriptor+2, 0xFF, 8);
		XDEBUG_HIGH_REPORT_0(0u, "did default stream_reference_descriptor");
    }
    XDEBUG_HIGH_REPORT_1(0u, "finished, length= %d, descriptor:", stream_reference_descriptor[DESCRIPTOR_LENGTH_INDEX]);
    XcaPrintCaPayload((XLONG)(stream_reference_descriptor[DESCRIPTOR_LENGTH_INDEX])+2,stream_reference_descriptor);
    return X_OK;
}


/*---------------------------------
Create fecm key descriptor from fecm key
-----------------------------------*/
/* mean time no need - we give NULL to verifier */
/*
PRVFUNC XSTATUS XCA_BuildFecmKeyDescriptor (XUSHORT fecm_key, XUCHAR *fecm_key_descriptor)
{
	XDEBUG_DEFINE_FUNC(XCA_BuildFecmKeyDescriptor)

	fecm_key_descriptor[DESCRIPTOR_TAG_INDEX] = FECM_KEY_DESCRIPTOR_TAG;
    fecm_key_descriptor[DESCRIPTOR_LENGTH_INDEX] = 4;
	XcaTranslate2Char ( fecm_key, fecm_key_descriptor+2,2 );
	XDEBUG_HIGH_REPORT_2(0u, "finished fecm key= 0x%x, length= %d, descriptor:",
               fecm_key,fecm_key_descriptor[DESCRIPTOR_LENGTH_INDEX]);
    XcaPrintCaPayload((XLONG)(fecm_key_descriptor[DESCRIPTOR_LENGTH_INDEX])+2,fecm_key_descriptor);
    return X_OK;
}
*/
/*---------------------------------
Create purchase info descriptor from parameters
-----------------------------------*/
PRVFUNC XSTATUS XCA_BuildPurchaseInfoDescriptor (_in_ XUCHAR action, _in_ XUCHAR option_num, _in_ XULONG request_tag, _out_ XUCHAR *purchase_info_descriptor)
{
	XDEBUG_DEFINE_FUNC(XCA_BuildPurchaseInfoDescriptor)

	purchase_info_descriptor[DESCRIPTOR_TAG_INDEX] = PURCHASE_INFO_DESCRIPTOR_TAG;
    purchase_info_descriptor[DESCRIPTOR_LENGTH_INDEX] = 8;
    purchase_info_descriptor[2] = action;
    purchase_info_descriptor[3] = option_num;

    purchase_info_descriptor[4] = 0; /* payment_method - no payment*/
    purchase_info_descriptor[5] = 0; /* Reporting synopsis information is Off */

    XcaTranslate2Char(request_tag,purchase_info_descriptor+6 ,4); /* XULONG = 4 chars */

    XDEBUG_HIGH_REPORT_2(0u, "finished action= %d, length= %d, descriptor:",
               action,purchase_info_descriptor[DESCRIPTOR_LENGTH_INDEX]);
    XcaPrintCaPayload((XLONG)(purchase_info_descriptor[DESCRIPTOR_LENGTH_INDEX])+2,purchase_info_descriptor);
    return X_OK;
}

/*------------------------------
Obtain a parsed descriptor from ca data.
-----------------------------------*/
/* The parsing code was taken from the EPG with minor changes */
PRVFUNC XSTATUS XcaParseDescriptor(_in_ XUCHAR desc_tag, _in_ XUCHAR *data, _in_ XLONG data_len, _out_ void *parsed_desc) {
	XDEBUG_DEFINE_FUNC(XcaParseDescriptor)
	XSTATUS stat = X_OK;

	XLONG data_offset = 0;
	XLONG desc_offset = 0;
	XULONG purchase_packet_descriptor_length = 0; /* should be 4 bytes - for handeling long descriptors = extended descriptor , it should be for all descriptors that could be longer than 256 bytes */

	while ((data_offset<data_len) && (data[data_offset]!=desc_tag)) {
		data_offset++;
#if 1
		/* mean time NO support for LONG descriptor (if the descriptor_length == 0) then the next 4 bytes are the descriptor length (int) */
		data_offset += ((XLONG)(data[data_offset])+1);
#else
		/* support for long descriptors = extended descriptor (NOT DEBUGGED) */
		if (data[data_offset] != 0)
		{
			data_offset += ((XLONG)(data[data_offset])+1);
		}
		else
		{
			data_offset += XcaTranslate2Num((XUCHAR *)&(data[data_offset+1]) , 4) + 1 + 4;
						/* we take the next 4 bytes into account as an int.
							then we skip to the next tag , the new length + 1 (for the zero length regular tag)
								+ 4 (the 4 bytes of the extended length) .*/
		}
#endif
	}
	if (data_offset>=data_len)
	{
		stat = E_XCA_DESC_NOT_FOUND;
	} 
	else 
	{
		desc_offset=data_offset;
        switch ( desc_tag )
          {
			  
#ifdef XTVSER_FEATURE_BDL

		case SYSTEM_CONFIG_DESCRIPTOR_TAG:
		
			desc_offset+= 2;
			
			*(XUSHORT *)parsed_desc =  ((data[desc_offset] <<  8)  |  data[desc_offset+1] ) ;
			   
		  break;
		  
#endif
		    case IPPV_SLOT_DESCRIPTOR_TAG :
                    XDEBUG_HIGH_REPORT_0(0u, "IPPV_SLOT_DESCRIPTOR_TAG:\n");
                XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
                ((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->descriptor_tag = IPPV_SLOT_DESCRIPTOR_TAG;
                desc_offset++;
                ((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->descriptor_length = data[desc_offset];
                desc_offset++;
                memcpy (((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->ca_service_id, data + desc_offset, 4);
                JUMP_AND_CHECK((4));
                memcpy (((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->cost, data + desc_offset, 4);
                JUMP_AND_CHECK((4));
                memcpy (&((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->entitlement_type, data + desc_offset, 1);
                JUMP_AND_CHECK((1));
                memcpy (&((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->payment_method, data + desc_offset, 1);
                JUMP_AND_CHECK((1));
                memcpy (((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->account_slot_id, data + desc_offset, 2);
                JUMP_AND_CHECK((2));
                memcpy (((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->expiration_date, data + desc_offset, 12);
                JUMP_AND_CHECK((12));
                memcpy (((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->purchase_date, data + desc_offset, 12);
                JUMP_AND_CHECK((12));
                memcpy (((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->cancellation_date, data + desc_offset, 12);
                JUMP_AND_CHECK((12));
                ((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->viewed = data[desc_offset];
                JUMP_AND_CHECK((1));
                ((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->cancelled = data[desc_offset];
                JUMP_AND_CHECK((1));
                ((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->reported = data[desc_offset];
                JUMP_AND_CHECK((1));
                ((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->analog_taping = data[desc_offset];
                JUMP_AND_CHECK((1));
                ((CAPSC_IPPV_SLOT_DESCRIPTOR *)parsed_desc)->digital_taping = data[desc_offset];
                break;

			case CARD_SLOT_UPDATE_DESCRIPTOR_TAG :
                    XDEBUG_HIGH_REPORT_0(0u, "CARD_SLOT_UPDATE_DESCRIPTOR_TAG:\n");
                XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
                ((CAPSC_CARD_SLOT_UPDATE_DESCRIPTOR *)parsed_desc)->descriptor_tag = CARD_SLOT_UPDATE_DESCRIPTOR_TAG;
                desc_offset++;
                ((CAPSC_CARD_SLOT_UPDATE_DESCRIPTOR *)parsed_desc)->descriptor_length = data[desc_offset];
                desc_offset++;
                ((CAPSC_CARD_SLOT_UPDATE_DESCRIPTOR *)parsed_desc)->slot_type = data[desc_offset];
                JUMP_AND_CHECK((1));
                memcpy (((CAPSC_CARD_SLOT_UPDATE_DESCRIPTOR *)parsed_desc)->slot_number, data + desc_offset, 2);
                break;

			case IPPV_RECORD_HANDLE_DESCRIPTOR_TAG :
                    XDEBUG_HIGH_REPORT_0(0u, "IPPV_RECORD_HANDLE_DESCRIPTOR_TAG:\n");
                XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
                ((CAPSC_IPPV_RECORD_HANDLE_DESCRIPTOR *)parsed_desc)->descriptor_tag = IPPV_RECORD_HANDLE_DESCRIPTOR_TAG;
                desc_offset++;
                ((CAPSC_IPPV_RECORD_HANDLE_DESCRIPTOR *)parsed_desc)->descriptor_length = data[desc_offset];
                desc_offset++;
                memcpy (((CAPSC_IPPV_RECORD_HANDLE_DESCRIPTOR *)parsed_desc)->slot_number, data + desc_offset, 2);
                JUMP_AND_CHECK((2));
                memcpy (((CAPSC_IPPV_RECORD_HANDLE_DESCRIPTOR *)parsed_desc)->ca_service_id, data + desc_offset, 4);
                break;

			case NUM_PURCHASE_OPTIONS_DESCRIPTOR_TAG:
                {
					XDEBUG_HIGH_REPORT_0(0u, "NUM_PURCHASE_OPTIONS_DESCRIPTOR_TAG:\n");
					XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
					memset (parsed_desc, 0, sizeof (CAPSC_NUMBER_OF_PURCHASE_OPTIONS_DESCRIPTOR));

					((CAPSC_NUMBER_OF_PURCHASE_OPTIONS_DESCRIPTOR *)parsed_desc)->descriptor_tag = NUM_PURCHASE_OPTIONS_DESCRIPTOR_TAG;
					desc_offset++;
					((CAPSC_NUMBER_OF_PURCHASE_OPTIONS_DESCRIPTOR *)parsed_desc)->descriptor_length = data[desc_offset];
					desc_offset++;
					((CAPSC_NUMBER_OF_PURCHASE_OPTIONS_DESCRIPTOR *)parsed_desc)->ca_module_status = data[desc_offset];
					JUMP_AND_CHECK ((1));
					((CAPSC_NUMBER_OF_PURCHASE_OPTIONS_DESCRIPTOR *)parsed_desc)->purchase_problem_byte_0 = data[desc_offset];
					JUMP_AND_CHECK ((1));
					((CAPSC_NUMBER_OF_PURCHASE_OPTIONS_DESCRIPTOR *)parsed_desc)->number_of_options = data[desc_offset];

					XDEBUG_HIGH_REPORT_1(0u, "NUMBER_OF_PURCHASE_OPTIONS: %d", ((CAPSC_NUMBER_OF_PURCHASE_OPTIONS_DESCRIPTOR *)parsed_desc)->number_of_options );
                }
                break;

            case PURCHASE_OPTION_NUMBER_DESCRIPTOR_TAG:
                {
					XDEBUG_HIGH_REPORT_0(0u, "PURCHASE_OPTION_NUMBER_DESCRIPTOR_TAG:\n");
					XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
					memset (parsed_desc, 0, sizeof (CAPSC_PURCHASE_OPTION_NUMBER_DESCRIPTOR));

					((CAPSC_PURCHASE_OPTION_NUMBER_DESCRIPTOR *) parsed_desc)->descriptor_tag = PURCHASE_OPTION_NUMBER_DESCRIPTOR_TAG;
					desc_offset++;
					((CAPSC_PURCHASE_OPTION_NUMBER_DESCRIPTOR *) parsed_desc)->descriptor_length = data[desc_offset];
					desc_offset++;
					((CAPSC_PURCHASE_OPTION_NUMBER_DESCRIPTOR *) parsed_desc)->purchase_option_number = data[desc_offset];

					XDEBUG_HIGH_REPORT_1(0u, "PURCHASE_OPTION_NUMBER: %d", ((CAPSC_PURCHASE_OPTION_NUMBER_DESCRIPTOR *) parsed_desc)->purchase_option_number );
                }
                break;

            case PURCHASE_OPTION_DATA_DESCRIPTOR_TAG:
                {
					XDEBUG_HIGH_REPORT_0(0u, "PURCHASE_OPTION_DATA_DESCRIPTOR_TAG:\n");
					XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
					memset (parsed_desc, 0, sizeof (CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR));

					((CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR *) parsed_desc)->descriptor_tag = PURCHASE_OPTION_DATA_DESCRIPTOR_TAG;
					desc_offset++;
					((CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR *) parsed_desc)->descriptor_length = data[desc_offset];
					desc_offset++;
					((CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR *) parsed_desc)->entitlement_type = data[desc_offset];
					JUMP_AND_CHECK ((1));

					memcpy ( ((CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR *) parsed_desc)->available_payment_methods, data+desc_offset, 2);
					JUMP_AND_CHECK ((2));
					memcpy ( ((CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR *) parsed_desc)->expiration_date, data+desc_offset, 12);
					JUMP_AND_CHECK ((12));
					memcpy ( ((CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR *) parsed_desc)->ca_service_id, data+desc_offset, 4);
					JUMP_AND_CHECK ((4));
					memcpy ( ((CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR *) parsed_desc)->account_slot_id, data+desc_offset, 2);

					XDEBUG_HIGH_REPORT_3(0u, "PURCHASE_OPTION_DATA: entitlement_type: %d, expiration_date: 0x%x, ca_service_id: 0x%x",
						((CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR *) parsed_desc)->entitlement_type,
						((CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR *) parsed_desc)->expiration_date[0],
						((CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR *) parsed_desc)->ca_service_id	);
                }
                break;

            case PURCHASE_PROBLEMS_DESCRIPTOR_TAG:
                {
					XDEBUG_HIGH_REPORT_0(0u, "PURCHASE_PROBLEMS_DESCRIPTOR_TAG:\n");
					XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
					memset (parsed_desc, 0, sizeof (CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR));

					((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->descriptor_tag = PURCHASE_PROBLEMS_DESCRIPTOR_TAG;
					desc_offset++;
					((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->descriptor_length = data[desc_offset];
					desc_offset++;
					((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->ca_module_status = data[desc_offset];
					JUMP_AND_CHECK ((1));
					((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->ca_status = data[desc_offset];

					XDEBUG_HIGH_REPORT_2(0u, "PURCHASE_PROBLEMS: ca_module_status: 0x%05x, ca_status: 0x%05x",
						((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->ca_module_status ,
						((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->ca_status  );
					JUMP_AND_CHECK ((1));

					((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_purchase_problem_bytes = data[desc_offset];

					XDEBUG_HIGH_REPORT_1(0u,  "\t number_of_purchase_problem_bytes: %d", ((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_purchase_problem_bytes );

					if ( (((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_purchase_problem_bytes > 0) &&
							(((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_purchase_problem_bytes < 20 /*old was: 15*/ ) ) {

						JUMP_AND_CHECK ((1));
						memcpy (
							((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->purchase_problem_byte,
							data+desc_offset,
							((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_purchase_problem_bytes ) ;
					}

					/*** the old way: 

					JUMP_AND_CHECK ((  ((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_purchase_problem_bytes  ));

					((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_limit_ids = data[desc_offset];

                    XDEBUG_HIGH_REPORT_1(0u, "\t number_of_limit_ids: %d", ((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_limit_ids );

                    if ( (((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_limit_ids > 0) &&
							(((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_limit_ids < 4) ) {

						JUMP_AND_CHECK ((1));
						memcpy (
							((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->limit_id,
							data+desc_offset,
							((CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR *) parsed_desc)->number_of_limit_ids ) ;
					}
					***/
                }
                break;
			case PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR_TAG:
				{
					XDEBUG_HIGH_REPORT_0(0u, "PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR_TAG:\n");
					XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
					memset (parsed_desc, 0, sizeof (CAPSC_PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR));

					((CAPSC_PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR *) parsed_desc)->descriptor_tag = PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR_TAG;
					desc_offset++;
					((CAPSC_PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR *) parsed_desc)->descriptor_length = data[desc_offset];
					desc_offset++;
					memcpy ( ((CAPSC_PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR *) parsed_desc)->purchase_action_request_tag, data+desc_offset, 4);

					XDEBUG_HIGH_REPORT_1(0u, "PURCHASE_ACTION_REQUEST_ID: purchase_action_request_tag: %-4s",
						((CAPSC_PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR *) parsed_desc)->purchase_action_request_tag );
				}
				break;

			case MAXIMUM_EXTENSION_DATE_DESCRIPTOR_TAG:
				{
					XDEBUG_HIGH_REPORT_0(0u, "MAXIMUM_EXTENSION_DATE_DESCRIPTOR_TAG:\n");
					XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
					memset (parsed_desc, 0, sizeof (CAPSC_MAXIMUM_EXTENSION_DATE_DESCRIPTOR));

					((CAPSC_MAXIMUM_EXTENSION_DATE_DESCRIPTOR *) parsed_desc)->descriptor_tag = MAXIMUM_EXTENSION_DATE_DESCRIPTOR_TAG;
					desc_offset++;
					((CAPSC_MAXIMUM_EXTENSION_DATE_DESCRIPTOR *) parsed_desc)->descriptor_length = data[desc_offset];
					desc_offset++;
					memcpy ( ((CAPSC_MAXIMUM_EXTENSION_DATE_DESCRIPTOR *) parsed_desc)->maximum_extension_date, data+desc_offset, 12);

					XDEBUG_HIGH_REPORT_1(0u, "MAXIMUM_EXTENSION_DATE: maximum_extension_date: %-12s",
						((CAPSC_MAXIMUM_EXTENSION_DATE_DESCRIPTOR *) parsed_desc)->maximum_extension_date );
        		}
				break;

			case FINAL_EXPIRY_DATE_DESCRIPTOR_TAG:
				{
					XDEBUG_HIGH_REPORT_0(0u, "FINAL_EXPIRY_DATE_DESCRIPTOR_TAG:\n");
					XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
					memset (parsed_desc, 0, sizeof (CAPSC_FINAL_EXPIRY_DATE_DESCRIPTOR));

					((CAPSC_FINAL_EXPIRY_DATE_DESCRIPTOR *) parsed_desc)->descriptor_tag = FINAL_EXPIRY_DATE_DESCRIPTOR_TAG;
					desc_offset++;
					((CAPSC_FINAL_EXPIRY_DATE_DESCRIPTOR *) parsed_desc)->descriptor_length = data[desc_offset];
					desc_offset++;
					memcpy ( ((CAPSC_FINAL_EXPIRY_DATE_DESCRIPTOR *) parsed_desc)->final_expiry_date, data+desc_offset, 12);

					XDEBUG_HIGH_REPORT_1(0u, "FINAL_EXPIRY_DATE: final_expiry_date: %-12s",
						((CAPSC_FINAL_EXPIRY_DATE_DESCRIPTOR *) parsed_desc)->final_expiry_date );
				}
				break;

			case RENT_OPTION_DATA_DESCRIPTOR_TAG:
				{
					XDEBUG_HIGH_REPORT_0(0u, "RENT_OPTION_DATA_DESCRIPTOR_TAG:\n");
					XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
					memset (parsed_desc, 0, sizeof (CAPSC_RENT_OPTION_DATA_DESCRIPTOR));

					((CAPSC_RENT_OPTION_DATA_DESCRIPTOR *) parsed_desc)->descriptor_tag = RENT_OPTION_DATA_DESCRIPTOR_TAG;
					desc_offset++;
					((CAPSC_RENT_OPTION_DATA_DESCRIPTOR *) parsed_desc)->descriptor_length = data[desc_offset];
					desc_offset++;
					memcpy ( ((CAPSC_RENT_OPTION_DATA_DESCRIPTOR *) parsed_desc)->rent_duration, data+desc_offset, 4);

					XDEBUG_HIGH_REPORT_1(0u, "RENT_OPTION_DATA_DESCRIPTOR: rent_duration: %-4s",
						((CAPSC_RENT_OPTION_DATA_DESCRIPTOR *) parsed_desc)->rent_duration );
				}
				break;

			case PURCHASE_PACKET_DESCRIPTOR_TAG:
					/* for the pre save proceessed packet */
					XDEBUG_HIGH_REPORT_0(0u, "PURCHASE_PACKET_DESCRIPTOR_TAG:\n");
					XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
					memset (parsed_desc, 0, sizeof (CAPSC_PURCHASE_PACKET_DESCRIPTOR));

					((CAPSC_PURCHASE_PACKET_DESCRIPTOR *) parsed_desc)->descriptor_tag = PURCHASE_PACKET_DESCRIPTOR_TAG;
					desc_offset++;
					((CAPSC_PURCHASE_PACKET_DESCRIPTOR *) parsed_desc)->descriptor_length = data[desc_offset];
					purchase_packet_descriptor_length = data[desc_offset];
					desc_offset++;

					/* mean time support for LONG descriptor (the descriptor_length == 0) and the next 4 bytes are the descriptor length (int)
						ONLY for this descripor. [it should be done for all those that could be long] */
					if ( purchase_packet_descriptor_length == 0 ) {
						purchase_packet_descriptor_length = XcaTranslate2Num((XUCHAR *)&(data[desc_offset]) , 4);
						/* TBD: maybe we should define in the struct CAPSC_PURCHASE_PACKET_DESCRIPTOR
							that the variable descriptor_length would be unsigned int, and then store the length */

						/* we do NOT use this macro : JUMP_AND_CHECK ((4));
										because it will trigger the ASSERT */
						desc_offset += 4 ;
						if ( desc_offset-data_offset-1 > purchase_packet_descriptor_length ) {
							XDEBUG_ASSERT_ZERO (("\t TOO SHORT descriptor! \n"));
                            stat = X_ERROR;
							break;
						}
					}

					XDEBUG_ASSERT ( purchase_packet_descriptor_length <= MW_MAX_PURCHASE_DATA_SIZE );
					if ( purchase_packet_descriptor_length > MW_MAX_PURCHASE_DATA_SIZE ){
						purchase_packet_descriptor_length = MW_MAX_PURCHASE_DATA_SIZE;
					}
					memcpy ( ((CAPSC_PURCHASE_PACKET_DESCRIPTOR *) parsed_desc)->purchase_packet_data, data+desc_offset,
						 (size_t)purchase_packet_descriptor_length );

				break;

			case ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR_TAG: /* mean time - NO need!! */
				/* has info about OPPV, multi-part, etc.  Just for diretTV ? */
				XDEBUG_ASSERT_ZERO("ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR_TAG - not implemented!");

				XDEBUG_HIGH_REPORT_0(0u, "ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR_TAG:\n");
				XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);
				memset (parsed_desc, 0, sizeof (CAPSC_ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR));

				((CAPSC_ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR *) parsed_desc)->descriptor_tag = ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR_TAG;
				desc_offset++;
				((CAPSC_ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR *) parsed_desc)->descriptor_length = data[desc_offset];
				desc_offset++;
				memcpy ( ((CAPSC_ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR *) parsed_desc)->additional_entitlement_info_data, data+desc_offset, 20);

			break;

		    case CARD_STATUS_DESCRIPTOR_TAG:
				/* print debug comments: */
				XDEBUG_HIGH_REPORT_0(0u, "CARD_STATUS_DESCRIPTOR_TAG:\n");
                XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);

				/* parse and copy the descriptor data into the given structure: */
				((CAPSC_CARD_STATUS_DESCRIPTOR *)parsed_desc)->descriptor_tag = CARD_STATUS_DESCRIPTOR_TAG;
				desc_offset++;
				((CAPSC_CARD_STATUS_DESCRIPTOR *)parsed_desc)->descriptor_length = data[desc_offset];
				desc_offset++;
				((CAPSC_CARD_STATUS_DESCRIPTOR *)parsed_desc)->card_type = data[desc_offset];
				desc_offset++;
				((CAPSC_CARD_STATUS_DESCRIPTOR *)parsed_desc)->card_status = data[desc_offset];
				break;

			case EXTENDED_CONFIG_INFO_DESCRIPTOR_TAG:
				/* print debug comments: */
				XDEBUG_HIGH_REPORT_0(0u, "EXTENDED_CONFIG_INFO_DESCRIPTOR_TAG:\n");
				XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);

				/* parse and copy the descriptor data into the given structure: */
				((CAPSC_EXTENDED_CONFIG_INFO_DESCRIPTOR *)parsed_desc)->descriptor_tag = EXTENDED_CONFIG_INFO_DESCRIPTOR_TAG;
				desc_offset++;
				((CAPSC_EXTENDED_CONFIG_INFO_DESCRIPTOR *)parsed_desc)->descriptor_length = data[desc_offset];
				desc_offset++;
				((CAPSC_EXTENDED_CONFIG_INFO_DESCRIPTOR *)parsed_desc)->info_byte_1 = data[desc_offset];
				break;

			case VIEWING_CARD_CONFIG_DESCRIPTOR_TAG:
				/* print debug comments: */
				XDEBUG_HIGH_REPORT_0(0u, "VIEWING_CARD_CONFIG_DESCRIPTOR_TAG:\n");
				XcaPrintCaPayload(data[desc_offset+1]+2,data+desc_offset);

				/* parse and copy the descriptor data into the given structure: */
				((CAPSC_VIEWING_CARD_CONFIG_DESCRIPTOR *)parsed_desc)->descriptor_tag = VIEWING_CARD_CONFIG_DESCRIPTOR_TAG;
				desc_offset++;
				((CAPSC_VIEWING_CARD_CONFIG_DESCRIPTOR *)parsed_desc)->descriptor_length = data[desc_offset];
				desc_offset++;
                memcpy (((CAPSC_VIEWING_CARD_CONFIG_DESCRIPTOR *)parsed_desc)->card_id, data + desc_offset, 4);
                JUMP_AND_CHECK((4));
                memcpy (((CAPSC_VIEWING_CARD_CONFIG_DESCRIPTOR *)parsed_desc)->subscriber_id, data + desc_offset, 4);
                JUMP_AND_CHECK((4));
                ((CAPSC_VIEWING_CARD_CONFIG_DESCRIPTOR *)parsed_desc)->paired = data[desc_offset];
                JUMP_AND_CHECK((1));
                ((CAPSC_VIEWING_CARD_CONFIG_DESCRIPTOR *)parsed_desc)->card_id_check_digit = data[desc_offset];
                JUMP_AND_CHECK((1));
                ((CAPSC_VIEWING_CARD_CONFIG_DESCRIPTOR *)parsed_desc)->card_authorized = data[desc_offset];
				break;
#ifdef XTVSER_RECALC_EXPIRY
            case ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR_TAG:
                /* print debug comments: */
                XDEBUG_HIGH_REPORT_0(0u, "ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR_TAG:\n");
                XcaPrintCaPayload((XLONG)(data[desc_offset+1])+2,data+desc_offset);

                /* parse and copy the descriptor data into the given structure*/
                ((CAPSC_ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *)parsed_desc)->descriptor_tag = ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR_TAG;
                 desc_offset++;
                ((CAPSC_ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *) parsed_desc)->descriptor_length = data[desc_offset];
                 desc_offset++;
                ((CAPSC_ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *) parsed_desc)->entitlement_location = data[desc_offset];
                 desc_offset++;
                 memcpy (((CAPSC_ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *)parsed_desc)->entitlement_slot_number,data + desc_offset, 2);
                 JUMP_AND_CHECK((2));
                 memcpy ( ((CAPSC_ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *) parsed_desc)->entitlement_expiry_date, data+desc_offset, 12);
                 XDEBUG_HIGH_REPORT_1(0u, "ENITLEMENT_EXPIRY_DATE: entitlement_expiry_date: %-12s",
						((CAPSC_ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *) parsed_desc)->entitlement_expiry_date );
                
                break;
#endif				
            default:
                    XDEBUG_ASSERT_ZERO("UNKNOWN DESCRIPTOR_TAG! \n");
					stat = X_ERROR;
                    break;
          } /* <-- end of switch */
	} /* <-- end of if */
	return stat;
}

/*============================================================================*/
PUBFUNC XSTATUS XCA_GetNumOfPO(_in_ unsigned char * pPurchase_data,
								_in_ XULONG request_tag)
{
	XDEBUG_DEFINE_FUNC(XCA_GetNumOfPO)

	XSTATUS stat = X_OK;
	XUCHAR action = GET_NUMBER_OF_PURCHASE_OPTIONS;
	XUCHAR option_num = 0xff;	/* if no value - we put this invalid value */

	XDEBUG_APIENTER_2(0u, "request_tag= %d, pPurchase_data= 0x%x.", request_tag, pPurchase_data);

	if( ! XDEBUG_CHECK_ABORT( pPurchase_data != NULL && request_tag != XCA_PURCHASE_REQUEST_TAG_UNDEF ) ) {
		return XSTATUS_PARAM_ERROR;
	}

	stat = XCA_GenerateRequest (request_tag, action, option_num, pPurchase_data);

	if (stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
		/* it's OK - a action was sent to verifier and the call back function will be called*/
	}else{ /* don't need manually to call the "call back" function with empty values
			we will return a ERROR value and the caller will act accordingly !*/
			/* stat = XCA_PURCHASE_ResponseNumOfPO ( request_tag , XCA_PURCHASE_NUM_OF_PO_UNDEF ); */
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;
}

/*============================================================================*/
PUBFUNC XSTATUS XCA_GetPObyIndex(_in_ unsigned char * pPurchase_data,
									_in_ XSHORT idx,
									_in_ XULONG request_tag)
{
	XDEBUG_DEFINE_FUNC(XCA_GetPObyIndex)

	XSTATUS stat = X_OK;
	XUCHAR action = GET_PURCHASE_OPTION_DATA;
	XUCHAR option_num = (XUCHAR) idx;

	XDEBUG_APIENTER_3(0u, "request_tag= %d, index = %d, pPurchase_data= 0x%x.", request_tag, idx, pPurchase_data);

	if( ! XDEBUG_CHECK_ABORT( pPurchase_data != NULL
						&& idx != XCA_PURCHASE_INDEX_UNDEF
						&& idx >= 0  /* positive value */
						&& idx < 256 /* max you can put in unsigned char */
						&& request_tag != XCA_PURCHASE_REQUEST_TAG_UNDEF )	) {
		return XSTATUS_PARAM_ERROR;
	}

	stat = XCA_GenerateRequest (request_tag, action, option_num, pPurchase_data);

	if (stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
		/* it's OK - a action was sent to verifier and the call back function will be called*/
	}else{ /* don't need manually to call the "call back" function with empty values
			we will return a ERROR value and the caller will act accordingly !*/
			/* stat = XCA_PURCHASE_ResponsePOData( request_tag , NULL ); */
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;
}
/*============================================================================*/
PUBFUNC XSTATUS XCA_ProcessPurchaseData(_in_ unsigned char * pPurchase_data,
											_in_ XULONG request_tag)
{
	XDEBUG_DEFINE_FUNC(XCA_ProcessPurchaseData)

	XSTATUS stat = X_OK;
	XUCHAR action = PREPARE_TO_SAVE;
	XUCHAR option_num = 0xff;		/* if no value - we put this invalid value */

	XDEBUG_APIENTER_2(0u, "request_tag= %d, pPurchase_data= 0x%x.", request_tag, pPurchase_data);

	if( ! XDEBUG_CHECK_ABORT( pPurchase_data != NULL && request_tag != XCA_PURCHASE_REQUEST_TAG_UNDEF ) ) {
		return XSTATUS_PARAM_ERROR;
	}

	stat = XCA_GenerateRequest (request_tag, action, option_num, pPurchase_data);

	if (stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
		/* it's OK - a action was sent to verifier and the call back function will be called*/
	}else{ /* don't need manually to call the "call back" function with empty values
			we will return a ERROR value and the caller will act accordingly !*/
			/* stat = XCA_PURCHASE_ResponsePurchaseDataProcessed ( request_tag, 0 , NULL ); */
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_HandleNumberOfPO (_in_ XMSG *msg)
/*!<
  \Description: begin the pre save process
  \Parameters:
  \Returns:
	  X_OK is succeeded, otherwise if an error has occured during allocation
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_HandleNumberOfPO)
	XSTATUS stat = X_OK;
	XUCHAR msg_payload[CA_MAX_PAYLOAD_SIZE];
	XLONG msg_payload_len = CA_MAX_PAYLOAD_SIZE;
	XULONG request_tag = XCA_PURCHASE_REQUEST_TAG_UNDEF;
	int num_of_po = XCA_PURCHASE_NUM_OF_PO_UNDEF;

    XDEBUG_HIGH_REPORT_0(0u, "Received Number of PO message.");

	stat = XcaGetCaPayload(msg,msg_payload,&msg_payload_len);

    if (stat==X_OK) {
        stat = XCA_GetRequestTagFromMsg (msg_payload,msg_payload_len,&request_tag);
    }
    if (stat==X_OK) {
        stat = XCA_GetNumOfPOsFromMsg (msg_payload,msg_payload_len,&num_of_po);
    }

    XDEBUG_HIGH_REPORT_1(0u, "num_of_po= %d.", num_of_po);

	if (stat == X_OK) {
		stat = XCA_PURCHASE_ResponseNumOfPO (request_tag,num_of_po);
	} else { /* we should always give an answer */
		stat = XCA_PURCHASE_ResponseNumOfPO (request_tag,XCA_PURCHASE_NUM_OF_PO_UNDEF);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_HandlePurchaseOptionData (_in_ XMSG *msg)
/*!<
  \Description: begin the pre save process
  \Parameters:
  \Returns:
	  X_OK is succeeded, otherwise if an error has occured during allocation
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_HandlePurchaseOptionData)
	XSTATUS stat = X_OK;
	XTIME null_time = XTIME_NULL;
	XUCHAR msg_payload[CA_MAX_PAYLOAD_SIZE];
	XLONG msg_payload_len = CA_MAX_PAYLOAD_SIZE;
	XBOOL has_problems = XFALSE;
	XULONG request_tag = XCA_PURCHASE_REQUEST_TAG_UNDEF;
#ifdef XTVSER_RECALC_EXPIRY
    XTIME med_from_entitlement_descriptor = XTIME_NULL;
#endif
	XCA_PURCHASE_PO_DATA po_data;

	/* init to null */
	memset ( &po_data , 0 , sizeof(po_data) );

	po_data.PO_index = XCA_PURCHASE_INDEX_UNDEF;
	po_data.is_valid = XFALSE;
	po_data.FED = null_time;
	po_data.EED = null_time;
	po_data.MED = null_time;
	po_data.is_authorized = XFALSE;
	po_data.is_re_purchasable = XFALSE;
	po_data.entitlement_type = ENTITLEMENT_TYPE_NOT_AVAILABLE;
	po_data.rent_duration = 0;
	/* po_data.CA_service_id; */

    XDEBUG_HIGH_REPORT_0(0u, "Received Purchase Option Data message.");

    stat = XcaGetCaPayload(msg,msg_payload,&msg_payload_len);

    if (stat==X_OK) {
        stat = XCA_GetRequestTagFromMsg (msg_payload,msg_payload_len,&request_tag);
    }

    /* build the PO_data */

	/* let's try to get the PO index before checking for problems */

	if (stat == X_OK){
		stat = XCA_GetPOindexFromMsg (msg_payload,msg_payload_len,&(po_data.PO_index));
	}

    /* check for problems: */
    if (stat == X_OK) {
		stat = XCA_GetPOproblemsFromMsg ( msg_payload, msg_payload_len,
							&has_problems, &(po_data.is_authorized), &(po_data.is_re_purchasable) );
	}

	if (stat == X_OK && has_problems){
		stat = X_ERROR;
	}


    if (stat == X_OK && ! has_problems){
		stat = XCA_GetPOdataFromMsg ( msg_payload,msg_payload_len,
								(int *) &(po_data.entitlement_type), &(po_data.EED),(unsigned char *) &(po_data.CA_service_id) );
    }

	if (stat == X_OK && ! has_problems) {
        stat = XCA_GetMEDFromMsg (msg_payload,msg_payload_len,&(po_data.MED));
        if ( stat == E_XCA_DESC_NOT_FOUND || TDATE_Compare(po_data.MED, null_time) == 0 ){
        	/* if we didn't get the MED descriptor or we got zeroes,
				it's legal and we take the EED instead. */
        	po_data.MED = po_data.EED;
			stat = X_OK;
		}
    }

    if (stat == X_OK && ! has_problems) {
        stat = XCA_GetFEDFromMsg (msg_payload,msg_payload_len,&(po_data.FED));
		if (stat == E_XCA_DESC_NOT_FOUND || TDATE_Compare(po_data.MED, null_time) == 0 ){
			/* if we didn't get the FED descriptor or we got zeroes,
				it's legal and we take the EED instead. */
			po_data.FED = po_data.EED; /* TBD: should we take the EED or default values ??? */
        	stat = X_OK;
		}
    }

	if (stat == X_OK && ! has_problems) {
		stat = XCA_GetRentOptionDataFromMsg(msg_payload,msg_payload_len,&(po_data.rent_duration));
		if (stat == E_XCA_DESC_NOT_FOUND){
			po_data.rent_duration = 0;
			stat = X_OK;
		}
	}

#ifdef XTVSER_RECALC_EXPIRY
    if(stat == X_OK && ! has_problems) {
        stat = XCA_GetMEDFromEntitlementDescriptor(msg_payload,msg_payload_len,&(med_from_entitlement_descriptor));
        if(stat  == E_XCA_DESC_NOT_FOUND){
            stat = X_OK;
        }else{
                /*Check the MED already retrieved from the message with the one entitlmenet descriptor returns.Store teh larger value*/
        	if(TDATE_Compare(med_from_entitlement_descriptor,po_data.MED) >= 0){
            	po_data.MED = med_from_entitlement_descriptor;
				XDEBUG_HIGH_REPORT_1(0u,"MED from x41 %-12d",med_from_entitlement_descriptor);
        	}
        }
    }
#endif

	if (stat == X_OK && ! has_problems){
		po_data.is_valid = XTRUE;
    } else {
		po_data.is_valid = XFALSE;
	}

	XDEBUG_HIGH_REPORT_9(0u, "PO_index:%-3d |FED:%-12d, %-12d |EED:%-12d, %-12d |MED:%-12d, %-12d  \
					|is_auth:%-1d |is_re_purchasable:%-1d |",
		po_data.PO_index,
		po_data.FED.time ,po_data.FED.milli,
		po_data.EED.time ,po_data.EED.milli,
        po_data.MED.time ,po_data.MED.milli,
		po_data.is_authorized,
		po_data.is_re_purchasable );

	XDEBUG_HIGH_REPORT_4(0u, "ent_type:%-2d |ca_srv_id:%-16s |rent_duration:%d |is_valid:%d |.",
		po_data.entitlement_type,
		po_data.CA_service_id,
		po_data.rent_duration,
		po_data.is_valid); /* the length of the ca_serv is 16 set by the precisious */


    if (stat==X_OK && ! has_problems) {
		stat = XCA_PURCHASE_ResponsePOData(request_tag,&po_data);
	} else { /* we should always give an answer */
		stat = XCA_PURCHASE_ResponsePOData (request_tag,&po_data); /* the po_data.is_valid will be false */
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_HandleProcessedPurchasePacketArrived (_in_ XMSG *msg)
/*!<
  \Description: begin the pre save process
  \Parameters:
  \Returns:
	  X_OK is succeeded, otherwise if an error has occured during allocation
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_HandleProcessedPurchasePacketArrived)
	XSTATUS stat = X_OK;
	XUCHAR msg_payload[CA_MAX_PAYLOAD_SIZE];
	XLONG msg_len;
	XULONG request_tag = XCA_PURCHASE_REQUEST_TAG_UNDEF;
	int purchase_data_len = MW_MAX_PURCHASE_DATA_SIZE;

	/*Making it static to reduce stack usage*/
	static unsigned char purchase_data[MW_MAX_PURCHASE_DATA_SIZE];

	memset ( purchase_data , 0 , MW_MAX_PURCHASE_DATA_SIZE);

    XDEBUG_HIGH_REPORT_0(0u, "Received Processed Purchase Packet message.");
    stat = XcaGetCaPayload(msg,msg_payload,&msg_len);

    if (stat==X_OK) {
        stat = XCA_GetRequestTagFromMsg (msg_payload, msg_len, &request_tag);
    }
    if (stat==X_OK) {
    	stat = XCA_GetProcessedPacketFromMsg (msg_payload, msg_len, purchase_data);
    }

    if (stat==X_OK) {
		stat = XCA_PURCHASE_ResponsePurchaseDataProcessed(request_tag, purchase_data_len, purchase_data);
	} else { /* we should always give an answer */
		stat = XCA_PURCHASE_ResponsePurchaseDataProcessed ( request_tag, 0 , NULL ); /* len = 0 is to tell an error or no data */
	}
	return stat;
}

/*------------------------------
Create the descriptors and call verifier request.
-----------------------------------*/
PRVFUNC XSTATUS XCA_GenerateRequest (_in_ XULONG request_tag, _in_ XUCHAR action, _in_ XUCHAR option_num, _in_ XUCHAR * fecm) {
	XDEBUG_DEFINE_FUNC(XCA_GenerateRequest)

	XSTATUS stat=X_OK;
	NDS_STATUS verifier_stat = NDS_OK;

    XUCHAR app_id_desc[sizeof(CAPSC_APP_ID_DESCRIPTOR)];
    XUCHAR data_source_desc[sizeof(CAPSC_DATA_SOURCE_DESCRIPTOR)];
    XUCHAR service_desc[sizeof(CAPSC_SERVICE_IDENTIFIER_DESCRIPTOR)];
    XUCHAR stream_ref_desc[sizeof(CAPSC_STREAM_REFERENCE_DESCRIPTOR)];
   /* mean time no need - we give NULL to verifier
   		XUCHAR fecm_key_desc[sizeof(CAPSC_FECM_KEY_DESCRIPTOR)]; */
    XUCHAR purchase_info_desc[sizeof(CAPSC_PURCHASE_INFO_DESCRIPTOR)];
   /* XUCHAR auxiliary_data;  - mean time no need */

    XDEBUG_HIGH_REPORT_4(0u,  "request_tag= %d, action =%d, option_num= %d, fecm= 0x%x.",
    				request_tag,action,option_num,fecm );

    if (stat==X_OK) {
        stat=XCA_BuildAppIdDesc(app_id_desc);
    }
    if (stat==X_OK) {
        stat=XCA_BuildDataSourceDescriptor(XCONNECTION_INVALID,data_source_desc);
    }
    if (stat==X_OK) {
        stat=XCA_BuildServiceIdentifierDescriptor(NULL,service_desc);
    }
    if (stat==X_OK) {
        stat=XCA_BuildStreamReferenceDescriptor(NULL,stream_ref_desc);
    }
    if (stat==X_OK) {
    	/* mean time no need - we give NULL to verifier */
        /* stat=XCA_BuildFecmKeyDescriptor(Connections[index].fecm_key,fecm_key_desc); */
    }
    if (stat==X_OK) {
        stat=XCA_BuildPurchaseInfoDescriptor(action,option_num,request_tag,purchase_info_desc);
    }

    if (stat==X_OK) 
	{
		XDEBUG_EXTBEFORE_0(0u, "CaApi_PurchaseAction");
        verifier_stat = CaApi_PurchaseAction(app_id_desc,data_source_desc,service_desc,stream_ref_desc,
									purchase_info_desc, NULL /*fecm_key_desc*/ ,fecm, NULL /*auxiliary_data*/ );
		XDEBUG_EXTAFTER_1(0u, "CaApi_PurchaseAction, status = %d",verifier_stat);
    }
    if ( stat == X_OK ) {
		if ( verifier_stat == NDS_OK ){
			return XSTATUS_ASYNCHRONOUS;
		} else { /* verifer_stat is NOT OK */
			return XCA_VerifierStat2Xstatus(verifier_stat);
		}
	} else { /* stat is NOT OK */
		return stat;
	}
}

/*------------------------------
convert verifier_stat to XSTATUS
-----------------------------------*/
PRVFUNC XSTATUS XCA_VerifierStat2Xstatus (_in_ NDS_STATUS verifier_stat) {
	XDEBUG_DEFINE_FUNC(XCA_VerifierStat2Xstatus)
	XSTATUS stat=X_OK;

	switch (verifier_stat){
		case NDS_OK:
			stat = X_OK; /* or maybe sometimes : XSTATUS_ASYNCHRONOUS ??? */
			break;

		case INVALID_PARAMETER:
			stat = XSTATUS_PARAM_ERROR;
			break;

		case CARD_ERROR:
		case ACTION_FAILED:
		case INVALID_PIN:
		case INVALID_USER_ID:
		case NO_OSD_MESSAGES:
		case UNKNOWN_HANDLE:
		case CALLBACK_NOT_ENABLED:
		case CALLBACK_MODULE_BUSY:
		case IPPV_MODULE_BUSY:
		case INFO_NOT_AVAILABLE:
		case WRONG_CARD_NEED_NEW:
		case WRONG_CARD_NEED_OLD:
		case CARD_NOT_CHAINABLE:
		case CARD_IN_TRANSITION:
		case INSUFFICIENT_MEMORY_AVAILABLE:
		case INVALID_MAIL_MESSAGE_NUMBER:
		case UNDELETABLE_EMAIL:
		case INVALID_LIMIT_ID:
		case INSUFFICIENT_BUFFER:
		case WRONG_CARD_ID:
		case WRONG_CUSTOMER_ID:
		case WRONG_LANGUAGE:
			stat = X_ERROR;
			break;

		default:
			XDEBUG_ASSERT_ZERO("unknown verifier status.");
			stat = X_ERROR;
			break;
	}

	return stat;
}
/*---------------------------------
Check if purchase_problem_byte_0 has problems
-----------------------------------*/
PRVFUNC XBOOL XCA_CheckCaModuleStatus_HasProblems (_in_ unsigned char ca_module_status){
	XDEBUG_DEFINE_FUNC(XCA_CheckCaModuleStatus_HasProblems)

	if	( BITSET (ca_module_status, 0) == 1	) {  /* Card Problem */
		  XDEBUG_ERROR_0(0u, "Found card problem!");
		return XTRUE;
	}else{
		XDEBUG_HIGH_REPORT_0(0u, "No card problem.");
		return XFALSE;
	}
}

/*------------------------------
Check if purchase_problem_byte_0 has problems
-----------------------------------*/
PRVFUNC XBOOL XCA_CheckPurchaseProblemByte0_HasProblems (_in_ unsigned char purchase_problem_byte_0){
	XDEBUG_DEFINE_FUNC(XCA_CheckPurchaseProblemByte0_HasProblems)

	if	( BITSET (purchase_problem_byte_0, 0) == 1			 /* Invalid Packet */
		  || BITSET (purchase_problem_byte_0, 1) == 1 		/* Card Not Authorized */
		  || BITSET (purchase_problem_byte_0, 2) == 1 ) {   /* Card Already Chained */
		  XDEBUG_ERROR_3(0u,  "Found byte_0 problems! InvalidPacket= 0x%x, CardNotAuthorized= 0x%x, CardAlreadyChained= 0x%x." ,
				BITSET (purchase_problem_byte_0, 0),
				BITSET (purchase_problem_byte_0, 1),
				BITSET (purchase_problem_byte_0, 2) );

		return XTRUE;
	}else{
		XDEBUG_HIGH_REPORT_0(0u, "No byte_0 problems.");
		return XFALSE;
	}
}

/*---------------------------------
Get the num of POs
-----------------------------------*/
PRVFUNC XSTATUS XCA_GetNumOfPOsFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len, _out_ int * numOfPOs) {
	XDEBUG_DEFINE_FUNC(XCA_GetNumOfPOsFromMsg)

    XSTATUS stat = X_OK;
    CAPSC_NUMBER_OF_PURCHASE_OPTIONS_DESCRIPTOR number_of_purchase_options_descriptor;

    (*numOfPOs) = XCA_PURCHASE_NUM_OF_PO_UNDEF;

    stat = XcaParseDescriptor(NUM_PURCHASE_OPTIONS_DESCRIPTOR_TAG,msg_payload,msg_len,&number_of_purchase_options_descriptor);

    /* make sure we have no problems */
    if ( stat == X_OK
    	 && ! XCA_CheckCaModuleStatus_HasProblems (number_of_purchase_options_descriptor.ca_module_status)   /* no "card problems" */
		 && ! XCA_CheckPurchaseProblemByte0_HasProblems (number_of_purchase_options_descriptor.purchase_problem_byte_0) /* no "byte_0 problems" */ ) {

        (*numOfPOs) = (int)(XcaTranslate2Num((XUCHAR *)&(number_of_purchase_options_descriptor.number_of_options),1));
        stat = X_OK;
		XDEBUG_HIGH_REPORT_0(0u, "its OK.");
    } else {
		(*numOfPOs) = XCA_PURCHASE_NUM_OF_PO_UNDEF;
		XDEBUG_ERROR_1(0u,  "problems, stat= 0x%x.",stat );
		if (stat == X_OK){
			stat = X_ERROR;
		} /* else leave the stat as it (it's some error state) */

    }
    XDEBUG_HIGH_REPORT_2(0u, "finished stat= 0x%x, num of PO= %d.",stat,* numOfPOs);
    return stat;
}
/*---------------------------------
Get the request_tag
-----------------------------------*/
PRVFUNC XSTATUS XCA_GetRequestTagFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len, _out_ XULONG * requestTag) {
	XDEBUG_DEFINE_FUNC(XCA_GetRequestTagFromMsg)

    XSTATUS stat = X_OK;
    CAPSC_PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR purchase_action_request_id_descriptor;

    (*requestTag) = XCA_PURCHASE_REQUEST_TAG_UNDEF;

    stat = XcaParseDescriptor(PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR_TAG,msg_payload,msg_len,&purchase_action_request_id_descriptor);
    if (stat == X_OK) {
        (*requestTag) = XcaTranslate2Num((XUCHAR *)&(purchase_action_request_id_descriptor.purchase_action_request_tag),4);
    }else{
		(*requestTag) = XCA_PURCHASE_REQUEST_TAG_UNDEF;
    }

    XDEBUG_HIGH_REPORT_2(0u, "finished stat= 0x%x, request tag= %d.",stat,*requestTag);
    return stat;
}

/*---------------------------------
Get PO index descriptor
-----------------------------------*/
PRVFUNC XSTATUS XCA_GetPOindexFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len, _out_ int * POindex) {
	XDEBUG_DEFINE_FUNC(XCA_GetPOindexFromMsg)

    XSTATUS stat = X_OK;
    CAPSC_PURCHASE_OPTION_NUMBER_DESCRIPTOR purchase_option_number_descriptor;

    (*POindex) = XCA_PURCHASE_INDEX_UNDEF;

    stat = XcaParseDescriptor(PURCHASE_OPTION_NUMBER_DESCRIPTOR_TAG,msg_payload,msg_len,&purchase_option_number_descriptor);

	if ( stat == X_OK ) {
        (*POindex) = (int)(XcaTranslate2Num((XUCHAR *)&(purchase_option_number_descriptor.purchase_option_number),1));
    } else {
		(*POindex) = XCA_PURCHASE_INDEX_UNDEF;
	}

    XDEBUG_HIGH_REPORT_2(0u, "finished stat= 0x%x, PO index= %d.",stat,* POindex);
    return stat;
}

/*---------------------------------
Get PO data descriptor
-----------------------------------*/
PRVFUNC XSTATUS XCA_GetPOdataFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len,
										_out_ int * entitelment_type,
										_out_ XTIME * expiration_date,
										_out_ unsigned char * ca_service_id) {
	XDEBUG_DEFINE_FUNC(XCA_GetPOdataFromMsg)

    XSTATUS stat = X_OK;
    CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR purchase_option_data_descriptor;
    XTIME null_time = XTIME_NULL;

    (* entitelment_type) = ENTITLEMENT_TYPE_NOT_AVAILABLE;
	(* expiration_date) = null_time;
	 memset ( ca_service_id , 0 , 4 );

    stat = XcaParseDescriptor(PURCHASE_OPTION_DATA_DESCRIPTOR_TAG,msg_payload,msg_len,&purchase_option_data_descriptor);

    if ( stat == X_OK ) {
        (* entitelment_type) = (int)(XcaTranslate2Num((XUCHAR *)&(purchase_option_data_descriptor.entitlement_type),1));
    	memcpy ( ca_service_id ,purchase_option_data_descriptor.ca_service_id, 4 );

		/* the date is valid only if we are PPV or XTV_RENT */
		if ( (* entitelment_type)== PPV
				|| (* entitelment_type) == XTV_RENT ){

			stat = XcaCaTimeToXtime(purchase_option_data_descriptor.expiration_date, expiration_date);
			if ( stat != X_OK ) {
				(* expiration_date) = null_time;
			}

		} else {
			/* null exp time */
			(* expiration_date) = null_time;
		}


	}
    XDEBUG_HIGH_REPORT_2(0u, "finished stat= 0x%x, ent type= %d.",stat,* entitelment_type);
    return stat;
}

/*---------------------------------
Get PO problems descriptor
-----------------------------------*/
PRVFUNC XSTATUS XCA_GetPOproblemsFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len,
										_out_ XBOOL * has_problems,
										_out_ XBOOL * is_authorized,
										_out_ XBOOL * is_re_purchasable ) {
	XDEBUG_DEFINE_FUNC(XCA_GetPOproblemsFromMsg)

    XSTATUS stat = X_OK;
    CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR purchase_problems_descriptor;
    (* has_problems) = XFALSE;
    (* is_authorized) = XFALSE;
    (* is_re_purchasable) = XFALSE;

    stat = XcaParseDescriptor(PURCHASE_PROBLEMS_DESCRIPTOR_TAG,msg_payload,msg_len,&purchase_problems_descriptor);

	(* has_problems) = XCA_CheckCaModuleStatus_HasProblems (purchase_problems_descriptor.ca_module_status) ? XTRUE : XFALSE; /* card problems */

	if ( stat == X_OK && purchase_problems_descriptor.number_of_purchase_problem_bytes > 0 ) {
		if ( (* has_problems) != XTRUE ) {
			(* has_problems) = XCA_CheckPurchaseProblemByte0_HasProblems(purchase_problems_descriptor.purchase_problem_byte[0]);
		}
	}

	/* we do NOT check black outs and more problems in the other bytes (1,2) */

	if ( stat == X_OK && !(* has_problems) ) { /* do not have problems */
		(* is_authorized) = BITSET (purchase_problems_descriptor.ca_status, 4) ? XTRUE : XFALSE; /* if bit 4 is on(1) its authrized */
		(* is_re_purchasable) = XCA_RE_PURCHASABLE_DEFAULT_VALUE;
		stat = X_OK;
	} else { /* HAS problems */
		(* is_authorized) = XFALSE;
		(* is_re_purchasable) = XFALSE;
		XDEBUG_ERROR_1(0u, "problems, stat= 0x%x.",stat);
		if (stat == X_OK){
			stat = X_ERROR;
		} /* else leave the stat as it (it's some error state) */
	}

    XDEBUG_HIGH_REPORT_2(0u, "finished stat= 0x%x, problems= 0x%x.",stat, (* has_problems) );
    return stat;
}

/*---------------------------------
Get MED descriptor
-----------------------------------*/
PRVFUNC XSTATUS XCA_GetMEDFromMsg( _in_ XUCHAR *msg_payload, _in_ XLONG msg_len,
										_out_ XTIME * med ) {

	XDEBUG_DEFINE_FUNC(XCA_GetMEDFromMsg)
    XSTATUS stat = X_OK;
    XTIME null_time = XTIME_NULL;
    CAPSC_MAXIMUM_EXTENSION_DATE_DESCRIPTOR maximum_extension_date_descriptor;

	(* med) = null_time;

	stat = XcaParseDescriptor(MAXIMUM_EXTENSION_DATE_DESCRIPTOR_TAG,msg_payload,msg_len,&maximum_extension_date_descriptor);

    if ( stat == X_OK ) {
		stat = XcaCaTimeToXtime( maximum_extension_date_descriptor.maximum_extension_date,med );
	}

	if ( stat != X_OK ) {
		(* med) = null_time;
	}

    XDEBUG_HIGH_REPORT_1(0u, "finished stat= 0x%x.",stat);
    return stat;
}
/*------------------------------
Get FED descriptor
-----------------------------------*/
PRVFUNC XSTATUS XCA_GetFEDFromMsg( _in_ XUCHAR *msg_payload, _in_ XLONG msg_len,
										_out_ XTIME * fed ) {

	XDEBUG_DEFINE_FUNC(XCA_GetFEDFromMsg)
    XSTATUS stat = X_OK;
    XTIME null_time = XTIME_NULL;
    CAPSC_FINAL_EXPIRY_DATE_DESCRIPTOR final_expiry_date_descriptor;

	(* fed) = null_time;

	stat = XcaParseDescriptor(FINAL_EXPIRY_DATE_DESCRIPTOR_TAG,msg_payload,msg_len,&final_expiry_date_descriptor);

    if ( stat == X_OK ) {
   		stat = XcaCaTimeToXtime( final_expiry_date_descriptor.final_expiry_date,fed );
   	}

	if ( stat != X_OK ) {
		(* fed) = null_time;
	}

    XDEBUG_HIGH_REPORT_1(0u, "finished stat= 0x%x.",stat);
    return stat;
}

#ifdef XTVSER_RECALC_EXPIRY
PRVFUNC XSTATUS XCA_GetMEDFromEntitlementDescriptor( _in_ XUCHAR *msg_payload, _in_ XLONG msg_len,
										_out_ XTIME * med ) {

	XDEBUG_DEFINE_FUNC(XCA_GetMEDFromEntitlementDescriptor)
    XSTATUS stat = X_OK;
    XTIME null_time = XTIME_NULL;
    CAPSC_ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR entitlement_specific_info_descriptor;

	(* med) = null_time;

	stat = XcaParseDescriptor(ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR_TAG ,msg_payload,msg_len,&entitlement_specific_info_descriptor);

    if(entitlement_specific_info_descriptor.entitlement_location != UNDEFINED_LOCATION){
        if ( stat == X_OK ) {
    		stat = XcaCaTimeToXtime( entitlement_specific_info_descriptor.entitlement_expiry_date, med );
    	}
    }
	if ( stat != X_OK ) {
		(* med) = null_time;
	}

    XDEBUG_HIGH_REPORT_1(0u, "finished stat= 0x%x.",stat);
    return stat;
}
#endif

/*---------------------------------
Get the request_tag
-----------------------------------*/
PRVFUNC XSTATUS XCA_GetRentOptionDataFromMsg(_in_ XUCHAR *msg_payload,_in_ XLONG msg_len, _out_ XULONG * rent_duration) {

	XDEBUG_DEFINE_FUNC(XCA_GetRentOptionDataFromMsg)

	XSTATUS stat = X_OK;
	CAPSC_RENT_OPTION_DATA_DESCRIPTOR rent_option_data_descriptor;

	(*rent_duration) = 0;

	stat = XcaParseDescriptor(RENT_OPTION_DATA_DESCRIPTOR_TAG,msg_payload,msg_len,&rent_option_data_descriptor);

	if (stat == X_OK) {
		(*rent_duration) = XcaTranslate2Num((XUCHAR *)&(rent_option_data_descriptor.rent_duration),4);
	}else{
		(*rent_duration) = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u, "finished stat= 0x%x, rent_duration= %d.",stat,*rent_duration);
	return stat;
}

/*------------------------------
Get Processed Packet
-----------------------------------*/

PRVFUNC XSTATUS XCA_GetProcessedPacketFromMsg( _in_ XUCHAR *msg_payload, _in_ XLONG msg_len,
											_out_ unsigned char * purchase_data ) {

	XDEBUG_DEFINE_FUNC(XCA_GetProcessedPacketFromMsg)
    XSTATUS stat = X_OK;
    CAPSC_PURCHASE_PACKET_DESCRIPTOR purchase_packet_descriptor;

	memset ( purchase_data , 0 , MW_MAX_PURCHASE_DATA_SIZE );

	stat = XcaParseDescriptor(PURCHASE_PACKET_DESCRIPTOR_TAG,msg_payload,msg_len,&purchase_packet_descriptor);

	if (stat == X_OK) {
		memcpy ( purchase_data ,purchase_packet_descriptor.purchase_packet_data, MW_MAX_PURCHASE_DATA_SIZE );
	}

	XDEBUG_HIGH_REPORT_1(0u, "finished stat= 0x%x.",stat);
    return stat;
}

#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
PUBFUNC XSTATUS XCA_GetPlayabilityCode(_out_ unsigned char* PlayabilityCode,
											_out_ XUSHORT *PlayabilityCodeLength)

{      XDEBUG_DEFINE_FUNC(XCA_GetPlayabilityCode);
        XSTATUS stat = X_OK;
	int temp = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH;

	 memset(PlayabilityCode, 0, NC_CA_REC_COMPATIBILITY_INFO_MAX_LENGTH);
        stat = X_NativeClient_CaDataExchange (NC_CA_REC_COMPATIBILITY_INFO_REQUEST_ID,NULL,0, PlayabilityCode, &temp);
        *PlayabilityCodeLength = (XUSHORT)temp;

        if(stat!= X_OK)
           stat = X_ERROR;
        return stat;

}



PUBFUNC XSTATUS XCA_CheckPlayabilityCode(_in_ unsigned char* PlayabilityCodeInput,
											 _out_ unsigned char* PlayabilityCodeOutput,
             								               _out_ XUSHORT *PlayabilityCodeLength)


{
    XDEBUG_DEFINE_FUNC(XCA_CheckPlayabilityCode);
    XSTATUS stat = X_OK;
	int temp = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH;

     memset(PlayabilityCodeOutput, 0, NC_CA_REC_COMPATIBILITY_INFO_MAX_LENGTH);
     stat =  X_NativeClient_CaDataExchange (NC_CA_REC_COMPATIBILITY_VALIDATION_REQUEST_ID, PlayabilityCodeInput,NC_CA_REC_COMPATIBILITY_INFO_MAX_LENGTH, PlayabilityCodeOutput, &temp);
	 *PlayabilityCodeLength = (XUSHORT)temp;

     if(stat!= X_OK)
           stat = X_ERROR;

     return stat;

}

#endif
