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

#define REMOTE_BOOKING                      (0xBB)
#define PDL_EPG_SETTINGS                    (0x90)
#define PPC_ACTION_TYPE                     (0x10)
#define ACTION_PAYLOAD                      (2)
#define EPG_SETTING_PAYLOAD                 (4)
#define EMM_BLOCK_PURCHASE                  (0x80)
#define ACTION_TYPE_TARGETTED_PUSH          (0x13)
#define STB_RESET_REQUEST                   (0x11)
#define EPG_SERVICE_BLOCKING                (0x92)
#define EMM_BASED_BOUQUET_OFFSET            (0x21)
#define BROADCASTER_STARTUP_SERVICE         (0x96) /* action type for startup channel */
#define SUBSCRIPTION_EXPIRATION_ACTION_TYPE (0x22)
#define PREPAID_SERVICE_EXPIRATION          (0x93)
#define PDL_SUSPENDED_ASSETS_QUEUE_CONTROL  (0x97)
#define AUTOFAV_CONFIG_PARAMS               (0X99)
#define CUG_EPG_GROUP_ID                    (0x94)
#define MENU_ACCESS_CONTROL                 (0xA0)
#define E_HDD_USAGE_CONTROL                 (0xA1)
#define QR_CODE_CALLBACK_STATUS (0x95)
#define PAYLOAD_START_BYTE                  (ACTION_PAYLOAD + 1) /* Actual payload */
#define USER_SETTINGS_UPDATE_EMM  (0x9B)
#define ACCOUNT_BALANCE_UPDATE_ACTION_TYPE (0x9C)

/* The following will turn an integer into BIG ENDIAN format. If the number is already in that */
/* format the macro has no effect.                                                             */
#define GET_16BIGEND(p_byte) (int)((int)*(p_byte)<<8 | *(p_byte+1))


/* Maintain a macro for payload_copy which also increments offset alongwith */
#define PAYLOAD_COPY(dest,src,payload_offset,size)					\
		memcpy(dest, src, (size_t)size);								\
		payload_offset+=size;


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
        DATA2IRD_OSD_LANGUAGE_UPDATE = (0x05)
    } DATA2IRD_TYPE;


typedef void
    (*Data2IRDHandler)(UBYTE act_item);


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

#endif /* _DATA2IRD_H_ */

