/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin - Ca info plugin
*  File Name           :  nfp_cainfo.c
*  Author              :  manmohand
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/



#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apitype.h"
#include "apicontext.h"
#include "apigfx.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"
#include "netappdef.h"
#include "nfwavepeer.h"
#include "netfrontdebug.h"
#include "netfrontpanel.h"
#include "netfrontmemory.h"
#include "netfronteventhandler.h"
#include "nfplugin.h"

#ifdef ENABLE_PLUGIN_CA_INFO
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apigui.h"
#include "apimodem.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "storage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "corestubs.h"
#include "appevent.h"
#include "blocked.h"
#include "parental.h"
#include "videoguard.h"
#include "diagnostics.h"
#include "dvbsim.h"
#include "favourites.h"
#include "networksearch.h"
#include "onsim.h"
#include "context.h"

#define CA_INFO_PLUGIN_VERSION (1)
#define CA_INFO_PLUGIN_MAX_API_NO (9)
#define CA_INFO_PLUGIN_PROPERTY_NO        (8)
#define CA_INFO_CARD_PERSONAL_AREA_A      (0)
#define CA_INFO_CARD_PERSONAL_AREA_A_SIZE (32)
#define CA_INFO_MAX_NO_DIGITS             (12)
#define ONCASTATUSCHANGE                  ("onCaStatus")
#define ON_CARD_STATUS_CHANGE             ("onCardStatus")
#define NO_OF_ARGUMENT_IN_REGISTER_CASTATUS (1)
#define NF_CA_STB_ID_MAX_DATA_LENGTH      (128)
#define CA_STB_ID_SPACE_INDEX               (5)
#define CA_STB_ID_BOUNDARY_CHECK            (3)

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif


typedef struct CaInfoData_
{
	NPP nppInstance;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener onCaStatusChange;
    TNDCEventListener onCardStatusChange;
#endif
}CaInfoData;

typedef enum
{
    CARD_REMOVED = 0,
    CARD_INSERTED,
    CARD_READY,
    CARD_FAILURE,
    CARD_INVALID,
    CARD_CLOSED,
    CARD_IN_TRANSITION,
    CARD_ERROR_UNKNOWN
}CARD_STATUS_INFO;

#ifdef NDS_SLIM_CONFIG_LOOM

static SII_ROM jsbFNativeFunctionProc f_ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_Call,
};
#endif

static BOOLEAN f_castatus_enable = slim_false;
static BOOLEAN f_cardstatus_enable = slim_false;
static CaInfoData f_CaInfoData = {0};



static slim_bool
CaInfo_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	slim_bool ret = slim_true;
	NF_DBG(("CaInfo_InitializeClass : Enter"));

	f_CaInfoData.nppInstance = NULL;

	NF_DBG(("CaInfo_InitializeClass : ret:%d Exit",ret));
	return ret;
}

static void
CaInfo_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NF_DBG(("CaInfo_FinalizeClass : Enter"));
	f_CaInfoData.nppInstance = NULL;
	NF_DBG(("CaInfo_FinalizeClass : Exit"));
}
static NPError
CaInfo_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
	char* argv[], NPSavedData* saved)
{

	NPError ret       = NPERR_INVALID_INSTANCE_ERROR;
	USHORT  strLength = 0;
	STATUS status = 0;

	NF_DBG(("CaInfo_New : Enter"));
    if(instance != NULL)
    {
	f_CaInfoData.nppInstance = instance;

#ifdef SLIM_CONFIG_DOM

	status = APIStrLen((UBYTE*)ONCASTATUSCHANGE, &strLength);
	if(status == OK)
	{
		TNDCEventListener_Initialize(&f_CaInfoData.onCaStatusChange, argc, argn,
		argv, SLIM_T(ONCASTATUSCHANGE), strLength-1);
	}
	status = APIStrLen((UBYTE*)ON_CARD_STATUS_CHANGE, &strLength);
	if(status == OK)
	{
		TNDCEventListener_Initialize(&f_CaInfoData.onCardStatusChange, argc, argn,
		argv, SLIM_T(ON_CARD_STATUS_CHANGE), strLength-1);
	}
#endif
        ret = NPERR_NO_ERROR;
    }

	NF_DBG(("CaInfo_New : ret:%d exit", ret));
	return ret;
}

static void ResetListenerFlagStatus(void)
{
   f_cardstatus_enable = slim_false;
   f_castatus_enable   = slim_false;
}

static NPError
CaInfo_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("CaInfo_Destroy"));

#ifdef SLIM_CONFIG_DOM
    TNDCEventListener_Finalize(&f_CaInfoData.onCaStatusChange);
    TNDCEventListener_Finalize(&f_CaInfoData.onCardStatusChange);
#endif

    /*
     * Reset the flag that represents the status of onCaStatusChange
     * and onCardStatusChange listener.
     */
    ResetListenerFlagStatus();

    f_CaInfoData.nppInstance = NULL;
    NF_DBG(("CaInfo_Destroy : ret: %d Exit",ret));
    NF_EXIT_DBG(("CaInfo_Destroy"));
    return ret;
}

static NPError
CaInfo_SetWindow(NPP instance, NPWindow* window)
{
	NF_DBG(("CaInfo_SetWindow : Enter"));

	NF_DBG(("CaInfo_SetWindow : Exit"));

	return NPERR_NO_ERROR;
}

static int16
CaInfo_HandleEvent(NPP instance, void* event)
{
	NF_DBG(("CaInfo_HandleEvent : Enter"));

	NF_DBG(("CaInfo_HandleEvent : Exit"));
	return slim_true;
}

static slim_int
CaInfo_getCurrentCAStatus(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	VIDEOGUARD_CA_STATUS ca_status = {0};
	TString str = NULL;
	CONTEXT_ID context_id = CONTEXT_ID_INVALID;

	NF_DBG(("CaInfo_GetCurrentCAStatus : Enter"));

/*TODO the logic of string need to modify it should reflect to java script also*/
	if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
	{
		status = ENGAPIVideoguardGetCAStatus(context_id, &ca_status);
	}
	if(status == OK)
	{
		switch(ca_status.msg_number)
		{
		    case APP_CA_MSG_CARD_NOT_AUTHORISED:
	           str = String_NewCS(SLIM_T("ACCESS_DENIED_CARD_NOT_AUTHORISED"));
			   if (str)
               {
                   out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
				   out_result->uString.fString = str;
               }
               else
               {
                   ret = SLIM_E_NOMEM;
               }
               break;
		 	case APP_CA_MSG_PARENTAL_RATING_EXCEEDED:
				str = String_NewCS(SLIM_T("ACCESS_DENIED_PARENTAL_RATING"));
				if (str)
				{
					out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
					out_result->uString.fString = str;
				}
				else
				{
					ret = SLIM_E_NOMEM;
				}
				break;
			case APP_CA_MSG_CHANNEL_BLOCKED:
			case APP_CA_MSG_SERVICE_BLOCKED:
				str = String_NewCS(SLIM_T("ACCESS_LOCKED"));
				if (str)
				{
					out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
					out_result->uString.fString = str;
				}
				else
				{
					ret = SLIM_E_NOMEM;
				}
				break;
			case APP_CA_MSG_CLEAR:
				str = String_NewCS(SLIM_T("ACCESS_FREE"));
				if (str)
				{
					out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
					out_result->uString.fString = str;
				}
				else
				{
					ret = SLIM_E_NOMEM;
				}
				break;
			case APP_CA_MSG_WRONG_VIEWING_CARD:
				str = String_NewCS(SLIM_T("ACCESS_DENIED_INVALID_CARD"));
				if (str)
				{
					out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
					out_result->uString.fString = str;
				}
				else
				{
					ret = SLIM_E_NOMEM;
				}
				break;
				default:
					NF_DBG(("CaInfo_getCurrentCAStatus : Unhandled Case %u", ca_status.msg_number));
				break;
		}
	}
	NF_DBG(("CaInfo_GetCurrentCAStatus ret:%d status: %d : Exit", ret, status));
	return ret;
}

static slim_int
CaInfo_getSmartCardID(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	DIAGNOSTICS_CA diagnostics = {0};
	UBYTE cardID[CA_INFO_MAX_NO_DIGITS] = {'\0'};
	TString str = NULL;

	NF_DBG(("CaInfo_getSmartCardID : Enter"));

	status = ENGAPIDiagnosticsGetCADiagnostics(&diagnostics);
    NF_DBG(("CaInfo_getSmartCardID :diagnostics.cardID: %u diagnostics.cardIDCheckdigit %d", diagnostics.cardID, diagnostics.cardIDCheckdigit));

	if(status == OK)
	{
        sprintf((char*)cardID, "%011u", (unsigned int)diagnostics.cardID);
        NF_DBG(("CaInfo_getSmartCardID :cardID: %s", cardID));
        str = String_NewCS(SLIM_T(cardID));
        if(str)
        {
    		out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
    		out_result->uString.fString = str;
    	}
    	else
	    {
            NF_DBG(("CaInfo_getSmartCardID :NO MEM"));
	        ret = SLIM_E_NOMEM;
	    }
	}
	else
	{
        NF_DBG(("CaInfo_getSmartCardID :status of ENGAPIDiagnosticsGetCADiagnostics %d", status));
	    out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        out_result->uString.fString = String_NewCS(SLIM_T(""));
	}
	NF_DBG(("CaInfo_getSmartCardID ret:%d status: %d : Exit", ret, status));
	return ret;
}

static slim_int CaInfo_GetCaStbId(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_OK;
    ULONG valid_digit_no = 0;
    ULONG string_count = 0,
          valid_digit_count = 0;
    UBYTE ca_stb_id[NF_CA_STB_ID_MAX_DATA_LENGTH]={'\0'},
          ca_stb_id_str[NF_CA_STB_ID_MAX_DATA_LENGTH]={'\0'};
    slim_bool is_valid = slim_true;

    NF_ENTRY_DBG(("CaInfo_GetCaStbId"));

    status = ENGAPIDiagnosticsGetCaStbId(ca_stb_id, &valid_digit_no);
    if(status == OK)
    {
        for (valid_digit_count = 0; valid_digit_count < valid_digit_no; ++valid_digit_count)
        {
            if ((string_count + CA_STB_ID_BOUNDARY_CHECK) > NF_CA_STB_ID_MAX_DATA_LENGTH)
            {
                is_valid = slim_false;
                NF_ERROR_DBG(("CaInfo_GetCaStbId:string_count is out of index"));
                break;
            }

            if (0 == ((string_count + 1) % CA_STB_ID_SPACE_INDEX ))
            {
                ca_stb_id_str[string_count++] = ' ';
            }

            sprintf((char *)&ca_stb_id_str[string_count++], "%X", ((ca_stb_id[valid_digit_count] & 0xF0) >> 4));
            sprintf((char *)&ca_stb_id_str[string_count++], "%X", (ca_stb_id[valid_digit_count] & 0x0F));
        }
        ca_stb_id_str[string_count] = '\0';

    }
    else
    {
        NF_ERROR_DBG(("CaInfo_GetCaStbId: ENGAPIDiagnosticsGetCaStbId failed, status[%d]", status));
    }

    if(out_result != NULL)
    {
        if((valid_digit_no > 0) && (is_valid == slim_true))
        {
            out_result->uString.fType =  SLIM_NDC_VALUE_TYPE_STRING;
            out_result->uString.fString = String_NewCS(SLIM_T(ca_stb_id_str));
        }
        else
        {
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;

        }
    }
    else
    {
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("CaInfo_GetCaStbId"));
    return ret;
}

static slim_int CaInfo_GetCardCheckDigit(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_OK;
    DIAGNOSTICS_CA diagnostics = {0};
    SHORT card_check_digit = -1;


    NF_ENTRY_DBG(("CaInfo_GetCardCheckDigit"));

    status = ENGAPIDiagnosticsGetCADiagnostics(&diagnostics);

    if(status == OK)
    {
        NF_DBG(("CaInfo_GetCardCheckDigit :diagnostics.cardIDCheckdigit %d",diagnostics.cardIDCheckdigit));
        card_check_digit = diagnostics.cardIDCheckdigit;

    }
    else
    {
       NF_ERROR_DBG(("CaInfo_GetCardCheckDigit :status of ENGAPIDiagnosticsGetCADiagnostics %d", status));

    }
    if(out_result != NULL)
    {
        out_result->uInt.fType =  SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt = card_check_digit;
    }
    else
    {
        ret = SLIM_E_GENERIC;
    }
    NF_DBG((" CaInfo_GetCardCheckDigit ret:%d status: %d ", ret, status));
    NF_EXIT_DBG(("CaInfo_GetCardCheckDigit"));
    return ret;
}
/*****************************************************************************
*
* Function Name :   CaInfo_RegisterCardStatusHandler
* Description   :   get the smart card status
* Parameters    :   in- instance :
*                   in- in_obj :
*                   in- in_info:
*                   in- in_argc:
*                   in- in_argv:
*                   in- out_result:
* Changes       :
* Returns       :   slim_int
*                    SLIM_E_OK : if it is succesful
*
*****************************************************************************/
static slim_int
CaInfo_RegisterCardStatusHandler(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret  = SLIM_E_OK;

    NF_ENTRY_DBG(("CaInfo_RegisterCardStatusHandler"));

    if(in_argc == NO_OF_ARGUMENT_IN_REGISTER_CASTATUS)
    {
        if(strcmp((char *)in_argv[0], "true") == 0 )
        {
            NF_DBG(("string_count card status handler is registered"));
            f_cardstatus_enable = slim_true;
        }
        else
        {
            NF_DBG(("card status handler is deregistered"));
            f_cardstatus_enable = slim_false;
        }

        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt  = 0;
    }
    else
    {
        NF_DBG(("CaInfo_RegisterCardStatusHandler: in_argc argument is wrong"));
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
    }

    NF_EXIT_DBG(("CaInfo_RegisterCardStatusHandler"));
    return ret;
}

/*****************************************************************************
*
* Function Name :   CaInfo_RegisterCAStatusHandler
* Description   :   get the smart card status
* Parameters    :   in- instance :
*                   in- in_obj :
*                   in- in_info:
*                   in- in_argc:
*                   in- in_argv:
*                   Out- out_result:
* Changes       :
* Returns       :   slim_int
*                    SLIM_E_OK : if it is succesful
*
*****************************************************************************/
static slim_int
CaInfo_RegisterCAStatusHandler(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret = SLIM_E_OK;

    NF_ENTRY_DBG(("CaInfo_registercastatushandler"));

    if(in_argc == NO_OF_ARGUMENT_IN_REGISTER_CASTATUS)
    {
        if(strcmp((char *)in_argv[0], "true") == 0 )
        {
            NF_DBG(("CaInfo_RegisterCAStatusHandler:ca status handler is registered"));
            f_castatus_enable = slim_true;
        }
        else
        {
            NF_DBG(("CaInfo_RegisterCAStatusHandlerca:status handler is deregistered"));
            f_castatus_enable = slim_false;
        }

        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt  = 0;
    }
    else
    {
        NF_DBG(("CaInfo_RegisterCAStatusHandler: in_argc argument is wrong"));
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
    }
    NF_EXIT_DBG(("CaInfo_registercastatushandler"));
    return ret;

}


static slim_int
CaInfo_getCardStatus(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	UBYTE	card_status	= 0;
	CARD_STATUS_INFO ca_status_info = CARD_ERROR_UNKNOWN;

	NF_DBG(("CaInfo_getCardStatus : Enter"));

	status = ENGAPIVideoguardGetCardStatus(&card_status);
	NF_DBG(("CaInfo_getCardStatus : card_status: 0x%x",card_status));
	if(status == OK)
	{
		switch(card_status)
		{
			case CA_CARD_REMOVED:
			    ca_status_info = CARD_REMOVED;
				break;
			case CA_CARD_READY:
                ca_status_info = CARD_READY;
				break;
			case CA_CARD_FAILURE:
			    ca_status_info = CARD_FAILURE;
				break;
			case CA_CARD_INVALID:
			    ca_status_info = CARD_INVALID;
				break;
			case CA_CARD_CLOSED:
			    ca_status_info = CARD_CLOSED;
				break;
			case CA_CARD_IN_TRANSITION:
                ca_status_info = CARD_IN_TRANSITION;
				break;
			case CA_CARD_INSERTED:
			    ca_status_info = CARD_INSERTED;
				break;
			default:
					NF_DBG(("CaInfo_getCardStatus : Unhandled Case"));
				break;
		}
		NF_DBG(("CaInfo_getCardStatus ret:%d status: %d : Exit", ret, status));
	}

	out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
	out_result->uInt.fInt  = ca_status_info ;
	return ret;
}

static slim_int
CaInfo_getRegionBitStatus(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	UBYTE region_block_count = 0;
	UBYTE region_block_size = 0;
	UBYTE *region_data_block = NULL;
	UBYTE *region_data_byte = NULL;
	USHORT bit_pos = 0;


	NF_DBG(("CaInfo_getGetRegionBitStatus : Enter"));

	bit_pos = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);

	NF_DBG(("CaInfo_getGetRegionBitStatus : bit_pos: %d", bit_pos));

	status = ENGAPIVideoguardGetCARegionBlockProperty(&region_block_count, &region_block_size);

	NF_DBG(("CaInfo_getGetRegionBitStatus : region_block_count: 0x%x, region_block_size: 0x%x", region_block_count, region_block_size));

	if(OK == status)
	{
		if( (region_block_size > 0) && (region_block_count > 0))
		{
			region_data_block = (UBYTE*)NetfrontMemory_Malloc(CA_INFO_CARD_PERSONAL_AREA_A_SIZE);

			if(region_data_block != NULL)
			{
			 	status = ENGAPIVideoguardReadCARegionBlock(CA_INFO_CARD_PERSONAL_AREA_A, region_data_block);

				if(status == OK)
				{
					region_data_byte = region_data_block + (bit_pos/8);
					bit_pos = (bit_pos)% 8;
					out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
					out_result->uInt.fInt = (((*region_data_byte) & (1 << (bit_pos))) >> (bit_pos));
					NF_DBG(("CaInfo_getGetRegionBitStatus: bit_pos: %d is %d", bit_pos, out_result->uInt.fInt));
				}
				else
				{
                    out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
					out_result->uInt.fInt = -1;
					NF_DBG(("CaInfo_getGetRegionBitStatus : ENGAPIVideoguardReadCARegionBlock returned status %d", status));
				}
			    NetfrontMemory_Free(region_data_block);
			}
			else
			{
				ret = SLIM_E_NOMEM;
                out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_result->uInt.fInt = -1;
				NF_DBG(("CaInfo_getGetRegionBitStatus : No Memory"));
			}
		}
		else
		{
            out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_result->uInt.fInt = -1;
			NF_DBG(("CaInfo_getGetRegionBitStatus : Region Block Property Zero"));
		}
	}
	else
	{
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt = -1;
		NF_DBG(("CaInfo_getGetRegionBitStatus : ENGAPIVideoguardGetCARegionBlockProperty returned status %d", status));
	}

	NF_DBG(("CaInfo_getGetRegionBitStatus ret:%d status: %d : Exit", ret, status));
	return ret;
}

static slim_int
CaInfo_getParentalRating(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS  status  =   ERROR;
	slim_int ret  = SLIM_E_OK;
    PERSISTENT_VIDEOGUARD_CONTROL   videoGuardControl   =   {{{{0}}}};

	NF_DBG(("CaInfo_getParentalRating : Enter"));

	status = ENGAPIStorageGetVideoGuardControl(&videoGuardControl);
	if(status == OK)
	{
        out_result->uInt.fInt  = (int)videoGuardControl.parentalRating;
        NF_DBG(("CaInfo_getParentalRating parentalRating: %d",(int)videoGuardControl.parentalRating));

	}
	else
	{
	    out_result->uInt.fInt  = status ;
	}
	out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;

	NF_DBG(("CaInfo_getParentalRating ret:%d status: %d : Exit", ret, status));
	return ret;
}

static slim_int
CaInfo_cardRemoved(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = CARD_REMOVED;
    return SLIM_E_OK;
}

static slim_int
CaInfo_cardInserted(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = CARD_INSERTED;
    return SLIM_E_OK;
}


static slim_int
CaInfo_cardReady(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = CARD_READY;
    return SLIM_E_OK;
}

static slim_int
CaInfo_cardFailure(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = CARD_FAILURE;
    return SLIM_E_OK;
}

static slim_int
CaInfo_cardInvalid(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = CARD_INVALID;
    return SLIM_E_OK;
}

static slim_int
CaInfo_cardClosed(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = CARD_CLOSED;
    return SLIM_E_OK;
}

static slim_int
CaInfo_cardTransition(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = CARD_CLOSED;
    return SLIM_E_OK;
}

static slim_int
CaInfo_cardErrorUnknown(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = CARD_ERROR_UNKNOWN;
    return SLIM_E_OK;
}

static NPError
CaInfo_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
	NPError err = NPERR_NO_ERROR;
	TNDCObjectInfo object;
	TNDCMethodInfo method[CA_INFO_PLUGIN_MAX_API_NO];
	TNDCPropInfo prop[CA_INFO_PLUGIN_PROPERTY_NO];
    slim_pix ndc = slim_pix_nil;

	NF_DBG(("CaInfo_GetValue : Enter"));

	if (variable == NPPVpluginNF3DirectConnect)
	{
		slim_memset(method, 0, sizeof(method));

		method[0].fMethodName = SLIM_T("getCardStatus");
		method[0].fMethodProc = CaInfo_getCardStatus;
		method[0].fUserData   = (slim_opaque)SLIM_T("new getCardStatus");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[0].fCallProcArray = f_ProcArray;
		method[0].fConstructProcArray = slim_nil;
#endif

		method[1].fMethodName = SLIM_T("getSmartCardID");
		method[1].fMethodProc = CaInfo_getSmartCardID;
		method[1].fUserData   = (slim_opaque)SLIM_T("new getSmartCardID");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[1].fCallProcArray = f_ProcArray;
		method[1].fConstructProcArray = slim_nil;
#endif

		method[2].fMethodName = SLIM_T("getCurrentCAStatus");
		method[2].fMethodProc = CaInfo_getCurrentCAStatus;
		method[2].fUserData   = (slim_opaque)SLIM_T("new getCurrentCAStatus");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[2].fCallProcArray = f_ProcArray;
		method[2].fConstructProcArray = slim_nil;
#endif

		method[3].fMethodName = SLIM_T("getRegionBitStatus");
		method[3].fMethodProc = CaInfo_getRegionBitStatus;
		method[3].fUserData   = (slim_opaque)SLIM_T("new getRegionBitStatus");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[3].fCallProcArray = f_ProcArray;
		method[3].fConstructProcArray = slim_nil;
#endif

        method[4].fMethodName = SLIM_T("getParentalRating");
		method[4].fMethodProc = CaInfo_getParentalRating;
		method[4].fUserData   = (slim_opaque)SLIM_T("new getParentalRating");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[4].fCallProcArray = f_ProcArray;
		method[4].fConstructProcArray = slim_nil;
#endif
        method[5].fMethodName = SLIM_T("RegisterCAStatusHandler");
        method[5].fMethodProc = CaInfo_RegisterCAStatusHandler;
        method[5].fUserData   = (slim_opaque)SLIM_T("new RegisterCAStatusHandler");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[5].fCallProcArray = f_ProcArray;
        method[5].fConstructProcArray = slim_nil;
#endif

        method[6].fMethodName = SLIM_T("RegisterCardStatusHandler");
        method[6].fMethodProc = CaInfo_RegisterCardStatusHandler;
        method[6].fUserData   = (slim_opaque)SLIM_T("new RegisterCardStatusHandler");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[6].fCallProcArray = f_ProcArray;
        method[6].fConstructProcArray = slim_nil;
#endif
        method[7].fMethodName = SLIM_T("getCardCheckDigit");
        method[7].fMethodProc = CaInfo_GetCardCheckDigit;
        method[7].fUserData   = (slim_opaque)SLIM_T("new getCardCheckDigit");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[7].fCallProcArray = f_ProcArray;
        method[7].fConstructProcArray = slim_nil;
#endif


        method[8].fMethodName = SLIM_T("getCaStbId");
        method[8].fMethodProc = CaInfo_GetCaStbId;
        method[8].fUserData   = (slim_opaque)SLIM_T("new getCaStbId");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[8].fCallProcArray = f_ProcArray;
        method[8].fConstructProcArray = slim_nil;
#endif

	    slim_memset(prop, 0, sizeof(prop));

		prop[0].fPropName   = SLIM_T("CARD_REMOVED");
		prop[0].fGetterProc = CaInfo_cardRemoved;
		prop[0].fSetterProc = NFPLUGIN_DummySetterProperty;
		prop[0].fUserData   = (slim_opaque)SLIM_T("prop CARD_REMOVED");

		prop[1].fPropName   = SLIM_T("CARD_INSERTED");
		prop[1].fGetterProc = CaInfo_cardInserted;
		prop[1].fSetterProc = NFPLUGIN_DummySetterProperty;
		prop[1].fUserData   = (slim_opaque)SLIM_T("prop CARD_INSERTED");

		prop[2].fPropName   = SLIM_T("CARD_READY");
		prop[2].fGetterProc = CaInfo_cardReady;
		prop[2].fSetterProc = NFPLUGIN_DummySetterProperty;
		prop[2].fUserData   = (slim_opaque)SLIM_T("prop CARD_READY");

		prop[3].fPropName   = SLIM_T("CARD_FAILURE");
		prop[3].fGetterProc = CaInfo_cardFailure;
		prop[3].fSetterProc = NFPLUGIN_DummySetterProperty;
		prop[3].fUserData   = (slim_opaque)SLIM_T("prop CARD_FAILURE");

		prop[4].fPropName   = SLIM_T("CARD_INVALID");
		prop[4].fGetterProc = CaInfo_cardInvalid;
		prop[4].fSetterProc = NFPLUGIN_DummySetterProperty;
		prop[4].fUserData   = (slim_opaque)SLIM_T("prop CARD_INVALID");

		prop[5].fPropName   = SLIM_T("CARD_CLOSED");
		prop[5].fGetterProc = CaInfo_cardClosed;
		prop[5].fSetterProc = NFPLUGIN_DummySetterProperty;
		prop[5].fUserData   = (slim_opaque)SLIM_T("prop CARD_CLOSED");

		prop[6].fPropName   = SLIM_T("CARD_IN_TRANSITION");
		prop[6].fGetterProc = CaInfo_cardTransition;
		prop[6].fSetterProc = NFPLUGIN_DummySetterProperty;
		prop[6].fUserData   = (slim_opaque)SLIM_T("prop CARD_IN_TRANSITION");

		prop[7].fPropName   = SLIM_T("CARD_ERROR_UNKNOWN");
		prop[7].fGetterProc = CaInfo_cardErrorUnknown;
		prop[7].fSetterProc = NFPLUGIN_DummySetterProperty;
		prop[7].fUserData   = (slim_opaque)SLIM_T("prop CARD_ERROR_UNKNOWN");



		slim_memset(&object, 0, sizeof(object));

		object.fMethods    = SLIM_ARRAYSIZE(method);
		object.fMethodList = method;
		object.fUserData   = (slim_opaque)SLIM_T("object userdata");

		object.fProps      = SLIM_ARRAYSIZE(prop);
		object.fPropList   = prop;

        err = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
	}
	else
	{
		err = NPERR_GENERIC_ERROR;
	}
	NF_DBG(("CaInfo_GetValue : err:%d Exit",err));

	return err;
}


static STATUS NotifyCardStatus(void)
{
    slim_bool ret = slim_true;
    STATUS status = STATUS_DEFER_DEFAULT;

#ifdef SLIM_CONFIG_DOM
#ifndef NF_IGNORE_NEW_REGISTRATION_METHOD
    if (f_cardstatus_enable)
#endif
    {
        ret = APA_DispatchEvent(f_CaInfoData.nppInstance, &f_CaInfoData.onCardStatusChange, NULL, 0);
        status = OK;
        NF_DBG(("NotifyCardStatus: ret: %u", ret));
    }
#endif

    return status;
}

static STATUS NotifyCaStatus(void)
{
    slim_bool ret = slim_true;
    STATUS status = STATUS_DEFER_DEFAULT;

#ifdef SLIM_CONFIG_DOM
#ifndef NF_IGNORE_NEW_REGISTRATION_METHOD
    if (f_castatus_enable)
#endif
    {
        ret = APA_DispatchEvent(f_CaInfoData.nppInstance, &f_CaInfoData.onCaStatusChange, NULL, 0);
        status = OK;
        NF_DBG(("NotifyCaStatus: ret: %u", ret));
    }
#endif

    return status;
}
 /*******************************************************************************
  *
  *  Function Name 	: CaInfo_CAStatusChange
  *  Description   	: Invoked when CA System event is received.
  *
  *  Parameters    	: ULONG event
  *				: void* payload
  *
  *  Returns       	: STATUS.
  *
  ******************************************************************************/
STATUS
CaInfo_CAStatusChange(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    NF_ENTRY_DBG(("CaInfo_CAStatusChange"));
    NF_DBG(("CaInfo_CAStatusChange : Enter"));
    NF_DBG(("CaInfo_CAStatusChange : Received Event: 0x%x", event));
    NF_DBG(("CaInfo_CAStatusChange: Input Payload - Card Type = %d, Card Status = %d", \
        ((PL_CA_CARD_STATUS*)payload)->card_type, ((PL_CA_CARD_STATUS*)payload)->card_status));

    if(payload != NULL && (f_CaInfoData.nppInstance))
    {
        switch(event)
        {
            case EV_CA_CARD_STATUS:
                status = NotifyCardStatus();
                break;


            case AP_EV_EPG_RESTRICTION_PARENTAL_RATING:
            case EV_CA_EVENT_VIEWING_STATUS:
               #ifdef SLIM_CONFIG_DOM
                  status = NotifyCaStatus();
               #endif
               break;

            case AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL:
                #ifdef SLIM_CONFIG_DOM
                {
                   PL_BLOCKED_STATUS *tmp = (PL_BLOCKED_STATUS *)payload;
                   if(tmp->blocked == TRUE)
                   {
                      status = NotifyCaStatus();
                   }
                }
                 #endif
                 break;

            default:
                NF_DBG(("CaInfo_CAStatusChange : Unhandled Case: 0x%x", event));
                break;
       }
    }
    NF_EXIT_DBG(("CaInfo_CAStatusChange"));
    return status;
}

 /*******************************************************************************
  *
  *  Function Name 	: NDS_NF_RegisterCaInfo
  *  Description   	: Registers Ca Info plugin with Netfront Engine.
  *
  *  Parameters    	: TNSPlugin *self
  *
  *  Returns       	: Bool.
  *
  ******************************************************************************/
slim_bool NDS_NF_RegisterCaInfo(TNSPlugin *self)
{
	slim_bool ret = slim_false;
	TNSPlugin_Class plugin_class;


	NF_DBG(("NDS_NF_RegisterCaInfo : Enter"));

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	if(self != slim_nil)
	{
		plugin_class.fSize = sizeof(TNSPlugin_Class);
		plugin_class.fFlag = 0;
		plugin_class.fName = String_NewCS(SLIM_T("Cainfo"));
		plugin_class.fDescription  = String_NewCS(SLIM_T("Gets the Ca & CA Info"));
		plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-CaInfo"));
		plugin_class.fSuffixes     = String_NewCS(SLIM_T("Cainfo"));
		plugin_class.fFileOpenName = String_NewCS(SLIM_T("Cainfo"));

		plugin_class.fClassInitProc    = CaInfo_InitializeClass;
		plugin_class.fClassFinProc     = CaInfo_FinalizeClass;
		plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
		plugin_class.fNPPFuncs.version = CA_INFO_PLUGIN_VERSION;

		plugin_class.fNPPFuncs.newp      = CaInfo_New;
		plugin_class.fNPPFuncs.destroy   = CaInfo_Destroy;
		plugin_class.fNPPFuncs.setwindow = CaInfo_SetWindow;
		plugin_class.fNPPFuncs.newstream = slim_nil;

		plugin_class.fNPPFuncs.destroystream = slim_nil;
		plugin_class.fNPPFuncs.asfile        = slim_nil;
		plugin_class.fNPPFuncs.writeready    = slim_nil;

		plugin_class.fNPPFuncs.write    = slim_nil;
		plugin_class.fNPPFuncs.event    = CaInfo_HandleEvent;
		plugin_class.fNPPFuncs.getvalue = CaInfo_GetValue;


		if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
			&& plugin_class.fSuffixes && plugin_class.fFileOpenName)
		{
			if (TNSPlugin_RegisterClass(self, &plugin_class))
			{
				ret = slim_true;
			}
		}
	}
	NF_DBG(("NDS_NF_RegisterCaInfo : ret: %d Exit", ret));
	return ret;
}
#endif /* ENABLE_PLUGING_CA_INFO */


