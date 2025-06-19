/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  System utilities                                    *
*  File Name           :  Data2IRD.h                                            *
*  Author              :  Rajesh Jain                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with System                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.7  $$Author:   rajeshj  $$Date:   Jun 19 2007 18:43:04  $ *
*                                                                             *
******************************************************************************/

#ifndef _DATA2IRD_H_
#define _DATA2IRD_H_

/* Maintain a macro for payload_copy which also increments offset alongwith */
#define PAYLOAD_COPY(dest,src,payload_offset,size)  \
        memcpy(dest, src, (size_t)size);            \
        payload_offset+=size;

#define ACTION_PAYLOAD                              (2)
#define EPG_SETTING_PAYLOAD                         (4)
#define PAYLOAD_START_BYTE                          (ACTION_PAYLOAD + 1) /* Actual payload */

#define EPG_PARAMS_CHANNEL_LOCK                     (0x01)
#define EPG_PARAMS_TELEPHONE_PRIFIX                 (0x02)
#define EPG_PARAMS_EPG_DISK_FORMAT                  (0x03)
#define EPG_PARAMS_FORCE_TUNE                       (0x04)
#define EPG_PARAMS_DISK_CLEANUP                     (0x05)
#define EPG_PARAMS_FACTORY_RESET                    (0x06)
#define PPC_ACTION_TYPE                             (0x10)
#define STB_RESET_REQUEST                           (0x11)
#define ACTION_TYPE_TARGETTED_PUSH                  (0x13)
#define RESET_PIN_IN_NVRAM                          (0x17)

#define EMM_BASED_BOUQUET_OFFSET                    (0x21)
#define SUBSCRIPTION_EXPIRATION_ACTION_TYPE         (0x22)
#define DATA2IRD_EPG_DATA_EMM                       (0x25)
#define EMM_MW_ACTION                               (0x27)
#define EMM_BLOCK_PURCHASE                          (0x80)
#define PDL_EPG_SETTINGS                            (0x90)
#define EPG_SERVICE_BLOCKING                        (0x92)
#define PREPAID_SERVICE_EXPIRATION                  (0x93)
#define CUG_EPG_GROUP_ID                            (0x94)
#define QR_CODE_CALLBACK_STATUS                     (0x95)
#define QR_CODE_URL_UPDATE                          (0x96)
#define ENABLE_IGNORE_BROADCASTER_STARTUP_SERVICE   (0x95) /* action type for startup channel override */
#define BROADCASTER_STARTUP_SERVICE                 (0x96) /* action type for startup channel */
#define PDL_SUSPENDED_ASSETS_QUEUE_CONTROL          (0x97)
#define AUTOFAV_CONFIG_PARAMS                       (0X99)
#define USER_SETTINGS_UPDATE_EMM                    (0x9B)
#define ACCOUNT_BALANCE_UPDATE_ACTION_TYPE          (0x9C)
#define EPG_PARAMS_IP_RENEWAL                       (0x9D)
#define MENU_ACCESS_CONTROL                         (0xA0)
#define E_HDD_USAGE_CONTROL                         (0xA1)
#define REMOTE_BOOKING                              (0xBB)
/* Cloud Logging Control Action Type */
#define CLOUD_LOGGING_ACTION_TYPE                   (0xC0)
/* EMM to bypass card authorization verification for OTT App launch*/
#define EPG_PARAMS_SKIP_APP_LAUNCH_VERIFICATION     (0x25)

/*Identifier for Middleware EMM operation*/
#define UPDATE_ENTRY_POINT_DATA    (0x05)

/*Set entry point index*/
#define ENTRY_POINT_EMM_VERSION_1  (0x01)
#define ENTRY_POINT_INDEX_OFFSET   (0x1F)
#define LNB_OFFSET                 (0x60)
#define POLARIZATION_OFFSET        (0x03)
#define ROLL_OFF_FACTOR_OFFSET     (0x30)
#define MOD_SYS_OFFSET             (0x40)
#define MOD_TYPE_OFFSET            (0x0C)
#define WEST_EAST_FLAG_OFFSET      (0x80)
#define SYMBOL_RATE_OFFSET         (0xFFFFFFF0)
#define FEC_INNER_OFFSET           (0x0000000F)

/* The following will turn an integer into BIG ENDIAN format. If the number is already in that */
/* format the macro has no effect.                                                             */
#define GET_16BIGEND(p_byte) (int)((int)*(p_byte)<<8 | *(p_byte+1))

/* An EMM is sent to update the BISS keys */
#define BISS_KEY_UPDATE 					(0x91)

typedef struct _NCP_TIME
{
	UBYTE	hours;
	UBYTE	minutes;
	UBYTE	seconds;
}NCP_TIME;

typedef struct _PL_NCP_MESSAGE
{
	USHORT	length;
	UBYTE	command;
	NCP_TIME	ncp_time;
	USHORT	mjd_time;
	USHORT	service_id;
	USHORT	transport_stream_id;
	USHORT	original_network_id;
}PL_NCP_MESSAGE ;

#define DU_ACTION_TYPE  (0x92)
#define GiM_DU_ACTION_TYPE  (0x93)


typedef enum
    _DATA2IRD_TYPE
    {
        DATA2IRD_NCP_FORCE_TUNE = (0x00),
        DATA2IRD_DU = (0x01),
        DATA2IRD_STB_RESET_REQUEST = (0x02),
        DATA2IRD_EPG_REPORT_BACK = (0x03),
        DATA2IRD_AUTOFAV_CONFIG_UPDATE =(0x04),
        DATA2IRD_OSD_LANGUAGE_UPDATE = (0x05),
        DATA2IRD_EPG_DATA_UPDATE = (0x06),
        DATA2IRD_EPG_DISK_FORMAT_REQUEST = (0x07),
        DATA2IRD_EPG_FACTORY_RESET_REQUEST = (0x08)
    } DATA2IRD_TYPE;

typedef enum
    _ENTRYPOINT_EMM_LNB_TYPE
    {
        LNB_TYPE_ALL              = (0x00),
        LNB_TYPE_SUPERLNB         = (0x01),
        LNB_TYPE_UNIVERSAL_SATCR  = (0x02)
    } ENTRYPOINT_EMM_LNB_TYPE;

typedef void
    (*Data2IRDHandler)(UBYTE act_item);


/* Structure to store the DATA2IRD_EPG_DATA_EMM*/
typedef struct _DATA2IRD_EPG_DATA{
    UBYTE comp_id;
    UBYTE comp_action_type;
    UBYTE data_length;
    UBYTE *data;
}DATA2IRD_EPG_DATA;

void
    ENGAPISystemRegisterData2IRDHandler(_in_ Data2IRDHandler handler);

/******************************************************************************/
/* Function:     ENGAPIData2IRDIsDisplayLanguageChanged                       */
/*                                                                            */
/* Description:  This function tells whether OSD LANGUAGE UPDATE EMM was      */
/*               received when EPG was inactive.                              */
/*               Note: Once the value is read, the data will be reset to FALSE*/
/*                                                                            */
/* Returns:                                                                   */
/*               TRUE / FALSE                                                 */
/*               TRUE - If the display language change EMM was received       */
/*               else FALSE                                                   */
/*                                                                            */
/* Parameters:   None                                                         */
/******************************************************************************/
BOOLEAN ENGAPIData2IRDIsDisplayLanguageChanged (void);

STATUS
    Data2IRD_Handler(ULONG event,void *payload);


STATUS
    Data2IRD_HandleNCPMessage(PL_NCP_MESSAGE* payload);

STATUS
    ENGForceTune_GetForceTuneLocator(LOCATOR * serv_loc);

void
    ENGForceTune_ClearForceTuneLocator(void);

STATUS
    Data2EPG_Handler(ULONG event,void *payload);

/******************************************************************************/
/* Function:     DATA2IRD_NotifyEPG                                           */
/*                                                                            */
/* Description:  Notifies EPG on receival of any Data2IRD messages.           */
/*                                                                            */
/* Returns:                                                                   */
/*               OK / ERROR                                                   */
/*                                                                            */
/* Parameters:   type - Data2IRD message types.                               */
/******************************************************************************/
STATUS DATA2IRD_NotifyEPG(_in_ DATA2IRD_TYPE type);

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
/*************************************************************************/
/* Function:     Data2IRD_HandleDUCfgMessage                                                          */
/*                                                                                                                            */
/* Description:  Method reads the DU cfg stored in the NVRAM.It compares                    */
/*               the cfg version of the incoming EMM with the new cfg                                 */
/*               version present in the DU cfg.If these are different,                                   */
/*               it writes the EMM into the NVRAM.On successful NVRAM                              */
/*               write,it notifies the application of a new EMM.                                            */
/* Returns:                                                                                                              */
/*      OK       if the EMM is written successfully to NVRAM in case of                              */
/*               a new EMM or if the DU cfg data is read from NVRAM in                             */
/*               case this EMM has already been written to NVRAM.                                    */
/*                                                                                                                            */
/* Parameters:   _out_ update                                                                                   */
/*************************************************************************/
STATUS
	Girgit_HandleDUCfgMessage(void *payload);
#endif

/*******************************************************************************
*
*  Function Name : ENGAPIData2IrdGetEpgDataListSize
*  Description   : It will return the size of the list
*
*  Parameters    :  NO.
*
*  Changes       : NOTHING.
*  Returns       : Size of the list      *
*
******************************************************************************/

USHORT ENGAPIData2IrdGetEpgDataListSize(void);

/*******************************************************************************
*
*  Function Name : ENGAPIData2IrdGetEpgDataPayload
*  Description   : It will return the first Node in the list
*
*  Parameters    :  In/out- Param: data2ird_epg_data
*
*  Changes       : NOTHING.
*  Returns       : STATUS OK if able to read node from the list
*
*
******************************************************************************/

STATUS ENGAPIData2IrdGetEpgDataPayload(DATA2IRD_EPG_DATA **data2ird_epg_data);

/*******************************************************************************************
*
*  Function Name : ENGAPIData2IrdFreeEpgDataPayload
*  Description   : It will Free the first Node in the list and then update the Header Pointer
*
*  Parameters    :  NO
*  Returns       : STATUS OK if it able to free the Node
*
*
*******************************************************************************************/

STATUS ENGAPIData2IrdFreeEpgDataPayload(void);

/******************************************************************************
*  Function Name : Data2IRD_HandleEPGParamMessage
*  Description   : Notify the EPG Parameters message with apropriate payload details
*
*  Parameters  :  payload of the EPG paramaters EMM
*
*  Returns       : STATUS OK
*
*****************************************************************************/
STATUS Data2IRD_HandleEPGParamMessage(_in_ UBYTE* payload);

#endif /* _DATA2IRD_H_ */

