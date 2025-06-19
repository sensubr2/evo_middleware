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
*  File Name           :  Data2IRD.c                                            *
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
*  $Revision:   1.12  $$Author:   rajeshj  $$Date:   Jun 05 2007 16:12:46  $ *
*                                                                             *
******************************************************************************/


#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "xsignup.h"

/* Core Includes */
#include "apitype.h"
#include "apisienq.h"
#include "apievent.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidev.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Includes */
#include "appbase.h"
#include "states.h"
#include "transportstream.h"
#include "istorage.h"
#include "system.h"
#include "remotebook.h"
#include "biss.h"
#include "data2ird.h"
#include "applog.h"
#include "ppcparams.h"
#include "dvbsim.h"
#include "stream.h"
#include "usermonitoring.h"
#include "purchase.h"
#include "xtvsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "xtvsignup.h"
#include "xtvpush.h"
#include "favourites.h"
#include "onsim.h"
#include "appmgr.h"
#include "networksearch.h"
#include "parental.h"
#include "videoguard.h"
#include "autofav.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvpluggabledevice.h"

#ifdef FEATURE_GIRGIT_MANAGER
#include "girgitmanageradapter.h"
#endif

#ifdef ENABLE_CLOUD_LOGGING
#include "cloud_logger_client.h"
#endif  /* ENABLE_CLOUD_LOGGING  */

/* Infrastructure callback function declaration for native layer */
Data2IRDHandler
    NotifyData2IRDHandler = NULL;

/* Flag for osd language update pending notification to EPG */
static BOOLEAN f_osd_lang_update_notify_pending = FALSE;

extern UBYTE ConvertDVBFecInnerToCoreFecInner(UBYTE fec_inner);

/* generalizing the debug macro for this file */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_DATA2IRD_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* structure to maintain the epg data node */
typedef struct _DATA2IRD_EPG_DATA_NODE
{
   DATA2IRD_EPG_DATA data2ird_epg_data;
   struct _DATA2IRD_EPG_DATA_NODE *next;
}DATA2IRD_EPG_DATA_NODE;

/* Header of the list */
static DATA2IRD_EPG_DATA_NODE *f_epg_data_list = NULL;

/*  OSD Language Update EMM Action ID */
#define OSD_LANG_UPDATE 0x01
/*  Macro for comparing the language */
#define ARE_BOTH_LANGUAGES_SAME(lang1, lang2) (lang1[0] == lang2[0] && lang1[1] == lang2[1] && \
                                                    lang1[2] == lang2[2])
static STATUS HandleClosedUserGroupEpgEMM(_in_ void* payload);
static STATUS HandleUserSettingsUpdateEmm(_in_ UBYTE *payload);
static STATUS ParseUserSettingsUpdateEmm(_in_ UBYTE *payload);
static STATUS HandleOsdLanguageUpdate(_in_ ISO639 *lang);
static STATUS GetOsdLanguage(_out_ ISO639 *language);
static STATUS SetOsdLanguage(_in_ ISO639 language);
static STATUS GetUserSettingsUpdateEmm(_out_ UBYTE *emm_id);
static STATUS SetUserSettingsUpdateEmm(_in_ UBYTE emm_id);

/* This function process DATA2IRD_EPG_DATA_EMM Payload and store in structure */
static void StoreEpgDataPayload(UBYTE *payload,DATA2IRD_EPG_DATA *epg_data);
/* This function create new list node of DATA2IRD_EPG_DATA_EMM */
static STATUS  CreateEPGDataNode(DATA2IRD_EPG_DATA* payload);
/* This function Handle the DATA2IRD_EPG_DATA_EMM*/
static STATUS  HandleEPGData(UBYTE* payload);
/* This function Handle the Middleware action from EMM*/
static STATUS ProcessMiddlewareActionFromEmm(UBYTE *payload);
static STATUS ParseEntryPointIndexUpdateEmm(_in_ UBYTE *payload);
#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
static STATUS HandleQrCodeUpdateEMM(_in_ void* payload);
#endif

void ENGAPISystemRegisterData2IRDHandler (_in_ Data2IRDHandler handler)
{
   EPGE_ENTRY_DBG(("ENGAPISystemRegisterData2IRDHandler"));
   NotifyData2IRDHandler = handler;
   EPGE_EXIT_DBG(("ENGAPISystemRegisterData2IRDHandler"));
}

BOOLEAN ENGAPIData2IRDIsDisplayLanguageChanged (void)
{
    BOOLEAN temp_flag = f_osd_lang_update_notify_pending;

    f_osd_lang_update_notify_pending = FALSE;

    return temp_flag;
}

STATUS Data2IRD_Handler(ULONG event,void *payload)
{
     STATUS status = STATUS_CONTINUE;
     UBYTE      *action_type    = NULL;
#ifdef ENABLE_CLOUD_LOGGING
     CL_Client_Status cl_status = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
#endif   /* ENABLE_CLOUD_LOGGING */

     EPGE_ENTRY_DBG(("Data2IRD_Handler"));

if (payload != NULL)
{
     action_type = (UBYTE *)payload;
     switch(event)
     {
         case EV_NCP_MESSAGE:
         {
           status = Data2IRD_HandleNCPMessage((PL_NCP_MESSAGE*)payload);
           EPGE_DBG(("Data2IRD_Handler[Data2IRD_HandleNCPMessage status %d]",status));
           status = OK;
           break;
         }
        case EV_CA_RAW_DATA_TO_IRD:
        {
            switch(*action_type)
            {
#ifdef FEATURE_REMOTE_BOOKING
                case REMOTE_BOOKING:
                    status = REMOTEBOOK_ProcessRemoteBooking((UBYTE *)payload);
                    EPGE_DBG(("Data2IRD_Handler[REMOTEBOOK_ProcessRemoteBooking status %d] ",
                            status));
                    break;
#endif /* FEATURE_REMOTE_BOOKING */

#ifdef ENABLE_CLOUD_LOGGING
                case CLOUD_LOGGING_ACTION_TYPE:
                    EPGE_DBG(("Data2IRD_Handler[CLOUD_LOGGING_ACTION_TYPE]"));
                    cl_status = CloudloggerClient_notifyEMM_toLogController(payload);
                    /* if cl_status is SUCCESS, then status will remain as STATUS_CONTINUE */
                    /* if cl_status is not SUCCESS, then map status to ERROR */
                    if (CLOUD_LOGGER_CLIENT_STATUS_SUCCESS != cl_status)
                    {
                        status = ERROR;
                    }
                    EPGE_DBG(("Data2IRD_Handler[CloudloggerClient_notifyEMM_toLogController] cl_status:0x%x and status:0x%x",
                            cl_status, status));
                    break;
#endif /* ENABLE_CLOUD_LOGGING */


                case STB_RESET_REQUEST:
                    status = SYSTEM_NotifySTBResetRequest();
                    EPGE_DBG(("Data2IRD_Handler[ SYSTEM_NotifySTBResetRequest status %d]",
                            status));
                    break;

                case GiM_DU_ACTION_TYPE:
#ifdef FEATURE_GIRGIT_MANAGER
                    status = HandleGirgitEvent(event, payload);
#endif
                    EPGE_DBG(("Data2IRD_Handler[ Girgit_HandleDUCfgMessage status %d]",
                            status));
                    break;

                case DU_ACTION_TYPE:
#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
                    status = Girgit_HandleDUCfgMessage(payload);
#elif (defined FEATURE_GIRGIT_MANAGER)
                    status = HandleGirgitEvent(event, payload);
#endif
                    EPGE_DBG(("Data2IRD_Handler[ Girgit_HandleDUCfgMessage status %d]",
                            status));
                    break;

#ifdef FEATURE_BISS
                case BISS_KEY_UPDATE:
                    status = BISS_ProcessBissKeyUpdates((UBYTE *)payload);
                    EPGE_DBG(("Data2IRD_Handler[BISS_ProcessBissKeyUpdates status %d]",
                            status));
                    status = OK;
                    break;
#endif /* FEATURE_BISS */
#if defined(FEATURE_XPUSH)
                case EMM_BLOCK_PURCHASE:
                    status = XTVPUSH_BlockPurchaseHandler((UBYTE *)payload);
                    EPGE_DBG(("Data2IRD_Handler[XTVPUSH_BlockPurchaseHandler status %d] ",
                            status));
                    break;

                case ACTION_TYPE_TARGETTED_PUSH:
                    status = XTVPUSH_ProcessEMMPushRequest((UBYTE *)payload);
                    EPGE_DBG(("Data2IRD_Handler[XTVPUSH_ProcessEMMPushRequest status %d] ",
                            status));
                    break;
#endif
                case EMM_BASED_BOUQUET_OFFSET:
                    status = VIDEOGUARD_HandleBouquetOffsetEMM(payload);
                    EPGE_DBG(("Data2IRD_Handler[VIDEOGUARD_HandleBouquetOffsetEMM() status %d] ",
                            status));
                    break;

			    case BROADCASTER_STARTUP_SERVICE:
					 status = STORAGE_SetStartupService(payload);
				 	 EPGE_DBG(("Data2IRD_Handler: STORAGE_SetStartupService() status = [%d] ",status));
					 break;

			    case ENABLE_IGNORE_BROADCASTER_STARTUP_SERVICE:
					 status = STORAGE_SetStartupServiceOverride(payload);
				 	 EPGE_DBG(("Data2IRD_Handler: STORAGE_SetStartupServiceOverride() status = [%d] ",status));
					 break;
#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
                case PDL_SUSPENDED_ASSETS_QUEUE_CONTROL:
                    status = PURCHASE_HandlePurchaseDenialEMM((UBYTE *)payload);
                    EPGE_DBG(("Data2IRD_Handler[PURCHASE_HandlePurchaseDenialEMM() status %d] ",
                            status));
                    break;
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

                case SUBSCRIPTION_EXPIRATION_ACTION_TYPE:
                    status = VIDEOGUARD_HandleSubscriptionExpirationEMM(payload);
                    EPGE_DBG(("Data2IRD_Handler: VIDEOGUARD_HandleSubscriptionExpirationEMM() status = [%d]",status));
                    break;

#ifdef FEATURE_AUTO_FAVOURITES
                case AUTOFAV_CONFIG_PARAMS:
                    status = AUTOFAVOURITES_ProcessEMM((UBYTE *)payload);
                    EPGE_DBG(("Data2IRD_Handler: AUTOFAVOURITES_ProcessEMM() status = [%d]",status));
                    break;
#endif /* FEATURE_AUTO_FAVOURITES */

                case MENU_ACCESS_CONTROL:
                    status = SYSTEM_HandleMenuAccessControlEMM((UBYTE *)payload);
                    EPGE_DBG(("Data2IRD_Handler: SYSTEM_HandleMenuAccessControlEMM() status = [%d]",status));
                    break;

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
                case E_HDD_USAGE_CONTROL:
                    status = XTVPLUGGABLEDEVICE_HandleDataTransferEMM((UBYTE *)payload);
                    EPGE_DBG(("Data2IRD_Handler: XTVPLUGGABLEDEVICE_HandleDataTransferEMM() status = [%d]",status));
                    break;
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

#ifdef FEATURE_ACCOUNT_BALANCE
                case ACCOUNT_BALANCE_UPDATE_ACTION_TYPE:
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
                    status = VIDEOGUARD_HandleAccountBalanceUpdateEMMEx(payload);
                    EPGE_DBG(("Data2IRD_Handler: VIDEOGUARD_HandleAccountBalanceUpdateEMMEx() status = [%d]",status));
                    break;
#else
                    status = VIDEOGUARD_HandleAccountBalanceUpdateEMM(payload);
                    EPGE_DBG(("Data2IRD_Handler: VIDEOGUARD_HandleAccountBalanceUpdateEMM() status = [%d]",status));
                    break;
#endif
#endif /* FEATURE_ACCOUNT_BALANCE */

                case USER_SETTINGS_UPDATE_EMM:
                    status = HandleUserSettingsUpdateEmm((UBYTE *)payload);
                    EPGE_DBG(("Data2IRD_Handler: HandleUserSettingsUpdateEmm() status = [%d]",status));
                    break;

                 case DATA2IRD_EPG_DATA_EMM:
                   status = HandleEPGData(payload);
                   EPGE_DBG(("Data2IRD_Handler: HandleEPGData() status = [%d]",status));
                   break;
                case RESET_PIN_IN_NVRAM:
                    status = PINMAN_HandleResetPinInNvram(payload);
                    EPGE_DBG(("Data2IRD_Handler: HandleResetPinInNvram() status = [%d]",status));
                    break;
                case EMM_MW_ACTION:
                    status = ProcessMiddlewareActionFromEmm((UBYTE *)payload);
                    EPGE_DBG(("Data2IRD_Handler: ProcessMiddlewareActionFromEmm() status = [%d]",status));
                    break;
                default :
                    EPGE_ERROR_DBG((" Data2IRD_Handler[Unhandled EV_CA_RAW_DATA_TO_IRD] [Action Type =%d]",
                            *action_type));
                    break;
            }
        }
            break;
        default:
            EPGE_ERROR_DBG((" Unhandled event [ event =%d ]",event));
            status = ERROR;
            break;
    }
}
     EPGE_EXIT_DBG(("Data2IRD_Handler"));
     return status;
}

static STATUS ProcessMiddlewareActionFromEmm(_in_ UBYTE *payload)
{
    STATUS status = ERROR;
    EPGE_DBG(("Data2IRD_Handler: ProcessMiddlewareActionFromEmm payload = [0x%X] \n",*payload));
    payload++;

    switch(*payload)
    {
        case UPDATE_ENTRY_POINT_DATA:
        {
            /************************************************
            -------------------------------------------------
            |  Entry point change EMM Payload             |
            -------------------------------------------------
            | ACTION TYPE(1st byte) | Component Identifier(2nd byte) |
            -------------------------------------------------------------------------
            | 0x27                  |      0x5             |
            ************************************************/
            status = ParseEntryPointIndexUpdateEmm(payload);
        }
            break;
    }

    return status;
}

static STATUS ParseEntryPointIndexUpdateEmm(_in_ UBYTE *payload)
{
    STATUS              status                  =   ERROR;
    NVRAM_ENTRY_POINT   old_entry_point         =   {0};
    NVRAM_ENTRY_POINT   new_entry_point         =   {0};
    USHORT              nvram_index             =   0;
    USHORT              command_id              =   0;
    UBYTE               update_flags            =   0;
    UBYTE               bytes_to_skip           =   0;
    UBYTE               roll_off_factor         =   0;
    UBYTE               mod_system              =   0;
    UBYTE               mod_type                =   0;
    UBYTE               lnb_type                =   0;
    UBYTE               syntax_version          =   0;
    UBYTE               modulation_system       =   0;
    UBYTE               transponder_name_length =   0;
    ULONG               symrate_FEC             =   0;
    ULONG               scrambling_seq_index    =   0;
    BOOLEAN             is_emm_applicable       =   FALSE;
    BOOLEAN             is_super_lnb            =   FALSE;
    static USHORT       comm_id_value[EPGE_NV_MAX_ENTRY_POINTS]  =   {0};
    static BOOLEAN      initialization_flag     =   FALSE;
    NVRAM_RESET_SETTINGS resetSettings[E_NV_MAX_ITEM] = {{0}};

    EPGE_ENTRY_DBG(("ParseEntryPointIndexUpdateEmm "));
    /* skip action_type */
    bytes_to_skip = NVRAM_BYTE;
    PAYLOAD_COPY(&(command_id),(payload + bytes_to_skip), bytes_to_skip,NVRAM_SHORT);
    APPBASE_ChangeEndianShort(&(command_id));

    /* Need to add Syntax Version field */
    PAYLOAD_COPY(&(syntax_version),(payload + bytes_to_skip), bytes_to_skip,NVRAM_BYTE);

    if ( ENTRY_POINT_EMM_VERSION_1 == syntax_version )
    {
        /* copy nvram index and LNB values from payload */
        PAYLOAD_COPY(&update_flags, (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);

        nvram_index = (update_flags & ENTRY_POINT_INDEX_OFFSET);
        lnb_type    = (update_flags & LNB_OFFSET)>>5;

        /* Check whether EMM received for super LNB or not */
        if (OK == STORAGE_IsSuperLNBModeActive(&is_super_lnb))
        {
            if (LNB_TYPE_ALL == lnb_type)
            {
                is_emm_applicable = TRUE;
            }
            else if ((LNB_TYPE_SUPERLNB == lnb_type) && (TRUE == is_super_lnb))
            {
                is_emm_applicable = TRUE;
            }
            else if ((LNB_TYPE_UNIVERSAL_SATCR == lnb_type) && (FALSE == is_super_lnb))
            {
                is_emm_applicable = TRUE;
            }
        }

        if ((TRUE == is_emm_applicable) && (nvram_index < EPGE_NV_MAX_ENTRY_POINTS))
        {
            if (FALSE == initialization_flag)
            {
                memset (comm_id_value, 0xFFFF, sizeof (comm_id_value));
                initialization_flag = TRUE;
            }

            if(command_id == comm_id_value[nvram_index])
            {
               EPGE_DBG(("ERROR:ParseEntryPointIndexUpdateEmm cannot repeat same command command_id = %d, comm_id_value = %d nvram_index = %d",command_id,comm_id_value[nvram_index], nvram_index));
               return ERROR;
            }
            status = STORAGE_API_GetEntryPoint(&old_entry_point,nvram_index);
            if (OK == status)
            {
                EPGE_DBG((" ***********************************OLD ENTRY POINT DATA ********************************************************* "));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm STORAGE_API_GetEntryPoint status = %d ",status));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm frequency = %x ",old_entry_point.tuning_data.network.satellite.frequency));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm FEC inner = %x",old_entry_point.tuning_data.network.satellite.FEC_inner));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm modulation = %x",old_entry_point.tuning_data.network.satellite.modulation));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm orbital_position =%x ",old_entry_point.tuning_data.network.satellite.orbital_position));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm polarisation = %x ",old_entry_point.tuning_data.network.satellite.polarisation));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm symbol_rate = %x ",old_entry_point.tuning_data.network.satellite.symbol_rate));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm west_east_flag = %x ",old_entry_point.tuning_data.network.satellite.west_east_flag));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm Satellite Name = %s ",old_entry_point.satellite_name));
                EPGE_DBG(("\n ******************************************************************************************** "));

                /* copy frequency from payload */
                PAYLOAD_COPY(&(new_entry_point.tuning_data.network.satellite.frequency),(payload + bytes_to_skip), bytes_to_skip,NVRAM_LONG);
                APPBASE_ChangeEndianLong(&(new_entry_point.tuning_data.network.satellite.frequency), sizeof(ULONG));

                /* copy orbital position from payload */
                PAYLOAD_COPY(&(new_entry_point.tuning_data.network.satellite.orbital_position),(payload + bytes_to_skip), bytes_to_skip,NVRAM_SHORT);
                APPBASE_ChangeEndianShort(&(new_entry_point.tuning_data.network.satellite.orbital_position));

                /*copy transponder parameters from payload*/
                PAYLOAD_COPY(&update_flags,(payload + bytes_to_skip), bytes_to_skip,NVRAM_BYTE);

                /*copy polarization from payload */
                new_entry_point.tuning_data.network.satellite.polarisation = update_flags & POLARIZATION_OFFSET;

                /*Compute modulation. modulation equals to 2 bits roll off ,1 bit modulation system,2 bit modulation type */
                roll_off_factor = ((update_flags & ROLL_OFF_FACTOR_OFFSET)>>4);
                mod_system = ((update_flags & MOD_SYS_OFFSET)>>6);
                mod_type = ((update_flags & MOD_TYPE_OFFSET)>>2);
                new_entry_point.tuning_data.network.satellite.modulation = (roll_off_factor << 3 ) | (mod_system << 2 ) | (mod_type);

                /*copy west_east flag from palyoad*/
                new_entry_point.tuning_data.network.satellite.west_east_flag = (update_flags & WEST_EAST_FLAG_OFFSET)>>7;

                /*copy symbol rate and FEC from payload  */
                PAYLOAD_COPY(&symrate_FEC,(payload + bytes_to_skip), bytes_to_skip,NVRAM_LONG);
                APPBASE_ChangeEndianLong(&symrate_FEC, sizeof(ULONG));

                new_entry_point.tuning_data.network.satellite.symbol_rate = (symrate_FEC & SYMBOL_RATE_OFFSET)>>4;
                new_entry_point.tuning_data.network.satellite.FEC_inner = ConvertDVBFecInnerToCoreFecInner((symrate_FEC & FEC_INNER_OFFSET));

                /*copy modulation systems from payload*/
                PAYLOAD_COPY(&modulation_system,(payload + bytes_to_skip), bytes_to_skip,NVRAM_BYTE);

                /*copy scrambling sequence index and input stream identifier from payload*/
                PAYLOAD_COPY(&scrambling_seq_index,(payload + bytes_to_skip), bytes_to_skip,NVRAM_LONG);
                APPBASE_ChangeEndianLong(&scrambling_seq_index, sizeof(ULONG));

                /*copy transponder name length from payload*/
                PAYLOAD_COPY(&transponder_name_length,(payload + bytes_to_skip), bytes_to_skip,NVRAM_BYTE);
                if (0 != transponder_name_length)
                {
                    if (EPGE_NV_MAX_SATELLITE_NAME < transponder_name_length )
                    {
                        transponder_name_length = EPGE_NV_MAX_SATELLITE_NAME;
                    }
                    /*copy transponder name from payload  */
                    memset((char*)new_entry_point.satellite_name, 0, EPGE_NV_MAX_SATELLITE_NAME);
                    PAYLOAD_COPY((char*)new_entry_point.satellite_name, (payload + bytes_to_skip), bytes_to_skip, transponder_name_length);
                }
                else
                {
                    memcpy(new_entry_point.satellite_name,old_entry_point.satellite_name,EPGE_NV_MAX_SATELLITE_NAME);
                }

                EPGE_DBG((" *************************************NEW ENTRY POINT DATA******************************************************* "));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm syntax_version =%d command_id = %d",syntax_version, command_id));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm nvram_index =%d ",nvram_index));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm lnb_type =%d ",lnb_type));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm frequency = %x ",new_entry_point.tuning_data.network.satellite.frequency));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm FEC inner = %x",new_entry_point.tuning_data.network.satellite.FEC_inner));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm modulation = %x",new_entry_point.tuning_data.network.satellite.modulation));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm orbital_position =%x ",new_entry_point.tuning_data.network.satellite.orbital_position));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm polarisation = %x ",new_entry_point.tuning_data.network.satellite.polarisation));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm symbol_rate = %x ",new_entry_point.tuning_data.network.satellite.symbol_rate));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm west_east_flag = %x ",new_entry_point.tuning_data.network.satellite.west_east_flag));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm transponder_name_length =%d ",transponder_name_length));
                EPGE_DBG((" ParseEntryPointIndexUpdateEmm transponder_name =%s ",new_entry_point.satellite_name));
                EPGE_DBG((" ********************************************************************************************* "));

                old_entry_point._inuse_and_checksum = 0;
                if(memcmp(&old_entry_point,&new_entry_point,sizeof(NVRAM_ENTRY_POINT)) != 0) 
                {
                    status = STORAGE_API_PutEntryPoint (&new_entry_point, nvram_index);

                    if(OK == status)
                    {
                        if(nvram_index == CLIENT_DefaultStartupEntryPointIndex())
                        {
                            resetSettings[0].reset_item_id = E_NV_GENERAL_SETTINGS;
                            resetSettings[0].field_reset_mask = E_NV_GS_ENTRY_POINT_FIELD_MASK;
                            status = ENGAPIStorageResetSettings(resetSettings);
                        }
                        EPGE_DBG((" ParseEntryPointIndexUpdateEmm command_id = %d, comm_id_value = %d ",command_id,comm_id_value[nvram_index]));
                    }
                }
                else
                {
                    EPGE_DBG(("ParseEntryPointIndexUpdateEmm EMM already present in NVRAM"));
                    status = OK;
                }
            }
            comm_id_value[nvram_index] = command_id;/*So that same command is not executed again. TO avoid NVRAM writes*/
        }
        else
        {
            EPGE_DBG(("ParseEntryPointIndexUpdateEmm this emm is not applicable to process"));
            status = OK;
        }
    }

    EPGE_DBG(("ParseEntryPointIndexUpdateEmm status[%d]", status));
    EPGE_EXIT_DBG(("ParseEntryPointIndexUpdateEmm "));
    return status;
}

STATUS Data2EPG_Handler(ULONG event,void *payload)
{
	 STATUS status = STATUS_CONTINUE;
	 UBYTE* payload_data = (UBYTE*)payload;
     EPGE_ENTRY_DBG(("Data2EPG_Handler"));

    switch(event)
    {
        case EV_CA_RAW_DATA_TO_EPG:

            switch(payload_data[ACTION_PAYLOAD])
            {
    #ifdef FEATURE_IP_PDL
                case PDL_EPG_SETTINGS:
				EPGE_DBG(("Data2EPG_Handler [PDL_EPG_SETTINGS]"));
                    switch(payload_data[EPG_SETTING_PAYLOAD])
                    {
                        case PPC_ACTION_TYPE:
                            status = PPCParams_HandlerRawDataMessage((void*)payload);
                        EPGE_DBG(("Data2EPG_Handler [PPCParams_HandlerRawDataMessage status %d]",status));
                            break;

                        default:
                    EPGE_ERROR_DBG((" Unhandled payload_data[EPG_SETTING_PAYLOAD =%d]",payload_data[EPG_SETTING_PAYLOAD]));
                            break;
                    }
                    break;
    #endif
                case EPG_SERVICE_BLOCKING:
                    status = USERMONITORING_ServiceBlockEMMHandler((void*)payload_data);
                EPGE_DBG(("Data2EPG_Handler [USERMONITORING_ServiceBlockEMMHandler status %d] ",status));
                    break;

                case PREPAID_SERVICE_EXPIRATION:
                    status = VIDEOGUARD_HandlePrepaidServiceExpirationEMM(payload);
                    EPGE_DBG(("Data2EPG_Handler: VIDEOGUARD_HandlePrepaidServiceExpirationEMM status = %d", status));
                    status = OK;
                    break;

                case CUG_EPG_GROUP_ID:
                    status = HandleClosedUserGroupEpgEMM(payload);
                    EPGE_DBG(("Data2EPG_Handler: HandleClosedUserGroupEpgEMM status = %d", status));
                    break;
#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
                case QR_CODE_CALLBACK_STATUS:
                    status = VIDEOGUARD_HandleQRCodeCallbackEMM(payload);
                    EPGE_DBG(("Data2EPG_Handler: VIDEOGUARD_HandleQRCodeCallbackEMM status = %d", status));
                    break;
#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
                case QR_CODE_URL_UPDATE:
                    status = HandleQrCodeUpdateEMM(payload);
                    EPGE_DBG(("Data2EPG_Handler: QR_CODE_URL_UPDATE status = %d", status));
                    break;
#endif /* FEATURE_GENERIC_QR_CODE_SUPPORT */
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */
                case EPG_PARAMS_EPG_DISK_FORMAT:
                    status = SYSTEM_NotifySTBDiskFormatRequest();
                    EPGE_DBG(("Data2EPG_Handler: SYSTEM_NotifySTBDiskFormatRequest status = %d", status));
                    /*EPG_PARAMS_EPG_DISK_FORMAT comes with payload as 1 Byte.
                    The payload byte says whether to format the disk Immediately or after reboot.
                    We do not need this feature in Viasat, since in Viasat we need to format immediately.
                    But if some project needs the Requirement of format later...
                    then that project needs to enhance the parsing of Payload.*/
                    break;
                case EPG_PARAMS_FACTORY_RESET:
                    /* the payload data is not decided and the payload data is reserved for Future */
                    status = SYSTEM_NotifySTBFactoryResetRequest();
                    EPGE_DBG(("Data2EPG_Handler: SYSTEM_NotifySTBFactoryResetRequest status = %d", status));
                    break;
                case EPG_PARAMS_FORCE_TUNE:
                    status = Data2IRD_HandleEPGParamMessage(payload);
                    EPGE_DBG(("Data2EPG_Handler: Data2IRD_HandleEPGParamMessage status = %d", status));
                    break;
                case EPG_PARAMS_IP_RENEWAL:
                    status = STORAGE_HandleIPRenewal();
                    EPGE_DBG(("Data2EPG_Handler: STORAGE_HandleIPRenewal status = %d", status));
                break;
                case EPG_PARAMS_SKIP_APP_LAUNCH_VERIFICATION:
                   status = SYSTEM_HandleByPassAuthCheckForOttAppLaunch(payload);
                   EPGE_DBG(("Data2EPG_Handler: SYSTEM_HandleByPassAuthCheckForOttAppLaunch status = %d", status));
                   break;
                default:
                EPGE_ERROR_DBG((" Data2EPG_Handler[Unhandled EV_CA_RAW_DATA_TO_EPG][Action Type %d]",payload_data[ACTION_PAYLOAD]));
                    break;
            }
            break;
    }
      EPGE_EXIT_DBG(("Data2EPG_Handler"));
    return status;
}

STATUS DATA2IRD_NotifyEPG(_in_ DATA2IRD_TYPE type)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("DATA2IRD_NotifyEPG"));

    if(NotifyData2IRDHandler != NULL)
    {
        NotifyData2IRDHandler(type);
        status = OK;
    }
    else
    {
        if(type == DATA2IRD_OSD_LANGUAGE_UPDATE)
        {
            f_osd_lang_update_notify_pending = TRUE;
            status = OK;
        }
        EPGE_ERROR_DBG(("DATA2IRD_NotifyEPG : Handler is NULL"));
    }
    EPGE_EXIT_DBG(("DATA2IRD_NotifyEPG: status [%d]",status));

    return status;
}

static STATUS HandleClosedUserGroupEpgEMM(void* payload)
{
    UBYTE *data = (UBYTE *)payload;
    STATUS status = ERROR;
    UBYTE groupInfo[EPGE_NV_MAX_CUG_INFO_LENGTH + 1] = {0};

    if (NULL != data)
    {
        status = ENGAPIStorageGetCUGGroupInfo((UBYTE *)&groupInfo);
        /* Payload is given to EPG which will send to HTTP Server */
        if ((OK == status) && (memcmp((data + PAYLOAD_START_BYTE),&groupInfo,EPGE_NV_MAX_CUG_INFO_LENGTH) != 0))
        {
            status = STORAGE_SetCUGGroupInfo((data + PAYLOAD_START_BYTE));
            EPGE_DBG(("HandleClosedUserGroupEpgEMM: EMM updated status[%d]", status));
        }
    }

    return status;
}

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
static STATUS HandleQrCodeUpdateEMM(_in_ void* payload)
{
    UBYTE      *data                              = (UBYTE *)payload;
    STATUS     status                            = ERROR;
    UBYTE      Url[EPGE_MAX_QRCODE_URL_LEN + 1]  = {0};
    NVRAM_QRCODE_URL_INFO nv_url_info       = {0};
    UBYTE      bytes_to_skip        =   0;
    UBYTE      url_length            =   0;

    /************************************************
       -------------------------------------------------
       |  QRCODE URL  Update EMM Payload               |
       -------------------------------------------------
       | ACTION TYPE | Length | URL Data |
       -------------------------------------------------
       | Action Type 0x96                              |
       | URL Length                                    |
       | URL Data                                      |
       |                                               |
       ************************************************/

    if (NULL != data)
    {
        /* skip action_type */
        bytes_to_skip = PAYLOAD_START_BYTE;
        PAYLOAD_COPY(&(url_length),(data + bytes_to_skip), bytes_to_skip,NVRAM_BYTE);
        if (url_length > EPGE_MAX_QRCODE_URL_LEN)
        {
            url_length = EPGE_MAX_QRCODE_URL_LEN;
        }
        memcpy(nv_url_info.url, data+bytes_to_skip, url_length);

        status = STORAGE_API_PutQrcodeURL(&nv_url_info);
        EPGE_DBG(("HandleQrCodeUpdateEMM: EMM updated status[%d]", status));

    }

    return status;
}
#endif

static STATUS HandleUserSettingsUpdateEmm(_in_ UBYTE *payload)
{
    STATUS status = ERROR;
    UBYTE emm_id = 0;
    UBYTE box_emm_id = 0;

    /************************************************
    -------------------------------------------------
    |  User Settings Update EMM Payload             |
    -------------------------------------------------
    | ACTION TYPE | EMM ID | Sub-Action Type | Data |
    -------------------------------------------------
    | Action Type 0x9B                              |
    | EMM ID 0 - 255                                |
    | Sub Action Type       0x01 OSD_LANG_UPDATE    |
    |                       Data 3 Bytes (ISO Lang) |
    ************************************************/

    payload++;
    emm_id = *payload;
    payload++;

    status = GetUserSettingsUpdateEmm(&box_emm_id);

    if (status == OK)
    {
        EPGE_DBG(("HandleUserSettingsUpdateEmm: Emm_id is %d and box_emm_id is %d",
            emm_id, box_emm_id));

        if (emm_id != box_emm_id)
        {
            status = ParseUserSettingsUpdateEmm(payload);
            status |= SetUserSettingsUpdateEmm(emm_id);
        }
    }

    return status;
}

static STATUS ParseUserSettingsUpdateEmm(_in_ UBYTE *payload)
{
    STATUS status = ERROR;

    switch (*payload)
    {
        case OSD_LANG_UPDATE:
            EPGE_DBG(("ParseUserSettingsUpdateEmm: OSD_LANG_UPDATE"));
            status = HandleOsdLanguageUpdate((ISO639 *)++payload);
        break;

        default:
            status = ERROR;
    }

    EPGE_DBG(("ParseUserSettingsUpdateEmm: status = %d", status));

    return status;
}

static STATUS HandleOsdLanguageUpdate(_in_ ISO639 *lang)
{
    STATUS status = ERROR;
    ISO639 box_language = {{0}};

    status = GetOsdLanguage(&box_language);

    if (status == OK)
    {
        EPGE_DBG(("HandleOsdLanguageUpdate: Box Language is %c%c%c and"
            "Received Language is %c%c%c",
            box_language.lang[0], box_language.lang[1],box_language.lang[2],
            lang->lang[0], lang->lang[1],lang->lang[2]));

        if (ARE_BOTH_LANGUAGES_SAME(box_language.lang, lang->lang) == FALSE)
        {
            status = SetOsdLanguage(*lang);

            if (status == OK)
            {
                DATA2IRD_NotifyEPG(DATA2IRD_OSD_LANGUAGE_UPDATE);
            }
        }
    }

    EPGE_DBG(("HandleOsdLanguageUpdate: status = %d", status));

    return status;
}

static STATUS GetUserSettingsUpdateEmm(_out_ UBYTE *emm_id)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    status = STORAGE_GetGeneralSettingsEx(&general_settings_ex);

    if (status == OK)
    {
        *emm_id = general_settings_ex.user_settings_update_emm_id;
    }

    EPGE_DBG(("GetUserSettingsUpdateEmm: status = %d", status));

    return status;
}

static STATUS SetUserSettingsUpdateEmm(_in_ UBYTE emm_id)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    status = STORAGE_GetGeneralSettingsEx(&general_settings_ex);

    if (status == OK)
    {
        general_settings_ex.user_settings_update_emm_id = emm_id;
        status = STORAGE_PutGeneralSettingsEx(&general_settings_ex);
    }

    EPGE_DBG(("SetUserSettingsUpdateEmm: status = %d", status));

    return status;
}

static STATUS GetOsdLanguage(_out_ ISO639 *box_language)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    status = STORAGE_GetGeneralSettings(&general_settings);

    if (status == OK)
    {
        *box_language = general_settings.box_language;
    }

    EPGE_DBG(("GetOsdLanguage: status = %d", status));

    return status;
}

static STATUS SetOsdLanguage(_in_ ISO639 language)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    status = STORAGE_GetGeneralSettings(&general_settings);

    if (status == OK)
    {
        general_settings.box_language = language;

        status = STORAGE_PutGeneralSettings(&general_settings);
    }

    EPGE_DBG(("SetOsdLanguage: status = %d", status));

    return status;
}


/*******************************************************************************
*
*  Function Name : StoreEpgDataPayload
*  Description   : Payload data need to store in structure
*
*
*  Parameters    : IN-Paylod byte array out-DATA2IRD_EPG_DATA structure
*
*  Changes       : NOTHING.
*  Returns       : void
*
******************************************************************************/
static void StoreEpgDataPayload(UBYTE *payload,DATA2IRD_EPG_DATA *epg_data)
{
    payload+=sizeof(UBYTE); /* Ignoring the action type */
    epg_data->comp_id = *payload;
    payload+=sizeof(UBYTE);
    epg_data->comp_action_type = *payload;
    payload+=sizeof(UBYTE);
    epg_data->data_length = *payload;
    payload+=sizeof(UBYTE);
    epg_data->data = payload;
}

/*******************************************************************************
*
*  Function Name : HandleEPGData
*  Description   :
*  Step-1 - Only if the EPG handler is registerd or if handler is not registerd and iTV is up, this
*           Data2IRD data will get store in Link List. Else not storing anything in the list.
*  Step-2 - Convert the Payload Data into structure DATA2IRD_EPG_DATA
*  Step-3 - Traverse in the link list to find the matching sub component action type Node
*  Step-4 - If the Node is found copy the data Byte array into the list
*  Step-5 - If match is not found ,then need to create the new Node of link list by calling method CreateEPGDataNode
*  Step-6 - If the creation of Node Successfull . Then notify it to EPG through registered Handler for EMM
*           DATA2IRD_EPG_DATA_EMM
*  Parameters    :  .In- Payload - contain the complete EMM data
*
*  Returns       : STATUS OK if  Payload get stored in the List successfully else NOT_OK
*
******************************************************************************/
static STATUS HandleEPGData(UBYTE* payload)
{
    DATA2IRD_EPG_DATA_NODE *temp_list = f_epg_data_list;
    DATA2IRD_EPG_DATA data_payload = {0,};
    BOOLEAN is_datanodepresent = FALSE;
    STATUS status = NOT_OK;

    if ((NotifyData2IRDHandler != NULL) ||
      (ENGAPIStatesGetApplicationType() != A_EPG))
    {
        StoreEpgDataPayload(payload ,&data_payload);
        while(temp_list != NULL)
        {
            if(temp_list->data2ird_epg_data.comp_action_type == data_payload.comp_action_type)
            {
                EPGE_DBG(("HandleEPGData : Node found need to update data"));
                is_datanodepresent = TRUE;
                status = OK;
                if(data_payload.data_length != temp_list->data2ird_epg_data.data_length)
                {
                    EPGE_DBG(("HandleEPGData : Reallocate the data, as there is mismatch in the size"));
                    temp_list->data2ird_epg_data.data = (UBYTE *)APIRealloc(temp_list->data2ird_epg_data.data, data_payload.data_length);
                }
                memcpy(temp_list->data2ird_epg_data.data,data_payload.data,data_payload.data_length);
                break;
            }
            temp_list = temp_list->next;
        }
        if(is_datanodepresent == FALSE)
        {
            status = CreateEPGDataNode(&data_payload);
        }
        if(OK == status)
        {
            DATA2IRD_NotifyEPG(DATA2IRD_EPG_DATA_UPDATE);
        }
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : CreateEPGDataNode
*  Description   : For new EMM arrival it will create the new node and add
*                : in the end of the list . And update the header pointer
*                : Two time APIMalloc will be called. First to allocate memory for the List Node
*                : Second  APIMalloc will be called to allocate the memory for the UBYTE array to copy the payload data
*  Parameters    : In-Param -payload contain structure DATA2IRD_EPG_DATA
*  Returns       : STATUS OK if Node get created succesfully
*                : If memory allocation fail for Node creation freeing up the else NOT_OK
*
*
******************************************************************************/
static STATUS  CreateEPGDataNode(DATA2IRD_EPG_DATA* payload)
{
    DATA2IRD_EPG_DATA_NODE *new_node = NULL;
    STATUS status = OK;

    new_node = (DATA2IRD_EPG_DATA_NODE *)APIMalloc(sizeof(DATA2IRD_EPG_DATA_NODE));
    if(new_node != NULL)
    {
        memset(new_node,0,sizeof(DATA2IRD_EPG_DATA_NODE));
        new_node->data2ird_epg_data.comp_id = payload->comp_id;
        new_node->data2ird_epg_data.comp_action_type = payload->comp_action_type;
        new_node->data2ird_epg_data.data_length = payload->data_length;
        new_node->next = NULL;

        EPGE_DBG(("CreateEPGDataNode:  comp_action_type %d ,data_length %d",
          new_node->data2ird_epg_data.comp_action_type,
          new_node->data2ird_epg_data.data_length));

        if(payload->data_length == 0)
        {
            EPGE_DBG(("CreateEPGDataNode : There is no data to store"));
        }
        else
        {
            new_node->data2ird_epg_data.data = (UBYTE *)APIMalloc(payload->data_length);
            if(new_node->data2ird_epg_data.data != NULL)
            {
                memcpy(new_node->data2ird_epg_data.data,payload->data,payload->data_length);
            }
            else
            {
                EPGE_ERROR_DBG(("CreateEPGDataNode : Requested memory of size %u not available",payload->data_length));
                /* Free the memory of link list node*/
                APIFree(new_node);
                new_node = NULL;
                status = NOT_OK;
            }
        }

        if(OK == status)
        {
            EPGE_DBG(("CreateEPGDataNode : Add the node in the start of the list"));
            new_node->next = f_epg_data_list;
            f_epg_data_list = new_node;
        }
    }
    else
    {
        status = NOT_OK;
        EPGE_ERROR_DBG(("CreateEPGDataNode : Requested memory not available"));
    }

    return status;
}

/*******************************************************************************
*
*  Function Name : ENGAPI_Data2IrdGetEpgDataPayload
*  Description   : It will return the first Node in the list
*
*  Parameters    :  In/out- Param: data2ird_epg_data
*
*  Changes       : NOTHING.
*  Returns       : STATUS OK if able to read node from the list
*
*
******************************************************************************/
STATUS ENGAPIData2IrdGetEpgDataPayload(DATA2IRD_EPG_DATA **data2ird_epg_data)
{
    STATUS status = NOT_OK;

    if(f_epg_data_list != NULL)
    {
        *data2ird_epg_data = &(f_epg_data_list->data2ird_epg_data);
        status = OK;
    }

    EPGE_DBG(("ENGAPI_Data2IrdGetEpgDataPayload : returned the status: %d", status));
    return status;
}

/*******************************************************************************
*
*  Function Name : ENGAPI_Data2IrdGetEpgDataListSize
*  Description   : It will return the size of the list
*
*  Parameters    :  NO.
*
*  Changes       : NOTHING.
*  Returns       : Size of the list      *
*
******************************************************************************/
USHORT ENGAPIData2IrdGetEpgDataListSize()
{
    USHORT size = 0;
    DATA2IRD_EPG_DATA_NODE *temp_list = f_epg_data_list;
    for(size=0; temp_list != NULL; size++)
    {
        temp_list = temp_list->next;
    }
    EPGE_DBG(("ENGAPI_Data2IrdGetEpgDataListSize : returned the size: %d", size));
    return size;
}

/*******************************************************************************************
*
*  Function Name : ENGAPI_Data2IrdFreeEpgDataPayload
*  Description   : It will Free the first Node in the list and then update the Header Pointer
*
*  Parameters    :  NO
*  Returns       : STATUS OK if it able to free the Node
*
*
*******************************************************************************************/
STATUS ENGAPIData2IrdFreeEpgDataPayload()
{
    STATUS status = NOT_OK;
    DATA2IRD_EPG_DATA_NODE *temp_list = f_epg_data_list;
    if(temp_list != NULL)
    {
        /* Moving the head pointer to next node */
        f_epg_data_list = f_epg_data_list->next;
        APIFree(temp_list->data2ird_epg_data.data);
        temp_list->data2ird_epg_data.data= NULL;
        APIFree(temp_list);
        temp_list = NULL;
        status = OK;
    }

    EPGE_DBG(("ENGAPI_Data2IrdFreeEpgDataPayload : returned the status: %d", status));
    return status;
}
