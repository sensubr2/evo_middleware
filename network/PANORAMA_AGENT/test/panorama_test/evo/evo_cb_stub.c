

#include "panmw.h"
#include "dcf.h"
#include "pan_params.h"
#include "pan_common.h"
#include "panmw_common.h"
#include "evo_pan.h"

#include "evo_cb_stub.h"

#include "corediag_client.h"
#include "corediag_params_api.h"
#include "corediag_internal.h"

#include <stdio.h>

static void EVO_STUB_Breakpoint(void);
static void EVO_STUB_Breakpoint(void)
{
}
#define MAX_PAN_CLIENTS 4

static int numOfRParams=0;
static int numOfWParams=0;
static PAN_PARAM allRParam[] = {
PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY,
PAN_PARAM_I_TUNER_i_SIGNAL_STRENGTH,
PAN_PARAM_U_TUNER_i_SIGNAL_STRENGTH_CENT,
PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY,
PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY_CENT,
PAN_PARAM_S_TUNER_i_SIGNAL_STATUS,
PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID,
PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID,
PAN_PARAM_S_TUNER_i_SIGNAL_FREQ_BAND,
PAN_PARAM_S_TUNER_i_SIGNAL_POLARIZATION,
PAN_PARAM_S_TUNER_i_SIGNAL_SERVICE_ID,
PAN_PARAM_S_STANDBY,
PAN_PARAM_S_STB_BOOT_LOADER_VERSION,
PAN_PARAM_S_STB_EPG_VERSION,
PAN_PARAM_S_PANEL_LED_i_NAME,
PAN_PARAM_S_PANEL_LED_i_STATE,
PAN_PARAM_S_HDMI_STATUS,
PAN_PARAM_S_HDMI_AUDIO_SETTING,
PAN_PARAM_S_HDMI_CURRENT_RESOLUTION,
PAN_PARAM_S_HDMI_SUPPORTED_RESOLUTIONS,
PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODES,
PAN_PARAM_B_HDMI_IS_SUPPORTED,
PAN_PARAM_S_HDMI_TV_VENDOR_ID,
PAN_PARAM_S_HDMI_TV_MODEL,
PAN_PARAM_S_HDCP_STATUS,
PAN_PARAM_U_HDD_i_READ_ERROR_COUNT,
PAN_PARAM_U_HDD_i_AVAILABLE_USER_QUOTA,
PAN_PARAM_U_HDD_i_USER_QUOTA_SIZE,
PAN_PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA,
PAN_PARAM_U_HDD_i_NETWORK_QUOTA_SIZE,
PAN_PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION,
PAN_PARAM_U_HDD_i_DATA_PARTITION_SIZE,
PAN_PARAM_I_HDD_i_TEMPERATURE,
PAN_PARAM_S_HDD_i_SERIAL_NUM,
PAN_PARAM_H_HDD_i_MANUFACTURER,
PAN_PARAM_S_HDD_i_MODEL_NUM,
PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT,
PAN_PARAM_S_HDD_i_STATUS,
PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT,
PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT,
PAN_PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT,
PAN_PARAM_U_PVR_SETTINGS_RB_DEPTH,
PAN_PARAM_U_PVR_NUM_USER_RECORDING,
PAN_PARAM_S_PDLD_i_STATUS,
PAN_PARAM_S_AV_HDMI_RESOLUTION,
PAN_PARAM_S_AV_SCART_AV_CONTROL,
PAN_PARAM_S_AV_SCART_TV_FORMAT,
PAN_PARAM_S_AV_SPDIF_OUTPUT,
PAN_PARAM_U_AV_HDMI_AUDIO_DELAY,
PAN_PARAM_S_AV_AUDIO_OUTPUT,
PAN_PARAM_S_AV_HD_ASPECT_RATIO,
PAN_PARAM_S_AV_HDMI_DIGITAL_AUDIO_FORMAT,
PAN_PARAM_S_AV_HD_CONVERSION_MODE,
PAN_PARAM_S_AV_SD_ASPECT_RATIO,
PAN_PARAM_S_AV_SD_CONVERSION_MODE,
PAN_PARAM_S_AV_SEC_AUDIO_LANGUAGE,
PAN_PARAM_S_AV_PRI_AUDIO_LANGUAGE,
PAN_PARAM_S_AV_SCART_AUX_STATUS,
PAN_PARAM_S_AV_SCART_AUX_VIDEO_FORMAT,
PAN_PARAM_S_AV_SPDIF_FORMAT,
PAN_PARAM_U_AV_SPDIF_AUDIO_DELAY,
PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT,
PAN_PARAM_S_EPG_LANGUAGE,
PAN_PARAM_B_EPG_REMINDER_AUTO_TUNE,
PAN_PARAM_U_EPG_REMINDER_NOTIFICATION_TIME,
PAN_PARAM_B_EPG_URGENT_MESSAGE_ICON,
PAN_PARAM_S_USER_PRI_SUBTITLE_LANGUAGE,
PAN_PARAM_S_USER_SEC_SUBTITLE_LANGUAGE,
PAN_PARAM_B_USER_SUBTITLES_ACTIVE,
PAN_PARAM_S_USER_AUTO_STBY_MODE,
PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL,
PAN_PARAM_S_USER_PDL_PLAY_START_MODE,
PAN_PARAM_S_USER_RCU_PROTOCOL,
PAN_PARAM_S_LAN_i_CONNECTION_DUPLEX,
PAN_PARAM_S_LAN_i_CONNECTION_SPEED,
PAN_PARAM_S_LAN_i_CONNECTION_STATUS,
PAN_PARAM_S_LAN_i_IP_ADDRESS,
PAN_PARAM_S_LAN_i_STB_NETMASK,
PAN_PARAM_S_LAN_i_DEFAULT_GATEWAY_IP,
PAN_PARAM_S_LAN_i_DNS_IP,
PAN_PARAM_S_LAN_i_MACADDRESS,
PAN_PARAM_S_LAN_i_OIG_IP_ADDRESS,
PAN_PARAM_U_LAN_i_CONNECTION_UPTIME,
PAN_PARAM_U_LAN_i_TOTAL_BYTES_SENT,
PAN_PARAM_U_LAN_i_TOTAL_BYTES_RECEIVED,
PAN_PARAM_U_LAN_i_TOTAL_PACKETS_SENT,
PAN_PARAM_U_LAN_i_TOTAL_PACKETS_RECEIVED,
PAN_PARAM_D_RECORDED_i_ACTUAL_START_TIME,
PAN_PARAM_S_RECORDED_i_CHANNEL_NAME,
PAN_PARAM_S_RECORDED_i_CHANNEL_NUMBER,
PAN_PARAM_U_RECORDED_i_DURATION,
PAN_PARAM_S_RECORDED_i_EVENT_NAME,
PAN_PARAM_S_RECORDED_i_EVENT_TYPE,
PAN_PARAM_U_RECORDED_i_FILE_SIZE,
PAN_PARAM_S_RECORDED_i_QUOTA,
PAN_PARAM_S_RECORDED_i_REASON,
PAN_PARAM_D_RECORDED_i_SCHEDULED_START_TIME,
PAN_PARAM_S_CASC_ACTIVATION_STATE,
PAN_PARAM_S_CASC_CARD_ID,
PAN_PARAM_S_CASC_CAS_ID,
PAN_PARAM_S_CASC_PAIRING_STATUS,
PAN_PARAM_S_CASC_REGION_ID,
PAN_PARAM_S_CASC_ZIPCODE,
PAN_PARAM_U_USB_HOST_i_DEV_i_CAPACITY,
PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_CLASS,
PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_PROTOCOL,
PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_SUBCLASS,
PAN_PARAM_S_USB_HOST_i_DEV_i_MANUFACTURER,
PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_ID,
PAN_PARAM_S_USB_HOST_i_DEV_i_SERIAL_NUMBER,
PAN_PARAM_S_USB_HOST_i_DEV_i_VENDOR_ID,
PAN_PARAM_S_USB_HOST_i_STATUS,
PAN_PARAM_D_TIME_LOCAL_CURRENT,
PAN_PARAM_S_TIME_LOCAL_ZONE,
PAN_PARAM_S_PDLD_i_ASSET_ID,
PAN_PARAM_S_PDLD_i_ASSET_NAME,
PAN_PARAM_U_PDLD_i_DOWNLOAD_TIME,
PAN_PARAM_D_PDLD_i_DOWNLOAD_START_TIME,
PAN_PARAM_U_PDLD_i_ASSET_SIZE,
PAN_PARAM_U_PDLD_i_EXPECTED_FILE_SIZE,
PAN_PARAM_S_STB_MANUFACTURER,
PAN_PARAM_S_INFO_MANUFACTURER_OUI,
PAN_PARAM_S_STB_ID,
PAN_PARAM_S_STB_HW_VERSION,
PAN_PARAM_S_STB_SW_VERSION,
PAN_PARAM_S_STB_MODEL_NAME,
PAN_PARAM_S_STB_CA_STB_ID,
PAN_PARAM_S_STB_MANUFACTURER_ID,
PAN_PARAM_S_STB_COUNTRY,
PAN_PARAM_S_STB_SW_IMAGE_ID,
PAN_PARAM_NULL 
};
static PAN_PARAM *allWParam = allRParam;

static COREDIAG_API_STATUS EVO_STUB_CB_GetNumberofReadParametersCB(int32_t *nrOfItems);
static COREDIAG_API_STATUS EVO_STUB_CB_GetReadParameterListCB(int32_t *nrOfItems,COREDIAG_API_PARAM *pParameterList);
static COREDIAG_API_STATUS EVO_STUB_CB_GetNumberofWriteParametersCB(int32_t *nrOfItems);
static COREDIAG_API_STATUS EVO_STUB_CB_GetWriteParameterListCB(int32_t *nrOfItems,COREDIAG_API_PARAM *pParameterList);
static COREDIAG_API_STATUS EVO_STUB_CB_GetNumberofActionParametersCB(int32_t *nrOfItems);
static COREDIAG_API_STATUS EVO_STUB_CB_GetActionListCB(int32_t *nrOfItems,COREDIAG_API_ACTION_TYPE *pActionList);
static COREDIAG_API_STATUS EVO_STUB_CB_GetNumberofInstancesCB(COREDIAG_API_PARAM param,int32_t dimension,int32_t *pInstances);
static COREDIAG_API_STATUS EVO_STUB_CB_GetNumberofRangeCB (COREDIAG_API_PARAM param,int32_t dimension,uint32_t *pFirstIndex, uint32_t *pNumInstances);
static COREDIAG_API_STATUS EVO_STUB_CB_GetParameterCB(COREDIAG_API_REQ_H reqH, COREDIAG_API_PARAM param, const COREDIAG_PARAM_IVECTOR_t iVec,COREDIAG_API_ABSTRACT_DATA_STORAGE *pVal);
static COREDIAG_API_STATUS EVO_STUB_CB_SetParameterCB(COREDIAG_API_REQ_H reqH, COREDIAG_API_PARAM param, const COREDIAG_PARAM_IVECTOR_t iVec, const COREDIAG_API_ABSTRACT_DATA_STORAGE *pVal);
static COREDIAG_API_STATUS EVO_STUB_CB_CreateListCB(COREDIAG_API_REQ_H reqH, const COREDIAG_API_PARAM *params, uint32_t numParams);
static COREDIAG_API_STATUS EVO_STUB_CB_DestroyListCB(COREDIAG_API_REQ_H reqH);
static COREDIAG_API_STATUS EVO_STUB_CB_RemoteActionCB(COREDIAG_API_REQ_H reqH, COREDIAG_API_ACTION_TYPE action);

static COREDIAG_API_STATUS EVO_STUB_CB_GetZeroItemsCB(int32_t *nrOfItems);
static COREDIAG_API_STATUS EVO_STUB_CB_GetZeroItemsParamListCB(int32_t *nrOfItems,COREDIAG_API_PARAM *pParameterList);
static COREDIAG_API_STATUS EVO_STUB_CB_GetZeroItemsActionListCB(int32_t *nrOfItems,COREDIAG_API_ACTION_TYPE *pActionList);

static COREDIAG_HANDLER_LIST EVO_STUB_CB_listOfCB =
{
	EVO_STUB_CB_GetNumberofReadParametersCB,
    EVO_STUB_CB_GetReadParameterListCB,
    EVO_STUB_CB_GetNumberofWriteParametersCB,
    EVO_STUB_CB_GetWriteParameterListCB,
    EVO_STUB_CB_GetNumberofActionParametersCB,
    EVO_STUB_CB_GetActionListCB,
    EVO_STUB_CB_GetParameterCB,
    EVO_STUB_CB_SetParameterCB,
    EVO_STUB_CB_GetNumberofInstancesCB,
    EVO_STUB_CB_CreateListCB,
	EVO_STUB_CB_GetNumberofRangeCB,
    EVO_STUB_CB_DestroyListCB,
    EVO_STUB_CB_RemoteActionCB,
    /*EVO_STUB_CB_NotifyParamChangeCB,
    EVO_STUB_CB_NotifySetParamCB,
    EVO_STUB_CB_NotifyErrorCB,
    EVO_STUB_CB_NotifyActionCompleteCB,
    EVO_STUB_CB_NotifyListCreatedCB,*/
};

static COREDIAG_HANDLER_LIST EVO_STUB_CB_listOfFakeCB =
{
	EVO_STUB_CB_GetZeroItemsCB,
    EVO_STUB_CB_GetZeroItemsParamListCB,
    EVO_STUB_CB_GetZeroItemsCB,
    EVO_STUB_CB_GetZeroItemsParamListCB,
    EVO_STUB_CB_GetZeroItemsCB,
    EVO_STUB_CB_GetZeroItemsActionListCB,

    EVO_STUB_CB_GetParameterCB,
    EVO_STUB_CB_SetParameterCB,
    EVO_STUB_CB_GetNumberofInstancesCB,
    EVO_STUB_CB_CreateListCB,
	EVO_STUB_CB_GetNumberofRangeCB,
    EVO_STUB_CB_DestroyListCB,
    EVO_STUB_CB_RemoteActionCB,
};

static COREDIAG_API_REQ_H evo_stub_cb_corediag_register_h[MAX_PAN_CLIENTS];

void MW_STUBS_Init(void)
{
	SYSTEMUTIL_THR_Init();
	SYSTEMUTIL_THR_SetProcessName("pan_test", strlen("pan_test"));
}
void MW_STUBS_Term(void)
{
	SYSTEMUTIL_THR_Term();
}


int EVO_STUB_CB_init(void)
{
	int i=0;
	printf("starting EVO_STUB_CB_init");
	COREDIAG_API_STATUS stat1;

	/* init corediag */
	stat1 = COREDIAG_API_Init();
	if (stat1 != COREDIAG_API_STATUS_OK)
		return 0;

	/* init panorama */
	stat1 = EVO_PAN_Init();
	if (stat1 == 0)
		return 0;

	/* init stub for client API */
	stat1 = COREDIAG_API_CLIENT_Register(EVO_STUB_CB_listOfCB, &(evo_stub_cb_corediag_register_h[0]));
	if (stat1 != COREDIAG_API_STATUS_OK && stat1 !=COREDIAG_API_STATUS_CLIENT_REGISTER_SUCCESS)
		return 0;

	/* register more clients */
	for (i=1;i<MAX_PAN_CLIENTS;++i){
		stat1 = COREDIAG_API_CLIENT_Register(EVO_STUB_CB_listOfFakeCB, &(evo_stub_cb_corediag_register_h[i]));
		if (stat1 != COREDIAG_API_STATUS_OK && stat1 !=COREDIAG_API_STATUS_CLIENT_REGISTER_SUCCESS)
			return 0;
	}
	
	return 1;
}

void EVO_STUB_CB_term(void)
{
	int i=0;
	printf("starting EVO_STUB_CB_term");
	/* term panorama */
	EVO_PAN_Term();

	/* term stub for client API */
	for (i=0;i<MAX_PAN_CLIENTS;++i)
		(void) COREDIAG_API_CLIENT_Unregister(evo_stub_cb_corediag_register_h[i]);

	/* term corediag */
	(void) COREDIAG_API_Term();
}

/* Get the number of parameters supported by the Component for read */
static COREDIAG_API_STATUS EVO_STUB_CB_GetNumberofReadParametersCB(int32_t *nrOfItems)
{
	int i=0;
	numOfRParams=0;
	for (; allRParam[i]!=PAN_PARAM_NULL ;++i)
	{
		++numOfRParams;
	}
	*nrOfItems=numOfRParams;
	return COREDIAG_API_STATUS_OK;
}

/* Get the list of "read" parameters supported by the Component */
static COREDIAG_API_STATUS EVO_STUB_CB_GetReadParameterListCB(int32_t *nrOfItems,COREDIAG_API_PARAM *pParameterList)
{
	int i=0;
	for (; allRParam[i]!=PAN_PARAM_NULL && i< *nrOfItems ;++i)
	{
		pParameterList[i]=(COREDIAG_API_PARAM)allRParam[i];
	}
	return COREDIAG_API_STATUS_OK;
}

/* Get the number of parameters supported by the Component for write */
static COREDIAG_API_STATUS EVO_STUB_CB_GetNumberofWriteParametersCB(int32_t *nrOfItems)
{
	int i=0;
	numOfWParams=0;
	for (; allWParam[i]!=PAN_PARAM_NULL ;++i)
	{
		++numOfWParams;
	}
	*nrOfItems=numOfWParams;
	return COREDIAG_API_STATUS_OK;
}

/* Get the list of "write" parameters supported by the Component */
static COREDIAG_API_STATUS EVO_STUB_CB_GetWriteParameterListCB(int32_t *nrOfItems,COREDIAG_API_PARAM *pParameterList)
{
	int i=0;
	for (; allWParam[i]!=PAN_PARAM_NULL && i< *nrOfItems ;++i)
	{
		pParameterList[i]=(COREDIAG_API_PARAM)allWParam[i];
	}
	return COREDIAG_API_STATUS_OK;
}

/* Get the number of parameters supported by the Component for actions */
static COREDIAG_API_STATUS EVO_STUB_CB_GetNumberofActionParametersCB(int32_t *nrOfItems)
{
	/* TODO E have Actions */
	*nrOfItems=0;
	return COREDIAG_API_STATUS_OK;
}

/* Get the list of "Remote actions" supported by the component */
static COREDIAG_API_STATUS EVO_STUB_CB_GetActionListCB(int32_t *nrOfItems,COREDIAG_API_ACTION_TYPE *pActionList)
{
	/* TODO E have Actions */
	return COREDIAG_API_STATUS_OK;
}

/* Get the number of instances of a parameter - placeholder */
static COREDIAG_API_STATUS EVO_STUB_CB_GetNumberofInstancesCB (COREDIAG_API_PARAM param,int32_t dimension,int32_t *pInstances)
{
	*pInstances=1; /* TODO E have NOI */
	return COREDIAG_API_STATUS_OK;
}

static COREDIAG_API_STATUS EVO_STUB_CB_GetNumberofRangeCB (COREDIAG_API_PARAM param,int32_t dimension,uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
	*pFirstIndex=1; /* TODO E have NOI */
	*pNumInstances=1; /* TODO E have NOI */
	return COREDIAG_API_STATUS_OK;
}

/* "Read" parameter API */
static COREDIAG_API_STATUS EVO_STUB_CB_GetParameterCB (COREDIAG_API_REQ_H reqH, COREDIAG_API_PARAM param, const COREDIAG_PARAM_IVECTOR_t iVec,COREDIAG_API_ABSTRACT_DATA_STORAGE *pVal)
{
	/* TODO E NOW smarted stub */
	switch (DCF_GetParamType(param, true))
	{
		case PAN_DATATYPE_uint32:
			pVal->uint32 = 5706; break;
		case PAN_DATATYPE_int32:
			pVal->int32 = -5706; break;
		case PAN_DATATYPE_boolean:
			pVal->boolean = false; break;
		case PAN_DATATYPE_dateTime:
			pVal->dateTime = (time_t)5706; break;
		case PAN_DATATYPE_string:
			pVal->string = "STUB"; break;
		case PAN_DATATYPE_hexbinary:
			pVal->string = "570B"; break;
	}
	if (iVec[0]>2)
	{
		EVO_STUB_Breakpoint();
		return COREDIAG_API_STATUS_GET_PARAM_PARAM_NOT_AVAILABLE;
	}
	return COREDIAG_API_STATUS_OK;
}

/* "Write" parameter API */
static COREDIAG_API_STATUS EVO_STUB_CB_SetParameterCB (COREDIAG_API_REQ_H reqH, COREDIAG_API_PARAM param, const COREDIAG_PARAM_IVECTOR_t iVec, const COREDIAG_API_ABSTRACT_DATA_STORAGE *pVal)
{
	/* TODO E smarted stub */
	COREDIAG_API_STATUS status1;

	status1 = COREDIAG_API_PARAM_Set_Response(reqH,COREDIAG_API_STATUS_OK);

	/*(void) COREDIAG_CB_PARAM_SetParamValue_Notify(param, instance, client_payload,COREDIAG_API_STATUS_OK);*/
	return COREDIAG_API_STATUS_OK;
}


/* Prepare for List access - Notify using NotifyListCreatedCB() */
static COREDIAG_API_STATUS EVO_STUB_CB_CreateListCB(COREDIAG_API_REQ_H reqH, const COREDIAG_API_PARAM *params, uint32_t numParams)
{
	return COREDIAG_API_STATUS_OK;
}

/* Destroy list created */
static COREDIAG_API_STATUS EVO_STUB_CB_DestroyListCB(COREDIAG_API_REQ_H reqH)
{
	return COREDIAG_API_STATUS_OK;
}

/* "Execute Remote Action" command */
static COREDIAG_API_STATUS EVO_STUB_CB_RemoteActionCB(COREDIAG_API_REQ_H reqH, COREDIAG_API_ACTION_TYPE action)
{
	/* TODO E have Actions */
	return COREDIAG_API_STATUS_OK;
}


static COREDIAG_API_STATUS EVO_STUB_CB_GetZeroItemsCB(int32_t *nrOfItems)
{
	*nrOfItems=0;
	return COREDIAG_API_STATUS_OK;
}
static COREDIAG_API_STATUS EVO_STUB_CB_GetZeroItemsParamListCB(int32_t *nrOfItems,COREDIAG_API_PARAM *pParameterList)
{
	/* Do nothing*/
	return COREDIAG_API_STATUS_OK;
}
static COREDIAG_API_STATUS EVO_STUB_CB_GetZeroItemsActionListCB(int32_t *nrOfItems,COREDIAG_API_ACTION_TYPE *pActionList)
{
	/* Do nothing*/
	return COREDIAG_API_STATUS_OK;
}


