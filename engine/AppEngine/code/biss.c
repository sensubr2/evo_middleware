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
*  Task/Module Name    :                                                      *
*  File Name           :  BISS.C                                              *
*  Author              :  Baskar A                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Biss                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   baskara  $$Date:   Aug 27 2007 15:57:08  $ *
*                                                                             *
******************************************************************************/
#ifdef STBS
/* System common headers */
#include <string.h>             /* To remove error C2183: translation unit is empty */
#endif

#ifdef FEATURE_BISS

/* standard library */
#include "stdint.h"
#include "string.h"
#include "stdbool.h"

/* Core Includes */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
/*LPS*/
#include "lpsapi_util.h"
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
/*PPM*/
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#endif

/* AppEngine Includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "favourites.h"
#include "onsim.h"
#include "stream.h"
#include "biss.h"
#include "data2ird.h"
#include "applog.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "context.h"
#include "autofav.h"
#include "profile.h"
#include "blocked.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "ppm.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_BISS_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

UBYTE	g_biss_comp_id = INVALID_COMP_ID;

/********* Static variable declarations *******/

/* State machine to store the BISS service info */
static BISS_SERVICE_INFO f_biss_service_state;

static UBYTE f_invalid_biss_word[EPGE_NV_MAX_BISS_WORD_LENGTH];

static BISSStatusHandler f_statusHandler = NULL;


/******** Static Function declarations *******/
static void NotifyBISSStatus(_in_ BISS_STATUS status);

static STATUS ProcessBissWordsForDecodingService(_in_ STREAM_TYPE stream_type,_in_ XCONNECTION xconnection,
    _in_ USHORT nvram_index, _in_ BOOLEAN notify);

static BOOLEAN FindBissConfigInNVRAM(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,
    _in_ BISS_CONFIG_DATA *biss_config,_out_ USHORT *nvram_index);

static STATUS AddBissService(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,_in_ BISS_CONFIG_DATA *biss_config,_in_ USHORT remaining_biss_keys);

static STATUS DeleteBissService(_in_ NVRAM_BISS_CONFIG *nvram_biss_config, _in_ BISS_CONFIG_DATA *biss_config);

static STATUS ApplyBissSessionWord(_in_ BISS_CONFIG_DATA *biss_config, _out_ BOOLEAN* is_catalog_to_be_updated, _out_ BOOLEAN *is_recording_serv_updated);

static void UpdateBissDataInCatalog(_in_ BOOLEAN *is_recording_service_updated);

static STATUS ResetBISSConfigInNVRAM(void);

static STATUS UpdateServiceInNVRAM(_in_ EMM_BISS_CONFIG *emm_biss_config, _in_ USHORT num_keys_in_emm);

static BOOLEAN CompareBissWords(_in_ UBYTE *biss_word1,_in_ UBYTE *biss_word2);

/* Biss Recording functions */
static STATUS SetBissWordsInCatalog(_in_ SERVICE_REF *biss_serv_ref,_in_ LOCATOR *xtv_locator);

static STATUS GetBissWordFromCatalog(_in_ XPROGRAM_ID rec_prog_id,_in_ UBYTE *biss_word,
    _in_ USHORT word_index);

static BOOLEAN IsBissRecordingService(_in_ SERVICE_REF *serv_ref,_in_ XCONNECTION xconn);

static void SetBissRecordingServiceInfo(_in_ SERVICE_REF *serv_ref,_in_ XCONNECTION xconn);

static STATUS CommitBissEntriesToNVRAM(_in_ BISS_CONFIG_LIST *biss_config_list);

static STATUS GetBISSEntriesFromNVRAM(_in_out_ BISS_CONFIG_LIST *biss_config_list);

static void CopyBISSConfigToNVRAMCache(_out_ NVRAM_BISS_CONFIG *nvram_biss_config,_in_ BISS_CONFIG_DATA *biss_config);

static void ReTryDescramblingWithNewCommitedBissKeys(void);

#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
static STATUS GetDefaultBrodcasterKey(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,
                                                _in_out_ USHORT *nv_index,_out_ UBYTE *biss_word);

static STATUS GetDefaultMDUKey(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,
                                        _in_out_ USHORT *nv_index,_out_ UBYTE *biss_word);

static STATUS GetBissWordFromNVRAMForRecording(_in_ SERVICE_REF *serv_ref, _out_ UBYTE *biss_word, USHORT *nv_index);
#endif

static BOOLEAN IsBISSWordAvailableInCatalog(UBYTE *biss_word,UBYTE *catalog_data,USHORT catalog_index);
static STATUS GetServiceSpecificKey(_in_ SERVICE_REF *serv_ref,_in_ NVRAM_BISS_CONFIG *nvram_biss_config,
                                                        _in_out_ USHORT *nv_index,_out_ UBYTE *biss_word);


/************************************************************************/
/*                      BISS Functions Exposed                           */
/************************************************************************/

/* Registers a handler function for receiving BISS messages. Application will
   be notified only if this is registered. */
void ENGAPIBISSRegisterBISSStatusHandler(_in_ BISSStatusHandler handler)
{
    EPGE_ENTRY_DBG((" ENGAPIBISSRegisterBISSStatusHandler "));

    EPGE_DBG(("ENGAPIBISSRegisterBISSStatusHandler for handler = %u ",handler));
    f_statusHandler = handler;

    EPGE_EXIT_DBG((" ENGAPIBISSRegisterBISSStatusHandler "));

}


void
    BISS_RegisterForXDebug()
    {
        EPGE_ENTRY_DBG((" BISS_RegisterForXDebug "));
        APPDebugRegisterCompXDebug("BISS:EPGE", &g_biss_comp_id);
        EPGE_EXIT_DBG((" BISS_RegisterForXDebug "));
    }


/* Function to initialize unitialized global variables */
void BISS_InitGlobals(void)
{
    EPGE_ENTRY_DBG((" BISS_InitGlobals "));

    memset( &f_biss_service_state, 0, sizeof(BISS_SERVICE_INFO));
    memset( f_invalid_biss_word, 0, EPGE_NV_MAX_BISS_WORD_LENGTH * sizeof(UBYTE));

    EPGE_EXIT_DBG((" BISS_InitGlobals "));
}

/* Handles the service status notification EV_COMPONENT_STATUS */
STATUS BISS_HandleServiceStatus(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LONG speed = 0;
    XCONNECTION curr_decoding_xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    PL_COMPONENT_STATUS *pl = (PL_COMPONENT_STATUS *)payload;

    EPGE_ENTRY_DBG((" BISS_HandleServiceStatus "));

    if (f_biss_service_state.is_decoding_biss_service == TRUE)
    {
        ENGAPIStreamStateGetCurrentDecoderInfo(&curr_decoding_xconn,&stream_type);
        EPGE_DBG(("BISS_HandleServiceStatus: Current decoding xconn = %ld & stream type = %ld",
            curr_decoding_xconn, stream_type));

        /* Rely only on the VIDEO component status as audio status is not updated at proper timings
            and CS_RUNNING status is received even before audio is being running.
            Subtitle & Teletext are not primary components */
        if ((pl->xconnection == curr_decoding_xconn) && pl->component == CT_VIDEO)
        {
            switch (pl->status)
            {
            case CS_RUNNING:
                f_biss_service_state.biss_word_search_index = 0;
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
                f_biss_service_state.is_default_broadcaster_key_search_complete = FALSE;
                f_biss_service_state.is_default_mdu_key_search_complete = FALSE;
#endif
                f_biss_service_state.pending_notify = FALSE;
                f_biss_service_state.biss_status = BISS_SERVICE_AUTHORIZED;
                NotifyBISSStatus(BISS_SERVICE_AUTHORIZED);
                EPGE_DBG(("BISS_HandleServiceStatus pl->status == CS_RUNNING"));
                break;

            case CS_RUNNING_TIMEOUT:
                EPGE_DBG(("Got BISS_HandleServiceStatus for pl->status %d ", pl->status));
                /* Don't handle the component status CS_RUNNING_TIMEOUT for playback and rb_playback while in pause */
                 if (pl->status == CS_RUNNING_TIMEOUT
                    && ((stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)
                    || (stream_type == STREAM_TYPE_PLAYBACK)))
                {
                    xstatus = ENGAPIStreamStateGetSpeed(curr_decoding_xconn, &speed);
                    EPGE_DBG(("ENGAPIStreamStateGetSpeed return status = %d, speed = %ld", xstatus, speed));
                    if (xstatus == XSTATUS_OK && speed == PVR_SPEED_PAUSE)
                    {
                        break;
                    }
                }
                /* continue */
            case CS_DESCRAMBLE_FAIL:
                EPGE_DBG(("Got BISS_HandleServiceStatus for pl->status %d ", pl->status));
                if (f_biss_service_state.biss_word_search_index != ILLEGAL_BISS_INDEX)
                {
                    /* Get the next biss word from last applied biss word index (f_biss_service_state.biss_word_search_index)*/
                    status = ProcessBissWordsForDecodingService(stream_type,
                        curr_decoding_xconn, f_biss_service_state.biss_word_search_index, TRUE);
                }
                else if (f_biss_service_state.pending_notify == TRUE)
                {
                    EPGE_DBG(("BISS_HandleServiceStatus: Notifying service not authorized"));
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
                    f_biss_service_state.is_default_broadcaster_key_search_complete = FALSE;
                    f_biss_service_state.is_default_mdu_key_search_complete = FALSE;
#endif
                    NotifyBISSStatus(BISS_SERVICE_NOT_AUTHORIZED);
                    f_biss_service_state.pending_notify = FALSE;
                }
                break;

            default:
                EPGE_DBG(("BISS_HandleServiceStatus: Not handled service status = %d ", pl->status));
                break;
            }/*End Switch */
        }
    }

    EPGE_EXIT_DBG((" BISS_HandleServiceStatus "));
    return OK;
}

/* Main Handler for BISS related event EV_CA_NEW_BISS_PROGRAM */
STATUS BISS_NewBISSServiceHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = ERROR;
    BOOLEAN is_same = FALSE;
    STREAM_TYPE stream_type = 0;
    XCONNECTION curr_decoding_xconn = XCONNECTION_INVALID;
    SERVICE_REF biss_serv_ref = {0};
    LOCATOR xtv_locator = {0};
    PL_CA_NEW_BISS_PROGRAM *pl = (PL_CA_NEW_BISS_PROGRAM *)payload;

    EPGE_ENTRY_DBG(("BISS_NewBISSServiceHandler "));

    biss_serv_ref.service_id = pl->event_ref.service_id;
    biss_serv_ref.transport_stream_id   = pl->event_ref.transport_stream_id;
    biss_serv_ref.original_network_id   = pl->event_ref.original_network_id;
    EPGE_DBG(("BISS_NewBISSServiceHandler: Got EV_CA_NEW_BISS_PROGRAM notification for "
        "service id = [%d] transport id = [%d] Network id = [%d] & xconn = %ld",
        biss_serv_ref.service_id, biss_serv_ref.transport_stream_id,
        biss_serv_ref.original_network_id, (XCONNECTION)pl->xconnection));

    ENGAPIStreamStateGetCurrentDecoderInfo(&curr_decoding_xconn, &stream_type);
    EPGE_DBG(("BISS_NewBISSServiceHandler EV_CA_NEW_BISS_PROGRAM notification for "
        "xconn = [%ld] stream type = [%d] ", curr_decoding_xconn, stream_type));

    if ( (f_biss_service_state.is_decoding_biss_service == FALSE)
        && (curr_decoding_xconn == (XCONNECTION)pl->xconnection)
        && stream_type != STREAM_TYPE_NONE)
    {
        f_biss_service_state.decoding_biss_serv_ref     = biss_serv_ref;
        f_biss_service_state.is_decoding_biss_service   = TRUE;
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
        f_biss_service_state.is_default_broadcaster_key_search_complete = FALSE;
        f_biss_service_state.is_default_mdu_key_search_complete = FALSE;
#endif
        f_biss_service_state.biss_word_search_index     = 0;
        f_biss_service_state.biss_status = NEW_BISS_SERVICE;

        EPGE_DBG(("BISS_NewBISSServiceHandler Notifying NEW_BISS_SERVICE"));
        NotifyBISSStatus(NEW_BISS_SERVICE);

        /* Apply the first biss session word immediately */
        status = ProcessBissWordsForDecodingService(stream_type, curr_decoding_xconn,
            f_biss_service_state.biss_word_search_index, FALSE);
    }
    else
    {
        /* Ignore the duplicate notification for decoding service */
        if (f_biss_service_state.is_decoding_biss_service == TRUE
            && (XCONNECTION)pl->xconnection == curr_decoding_xconn)
        {
            EPGE_ERROR_DBG(("BISS_NewBISSServiceHandler duplicate EV_CA_NEW_BISS_PROGRAM notification "));
        }
        else
        {
            is_same = IsBissRecordingService(&biss_serv_ref, (XCONNECTION)pl->xconnection);
            /* Check if the same data is already stored */
            if (is_same == FALSE)
            {
                EPGE_DBG(("BISS_NewBISSServiceHandler: Setting Biss recording serivce info"));
                /* Store the recording Biss service info */
                SetBissRecordingServiceInfo(&biss_serv_ref, (XCONNECTION)pl->xconnection);

                /* Set the biss words in catalog if the recording is already started on that service */
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
                status = PPM_GetCurrentRecordingXTVEventFromService(&biss_serv_ref, &xtv_locator);
#else
                status = XTVSIM_GetCurrentRecordingXTVEventFromService(&biss_serv_ref, &xtv_locator);
#endif
                EPGE_DBG(("BISS_NewBISSServiceHandler: Current recoridng event = %ld & status = %d",
                            xtv_locator.loc.xtv_prog_id, status));
                if (status == XSTATUS_OK)
                {
                    SetBissWordsInCatalog(&biss_serv_ref, &xtv_locator);
                }
            } /* end (is_same == FALSE) */
            else
            {
                EPGE_ERROR_DBG(("BISS_NewBISSServiceHandler duplicate EV_CA_NEW_BISS_PROGRAM "
                    "notification for record xconnection"));
            }
        }
    }

    EPGE_EXIT_DBG(("BISS_NewBISSServiceHandler "));
    return OK;
}

/* Gets the Biss session word from NVRAM for the corresponding service */
STATUS BISS_GetBissWordFromNVRAM(_in_ SERVICE_REF *serv_ref, _out_ UBYTE *biss_word,_in_out_ USHORT *nv_index)
{
    STATUS status = ERROR;
    BOOLEAN is_same = 0;
    USHORT nvram_index = 0;
    NVRAM_BISS_CONFIG nvram_biss_config[EPGE_NV_MAX_BISS_WORDS] = {{0}};

    EPGE_ENTRY_DBG((" BISS_GetBissWordFromNVRAM "));

    if (serv_ref != NULL && biss_word != NULL && nv_index != NULL)
    {
        status = STORAGE_GetBissConfigList(nvram_biss_config);
    }

    EPGE_DBG(("BISS_GetBissWordFromNVRAM Nvram read status  %d ", status));

	if(status == OK)
    {
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
    /*Before checking for the Service specific key, try with the default Broadcaster and MDU keys to descramble the service.
          Preference- 1) Broadcaster key  2) MDU key  3) Service specific key*/
        if (f_biss_service_state.is_default_broadcaster_key_search_complete == FALSE)
        {
           status = GetDefaultBrodcasterKey(nvram_biss_config,nv_index,biss_word);
        }
        if ((f_biss_service_state.is_default_mdu_key_search_complete == FALSE) && 
           (f_biss_service_state.is_default_broadcaster_key_search_complete == TRUE))
        {
           status = GetDefaultMDUKey(nvram_biss_config,nv_index,biss_word);
        }
        if ((f_biss_service_state.is_default_broadcaster_key_search_complete == TRUE) && 
            (f_biss_service_state.is_default_mdu_key_search_complete == TRUE))
#endif
        {
           status = GetServiceSpecificKey(serv_ref,nvram_biss_config,nv_index,biss_word);
        }


    }
    else
    {
        EPGE_ERROR_DBG(("BISS_GetBissWordFromNVRAM: Nvram read Failed "));
    }

    EPGE_DBG(("BISS_GetBissWordFromNVRAM for service id = %d status = %d ", serv_ref->service_id, status));
    EPGE_EXIT_DBG((" BISS_GetBissWordFromNVRAM "));

    return status;
}

#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
static STATUS GetDefaultBrodcasterKey(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,_in_out_ USHORT *nv_index,_out_ UBYTE *biss_word)
{
    STATUS status = ERROR;
    SERVICE_REF serv_ref = BROADCASTER_DEFAULT_BISS_SERV_REF;
    USHORT      nvram_index = 0;
    BOOLEAN is_same = FALSE;

    for (nvram_index = *nv_index;nvram_index < EPGE_NV_MAX_BISS_WORDS;nvram_index++)
    {
        is_same = BISS_CompareBissServiceRef(&(nvram_biss_config[nvram_index]),&serv_ref);
        if (is_same == TRUE)
        {
            memcpy(biss_word,nvram_biss_config[nvram_index].biss_word, EPGE_NV_MAX_BISS_WORD_LENGTH);
            *nv_index = nvram_index;
            status = OK;
            break;
        }
    }
    if (status == ERROR)
    {
        f_biss_service_state.is_default_broadcaster_key_search_complete = TRUE;
        *nv_index = 0;
    }

    EPGE_DBG(("GetDefaultBrodcasterKey  status = %d ", status));

    return status;
}

static STATUS GetDefaultMDUKey(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,_in_out_ USHORT *nv_index,_out_ UBYTE *biss_word)
{
    STATUS status = ERROR;
    SERVICE_REF serv_ref = MDU_DEFAULT_BISS_SERV_REF;
    USHORT      nvram_index = 0;
    BOOLEAN is_same = FALSE;
    
    for (nvram_index = *nv_index;nvram_index < EPGE_NV_MAX_BISS_WORDS;nvram_index++)
    {
        is_same = BISS_CompareBissServiceRef(&(nvram_biss_config[nvram_index]),&serv_ref);
        if (is_same == TRUE)
        {
            memcpy(biss_word,nvram_biss_config[nvram_index].biss_word, EPGE_NV_MAX_BISS_WORD_LENGTH);
            *nv_index = nvram_index;
            status = OK;
            break;
        }
    }
    if (status == ERROR)
    {
        f_biss_service_state.is_default_mdu_key_search_complete = TRUE;
        *nv_index = 0;
    }

    EPGE_DBG(("GetDefaultMDUKey status = %d ", status));
    return status;
}
#endif

static STATUS GetServiceSpecificKey(_in_ SERVICE_REF *serv_ref,_in_ NVRAM_BISS_CONFIG *nvram_biss_config,_in_out_ USHORT *nv_index,_out_ UBYTE *biss_word)
{
    STATUS status = ERROR;
    USHORT      nvram_index = 0;
    BOOLEAN is_same = FALSE;

    for (nvram_index = *nv_index;nvram_index < EPGE_NV_MAX_BISS_WORDS;nvram_index++)
    {
        is_same = BISS_CompareBissServiceRef(&(nvram_biss_config[nvram_index]),serv_ref);
        if (is_same == TRUE)
        {
            memcpy(biss_word,nvram_biss_config[nvram_index].biss_word, EPGE_NV_MAX_BISS_WORD_LENGTH);
            *nv_index = nvram_index;
            status = OK;
            break;
        }
    }

    EPGE_DBG(("BISS_GetBissWordFromNVRAM for service id = %d status = %d ", serv_ref->service_id, status));
    EPGE_EXIT_DBG((" BISS_GetBissWordFromNVRAM "));

    return status;
}

/* Clear the BISS decoding service status info */
void BISS_ClearBissDecodingServiceState(void)
{

    EPGE_ENTRY_DBG((" BISS_SetBISSServiceStatusFalse "));

    EPGE_DBG(("BISS_ClearBissDecodingServiceState clearing the decoding service info"));

    f_biss_service_state.is_decoding_biss_service = FALSE;
    f_biss_service_state.biss_word_search_index = 0;
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
	f_biss_service_state.is_default_broadcaster_key_search_complete = FALSE;
	f_biss_service_state.is_default_mdu_key_search_complete = FALSE;
#endif
    f_biss_service_state.pending_notify = FALSE;

    EPGE_EXIT_DBG((" BISS_SetBISSServiceStatusFalse "));

    return;
}

/* Parse the EMM received for BISS session key words update in NVRAM */
STATUS BISS_ProcessBissKeyUpdates(_in_ UBYTE *payload)
{
    STATUS status = ERROR;
    UBYTE max_num_keys = 0;
    UBYTE num_keys_in_emm = 0;
    UBYTE biss_key_length = 0;
    USHORT payload_offset = 0 ;
    USHORT total_length = 0;
    USHORT count = 0;
    EMM_BISS_CONFIG *emm_biss_config = NULL;

    EPGE_ENTRY_DBG((" BISS_ProcessBissKeyUpdates "));

    if (payload == NULL)
    {
        return status;
    }

    emm_biss_config = APIMalloc(BISS_MAX_BROADCASTER_ENTRIES * sizeof(EMM_BISS_CONFIG));
    if (emm_biss_config != NULL)
    {
        memset(emm_biss_config, 0, BISS_MAX_BROADCASTER_ENTRIES * sizeof(EMM_BISS_CONFIG));

        (++payload);    /* Action type is acquired already */

        /* Copy the total length */
        PAYLOAD_COPY(&total_length, (payload + payload_offset), payload_offset, (sizeof(USHORT)));
        APPBASE_ChangeEndianShort(&total_length);

        if (total_length != 0)
        {
            /* Copy the maximum num keys data */
            PAYLOAD_COPY(&max_num_keys, (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

            if (max_num_keys <= BISS_MAX_BROADCASTER_ENTRIES)
            {
                /* Copy the number of keys in EMM */
                PAYLOAD_COPY(&num_keys_in_emm, (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

                /* Copy the length of each BISS key */
                PAYLOAD_COPY(&biss_key_length, (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

                for (count = 0;count < num_keys_in_emm; count++)
                {
                    /* Copy the action type */
                    PAYLOAD_COPY(&(emm_biss_config[count].action_type), (payload + payload_offset),
                        payload_offset, (sizeof(UBYTE)));

                    /* Copy the service id */
                    PAYLOAD_COPY(&(emm_biss_config[count].biss_serv_ref.service_id),
                        (payload + payload_offset), payload_offset, (sizeof(USHORT)));
                    APPBASE_ChangeEndianShort(&(emm_biss_config[count].biss_serv_ref.service_id));

                    /* Copy the transport stream id */
                    PAYLOAD_COPY(&(emm_biss_config[count].biss_serv_ref.transport_stream_id),
                        (payload + payload_offset), payload_offset, (sizeof(USHORT)));
                    APPBASE_ChangeEndianShort(&(emm_biss_config[count].biss_serv_ref.transport_stream_id));

                    /* Copy the original network id */
                    PAYLOAD_COPY(&(emm_biss_config[count].biss_serv_ref.original_network_id),
                        (payload + payload_offset), payload_offset, (sizeof(USHORT)));
                    APPBASE_ChangeEndianShort(&(emm_biss_config[count].biss_serv_ref.original_network_id));

                    /* Copy the BISS key */
                    PAYLOAD_COPY(emm_biss_config[count].bissWord, (payload + payload_offset), payload_offset,
                        (sizeof(UBYTE)) * biss_key_length);
                }

                status = UpdateServiceInNVRAM(emm_biss_config,(USHORT)num_keys_in_emm);
                EPGE_DBG(("BISS_ProcessBissKeyUpdates: UpdateServiceInNVRAM status = %d", status));
            }
        } /* END if (total_length != 0) */
        else
        {
            /* Delete all BISS services from NVRAM */
            status = ResetBISSConfigInNVRAM();
            EPGE_DBG(("BISS_ProcessBissKeyUpdates: ResetBISSConfigInNVRAM status = %d", status));
        }

        status = OK;
        APIFree(emm_biss_config);
    }
    EPGE_EXIT_DBG((" BISS_ProcessBissKeyUpdates "));

    return status;
}

/* Set the BISS session word in catalog if the record start is on a BISS service */
STATUS BISS_HandleRecordStartNotification(_in_ LOCATOR *xtv_locator,_in_ XCONNECTION xconn)
{
    STATUS status = ERROR;
    BOOLEAN is_biss = FALSE;
    DVB_SERVICE_INFO service_info = {0};

    EPGE_ENTRY_DBG((" BISS_HandleRecordStartNotification "));

    if (xtv_locator != NULL)
    {
        EPGE_DBG(("BISS_HandleRecordStartNotification: for prog id %ld & xconn = %ld", xtv_locator->loc.xtv_prog_id, xconn));
        status = ENGAPIXtvEimGetXTVEventServiceInfo(xtv_locator, &service_info);
    }

    if (status == OK)
    {
        is_biss = IsBissRecordingService(&service_info.serv_ref, xconn);
        if (is_biss == TRUE)
        {
            EPGE_DBG(("BISS_HandleRecordStartNotification: setting biss words in catalog"));
            SetBissWordsInCatalog(&service_info.serv_ref, xtv_locator);
        }
    }

    EPGE_EXIT_DBG((" BISS_HandleRecordStartNotification "));

    return status;
}

/* Clear the BISS recording service status info */
void BISS_ClearBissRecordingServiceState(_in_ XCONNECTION xconn)
{
    USHORT count = 0;
    XPVR_XCON_INFO xconn_info = {0};
    XCONNECTION rb_xconn = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG((" BISS_ClearBissRecordingServiceState "));
    EPGE_DBG((" BISS_ClearBissRecordingServiceState for xconn = %ld ", xconn));

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    XTVREVIEWBUFFER_GetReviewBufferXconnInfo(&xconn_info, &rb_xconn);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    for (count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
    {
        /* Clear the biss service info if the xconn matches &&
            if the xconnection is not used by review buffer */
        if ( (f_biss_service_state.is_valid[count] == TRUE )
            && (f_biss_service_state.recording_xconn[count] == xconn)
            && (xconn != rb_xconn) )
        {
            EPGE_DBG((" BISS_ClearBissRecordingServiceState clearing rec info at index [%d] ", count));
            f_biss_service_state.is_valid[count] = FALSE;
            break;
        }
    }

    EPGE_EXIT_DBG((" BISS_ClearBissRecordingServiceState "));

}

/* Handle the EIT PF notification to try all the keys for the new event if video is not running */
void BISS_HandleEITPFNotification(_in_ LOCATOR *serv_loc)
{
    XULONG comp_status = 0;
    STATUS status = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    EPGE_ENTRY_DBG((" BISS_HandleEITPFNotification "));

    if (f_biss_service_state.is_decoding_biss_service == TRUE)
    {
        /* Get the VIDEO component status for the current decoding service */
        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            status = ENGAPIStreamGetCurrentComponentStatus(context_id, CA_STREAM_TYPE_VIDEO_MASK, &comp_status);
            EPGE_DBG((" BISS_HandleEITPFNotification Video comp status = %ld & return status = %d", comp_status, status));
        }
    if ((status == OK) && (comp_status != CS_RUNNING)
        &&(f_biss_service_state.biss_word_search_index == ILLEGAL_BISS_INDEX)
        &&(APPBASE_CompareDVBServiceRef(&(serv_loc->loc.srv_ref), &f_biss_service_state.decoding_biss_serv_ref) == TRUE)
        &&(f_biss_service_state.pending_notify != TRUE) )
        {
            f_biss_service_state.biss_word_search_index = 0;
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
            f_biss_service_state.is_default_broadcaster_key_search_complete = FALSE;
            f_biss_service_state.is_default_mdu_key_search_complete = FALSE;
#endif
            EPGE_DBG((" BISS_HandleEITPFNotification setting biss word index to 0"));
        }
    }

    EPGE_EXIT_DBG((" BISS_HandleEITPFNotification "));
    return;
}

STATUS ENGAPIBISSGetListSize(_out_ USHORT *size, _in_ BISS_CONFIG_FILTER *biss_filter)
{
    STATUS status = ERROR;
    USHORT nvram_index = 0;
    USHORT loop_idx = 0;
    NVRAM_BISS_CONFIG nvram_biss_config[EPGE_NV_MAX_BISS_WORDS] = {{0,},};

    EPGE_ENTRY_DBG(("ENGAPIBISSGetListSize "));

    if ((size != NULL) && (biss_filter != NULL))
    {
        status = STORAGE_GetBissConfigList(nvram_biss_config);
        if (status == OK)
        {
            if (biss_filter->key_type_filter_mask == BISS_KEY_TYPE_USER_EDITED)
            {
                nvram_index = EPGE_NV_BISS_START_USER_INDEX;
            }

            for (loop_idx = nvram_index; loop_idx < EPGE_NV_MAX_BISS_WORDS; loop_idx++)
            {
                if ((nvram_biss_config[loop_idx].service_id != 0) &&
                    ((nvram_biss_config[loop_idx].biss_key_type & biss_filter->key_type_filter_mask)
                        == nvram_biss_config[loop_idx].biss_key_type))
                {
                    *size = *size + 1;
                }
            }
        }
        EPGE_DBG(("ENGAPIBISSGetListSize size = %d status = %d", *size, status));
    }
    EPGE_EXIT_DBG(("ENGAPIBISSGetListSize "));

    return status;
}

STATUS ENGAPIBISSGetList(_out_ BISS_CONFIG_LIST *biss_config_list)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBISSGetList "));

    if (biss_config_list != NULL)
    {
        status = GetBISSEntriesFromNVRAM(biss_config_list);
    }

    EPGE_DBG(("ENGAPIBISSGetList status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIBISSGetList "));

    return status;
}

STATUS ENGAPIBISSCommitList(_in_ BISS_CONFIG_LIST *biss_config_list)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBISSCommitList "));

    if (biss_config_list != NULL)
    {
        status = CommitBissEntriesToNVRAM(biss_config_list);
    }

    EPGE_DBG(("ENGAPIBISSCommitList status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIBISSCommitList "));
    return status;
}

BISS_SERVICE_INFO* ENGAPIGetBISSServiceInfo(void)
{
    return &f_biss_service_state;
}

STATUS BISS_RefreshBISSListOnFTAUpdate( _out_ NVRAM_BISS_CONFIG *biss_list,
    _out_ BOOLEAN *is_refreshed)
{
    STATUS status = ERROR;
    USHORT nvram_index = 0;
    LOCATOR locator = {0};
    USHORT srv_index = 0;
    BOOLEAN ch_found = FALSE;
    USHORT category = EPG_SERVICE_LIST_CATEGORY_NONE;

    EPGE_ENTRY_DBG(("BISS_RefreshBISSListOnFTAUpdate"));

    *is_refreshed = FALSE;
    status = STORAGE_GetBissConfigList(biss_list);
    if (status == OK)
    {
        for (nvram_index = EPGE_NV_BISS_START_USER_INDEX;
            (nvram_index < EPGE_NV_MAX_BISS_WORDS); nvram_index++)
        {
            if ((biss_list[nvram_index].service_id != 0) && (biss_list[nvram_index].original_network_id ==
                CLIENT_NIT_OTHER_NETWORK_ID))
            {
                /*Preparing locator*/
                locator.loc.srv_ref.service_id = biss_list[nvram_index].service_id;
                locator.loc.srv_ref.original_network_id = biss_list[nvram_index].original_network_id;
                locator.loc.srv_ref.transport_stream_id = biss_list[nvram_index].transport_stream_id;
                category = EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED;

                ONSIM_CheckIfServiceLocatorIsInTable(&locator,&ch_found, &srv_index);
                if (ch_found == FALSE)
                {
                    biss_list[nvram_index].service_id = 0;
                    biss_list[nvram_index].original_network_id = 0;
                    biss_list[nvram_index].transport_stream_id = 0;
                    biss_list[nvram_index].biss_key_type = 0;
                    *is_refreshed = TRUE;
                }
            }
        }
    }
    EPGE_DBG(("BISS_RefreshBISSListOnFTAUpdate : returned : is_refreshed[%d] status [%d]",
        *is_refreshed, status));
    EPGE_EXIT_DBG(("BISS_RefreshBISSListOnFTAUpdate"));

    return status;
}

/* Find Free NVRAM Slot In Biss NVRAM Area allocated to user/broadcaster */
STATUS BISS_FindFreeNVRAMSlot(_in_ NVRAM_BISS_CONFIG *nvram_biss_config, _out_ USHORT *nvram_index,_in_ USHORT nv_start_idx, _in_ USHORT max_biss_entries)
{
    STATUS status = ERROR;
    USHORT count = nv_start_idx;

    if (NULL != nvram_biss_config)
    {
        for (count = nv_start_idx; count < max_biss_entries; count++)
        {
            if (nvram_biss_config[count].service_id == 0)
            {
                *nvram_index = count;
                status = OK;
                break;
            }
        }
    }
    return status;
}

/************************************************************************/
/*                      Static Functions                                */
/************************************************************************/

/*Commit the biss config list into NVRAM */
static STATUS CommitBissEntriesToNVRAM(_in_ BISS_CONFIG_LIST *biss_config_list)
{
    STATUS status = ERROR;
    USHORT updated_slots = 0;
    USHORT nvram_index = 0;
    NVRAM_BISS_CONFIG nvram_biss_config[EPGE_NV_MAX_BISS_WORDS] = {{0,},};
    USHORT start_nv_idx = 0;

    status = STORAGE_GetBissConfigList(nvram_biss_config);
    if(status == OK)
    {
        if (biss_config_list->biss_filter.key_type_filter_mask == BISS_KEY_TYPE_USER_EDITED)
        {
            start_nv_idx = EPGE_NV_BISS_START_USER_INDEX;
        }

        for (nvram_index = start_nv_idx; nvram_index < EPGE_NV_MAX_BISS_WORDS; nvram_index++)
        {
            /* Commit only the filtered list into NVRAM without disturbing the other existing entries*/
            if ((nvram_biss_config[nvram_index].biss_key_type != 0) &&
            (nvram_biss_config[nvram_index].biss_key_type & biss_config_list->biss_filter.key_type_filter_mask)
                    == (nvram_biss_config[nvram_index].biss_key_type))
            {
                /* Handling Remove All Case and deleting some of the entries from the list */
                if ((!biss_config_list->list_size)||((updated_slots != 0) &&
                    (updated_slots == biss_config_list->list_size)))
                {
                    nvram_biss_config[nvram_index].service_id = 0;
                    nvram_biss_config[nvram_index].original_network_id = 0;
                    nvram_biss_config[nvram_index].transport_stream_id = 0;
                    nvram_biss_config[nvram_index].biss_key_type = 0;
                }
                else
                {
                    CopyBISSConfigToNVRAMCache(&nvram_biss_config[nvram_index],&biss_config_list->biss_config[updated_slots]);
                    updated_slots ++;
                }
            }
        }

        /* Handling the addition of Biss entries into the list */
        while (updated_slots < biss_config_list->list_size)
        {
            status = BISS_FindFreeNVRAMSlot(nvram_biss_config,&nvram_index,start_nv_idx,EPGE_NV_MAX_BISS_WORDS);
            if (status == OK)
            {
                 CopyBISSConfigToNVRAMCache(&nvram_biss_config[nvram_index],&biss_config_list->biss_config[updated_slots]);
                 updated_slots++;
            }
            else
            {
                break;
            }
        }
        status |= STORAGE_PutBissConfigList(nvram_biss_config);

        /* If Currently tuned biss service could not be descrambled,then apply the new biss session key
           which user edits and try descrambling */
        if ((OK == status) && ((f_biss_service_state.is_decoding_biss_service == TRUE) &&
            (f_biss_service_state.biss_status == BISS_SERVICE_NOT_AUTHORIZED)))
        {
            ReTryDescramblingWithNewCommitedBissKeys();
        }
    }

    EPGE_DBG(("CommitBissEntriesToNVRAM status[%d] ",status));
    return status;
}

static void ReTryDescramblingWithNewCommitedBissKeys()
{
    XCONNECTION curr_decoding_xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    /*Reset the word index to Zero since it would be set to ILLEGAL index when none of the
        keys could descramble the content.*/
    f_biss_service_state.biss_word_search_index = 0;
    ENGAPIStreamStateGetCurrentDecoderInfo(&curr_decoding_xconn,&stream_type);
    EPGE_DBG(("ReTryDescramblingWithNewCommitedBissKeys: Current decoding xconn = %ld & \
               stream type = %ld ", curr_decoding_xconn, stream_type));
    ProcessBissWordsForDecodingService(stream_type,curr_decoding_xconn,
        f_biss_service_state.biss_word_search_index,FALSE);
}

static void CopyBISSConfigToNVRAMCache(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,_in_ BISS_CONFIG_DATA *biss_config)
    {
        nvram_biss_config->service_id =
            biss_config->locator.loc.srv_ref.service_id;
        nvram_biss_config->original_network_id =
            biss_config->locator.loc.srv_ref.original_network_id;
        nvram_biss_config->transport_stream_id=
            biss_config->locator.loc.srv_ref.transport_stream_id;
        memcpy(nvram_biss_config->biss_word,
            biss_config->biss_word, EPGE_NV_MAX_BISS_WORD_LENGTH);
         nvram_biss_config->biss_key_type = biss_config->biss_key_type;
    }

static STATUS GetBISSEntriesFromNVRAM(_in_out_ BISS_CONFIG_LIST *biss_config_list)
{
    STATUS status = ERROR;
    USHORT list_index = 0;
    USHORT nvram_index = 0;
    LOCATOR srv_loc = {0};
    EPG_SERVICE_INFO serv_info = {{0,},};
    NVRAM_BISS_CONFIG nv_biss_config[EPGE_NV_MAX_BISS_WORDS]= {{0,},};

    status = STORAGE_GetBissConfigList(nv_biss_config);
    if (OK == status)
    {
        if (biss_config_list->biss_filter.key_type_filter_mask == BISS_KEY_TYPE_USER_EDITED)
        {
            nvram_index = EPGE_NV_BISS_START_USER_INDEX;
        }

        for (list_index = 0;((list_index < biss_config_list->list_size) && (nvram_index < EPGE_NV_MAX_BISS_WORDS));nvram_index++)
        {
            /* Get the Biss Config list with the filter applied from EPG */
            if ((nv_biss_config[nvram_index].service_id != 0) &&
               ((nv_biss_config[nvram_index].biss_key_type & biss_config_list->biss_filter.key_type_filter_mask) == nv_biss_config[nvram_index].biss_key_type))
            {
                srv_loc.loc.srv_ref.service_id = nv_biss_config[nvram_index].service_id;
                srv_loc.loc.srv_ref.original_network_id = nv_biss_config[nvram_index].original_network_id;
                srv_loc.loc.srv_ref.transport_stream_id = nv_biss_config[nvram_index].transport_stream_id;
                srv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                srv_loc.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_SI;

                status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&srv_loc, &serv_info);
                if (status == OK)
                {
                    /* If channel found, update the locator in the list from filled "serv_info"*/
                    biss_config_list->biss_config[list_index].locator = serv_info.serv_locator;
                }
                else
                {
                    /* If channel is not found in BAT/ONS just update the serv loc from the loc saved in NVRAM */
                    biss_config_list->biss_config[list_index].locator = srv_loc;
                    status = OK;
                }
                biss_config_list->biss_config[list_index].biss_key_type =
                    nv_biss_config[nvram_index].biss_key_type;
                memcpy(biss_config_list->biss_config[list_index].biss_word,nv_biss_config[nvram_index].biss_word,
                    EPGE_NV_MAX_BISS_WORD_LENGTH);
                list_index++ ;
            }
        }
    }
    EPGE_DBG(("GetBISSEntriesFromNVRAM status is %d",status));
    return status;
}

/* Apply the biss word for the current decoding service by retrieving the biss word
   from NVRAM or catalog based on the stream type */
static STATUS ProcessBissWordsForDecodingService(_in_ STREAM_TYPE stream_type,_in_ XCONNECTION xconnection,
    _in_ USHORT nvram_index, _in_ BOOLEAN notify)
{
    STATUS status = ERROR;
    DVB_EVENT_REF event_ref = {0};
    UBYTE biss_word[EPGE_NV_MAX_BISS_WORD_LENGTH] = {0x00};
    XPROGRAM_ID xprogram_id = XPROGRAM_ID_ILLEGAL;

    EPGE_DBG((" ProcessBissWordsForDecodingService called"));

    event_ref.event_id = 0;
    event_ref.service_id = f_biss_service_state.decoding_biss_serv_ref.service_id;
    event_ref.transport_stream_id = f_biss_service_state.decoding_biss_serv_ref.transport_stream_id;
    event_ref.original_network_id = f_biss_service_state.decoding_biss_serv_ref.original_network_id;

    switch (stream_type)
    {
    case STREAM_TYPE_LIVE:
        /* Retrieve the biss session word from NVRAM for corresponding service */
        status = BISS_GetBissWordFromNVRAM(&f_biss_service_state.decoding_biss_serv_ref, biss_word, &nvram_index);
        break;

    case STREAM_TYPE_PLAYBACK:
    case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
        /* Retrieve the Biss word from catalog */
        STREAM_GetProgramId(xconnection, &xprogram_id);
        status = GetBissWordFromCatalog(xprogram_id, biss_word, nvram_index);
        break;

    default:
        break;
    }/* End Switch */

    if (status == OK)
    {
        f_biss_service_state.biss_word_search_index = nvram_index + 1;
        EPGE_DBG(("calling APICaSetBISSSessionWord for xconn = %ld & service id = %d",
            xconnection, event_ref.service_id));
        status = APICaSetBISSSessionWord(biss_word, event_ref, (void *)xconnection);
        EPGE_DBG(("APICaSetBISSSessionWord return status = %d ", status));
    }
    else
    {
        f_biss_service_state.biss_word_search_index = ILLEGAL_BISS_INDEX;
        f_biss_service_state.biss_status = BISS_SERVICE_NOT_AUTHORIZED;
        EPGE_DBG(("ProcessBissWordsForDecodingService: setting the Invalid Biss word"));
        APICaSetBISSSessionWord(f_invalid_biss_word, event_ref, (void *)xconnection);
        if (notify == TRUE)
        {
            /* Notify service not authorised */
            NotifyBISSStatus(BISS_SERVICE_NOT_AUTHORIZED);
            f_biss_service_state.pending_notify = FALSE;
            EPGE_DBG(("ProcessBissWordsForDecodingService notifying service not authorized "));
        }
        else
        {
            /* Not able to distinguish the clear/scrambled part is running. So wait for the
            CS_RUNNING_TIMEOUT/CS_DESCRAMBLE_FAIL notifications to notify "service not authorized" */
            f_biss_service_state.pending_notify = TRUE;
            EPGE_DBG(("ProcessBissWordsForDecodingService pending Notify BISS_SERVICE_NOT_AUTHORIZED"));
        }
    }
    return status;
}

/* Add/Update/Deletes the service from NVRAM */
static STATUS UpdateServiceInNVRAM(_in_ EMM_BISS_CONFIG *emm_biss_config, _in_ USHORT num_keys_in_emm)
{
    STATUS status = ERROR;
    USHORT count = 0;
    BOOLEAN update_nvram = FALSE;
    BISS_CONFIG_DATA biss_config = {{0}};
    NVRAM_BISS_CONFIG *nvram_biss_config = NULL ;
    USHORT remaining_biss_keys = num_keys_in_emm;
    BOOLEAN is_recording_service_updated[EPGE_MAX_NUM_TUNERS] = {FALSE};
    BOOLEAN is_catalog_to_be_updated = FALSE;

    nvram_biss_config = APIMalloc(EPGE_NV_MAX_BISS_WORDS * sizeof(NVRAM_BISS_CONFIG));

    if (nvram_biss_config != NULL)
    {   
        memset(nvram_biss_config, 0, EPGE_NV_MAX_BISS_WORDS * sizeof(NVRAM_BISS_CONFIG));
        status = STORAGE_GetBissConfigList(nvram_biss_config);
        if (status == OK)
        {
            for (count = 0; count < num_keys_in_emm; count++)
            {
                if ((emm_biss_config + count)->action_type == ACTION_BISS_KEY_DELETE)
                {

                    biss_config.locator.loc.srv_ref = (emm_biss_config + count)->biss_serv_ref;
                    memcpy(biss_config.biss_word, (emm_biss_config + count)->bissWord, EPGE_NV_MAX_BISS_WORD_LENGTH);
                    biss_config.biss_key_type = BISS_KEY_TYPE_BROADCASTED;
                    /* Delete the service from NVRAM */
                    status = DeleteBissService(nvram_biss_config, &biss_config);
                    remaining_biss_keys --;
					if ((status == OK) && (update_nvram == FALSE))
					{
						/* There is some change which needs NVRAM update */
						update_nvram = TRUE;
					}
                }/* End if action_type == ACTION_BISS_KEY_DELETE */
            }

            for (count = 0; count < num_keys_in_emm; count++)
            {
                if ((emm_biss_config + count)->action_type == ACTION_BISS_KEY_ADD)
                {
                    biss_config.locator.loc.srv_ref = (emm_biss_config + count)->biss_serv_ref;
                    memcpy(biss_config.biss_word, (emm_biss_config + count)->bissWord, EPGE_NV_MAX_BISS_WORD_LENGTH);
                    biss_config.biss_key_type = BISS_KEY_TYPE_BROADCASTED;
                    /* Add/Update the service in NVRAM */
                    status = AddBissService(nvram_biss_config, &biss_config, remaining_biss_keys);
                    remaining_biss_keys --;
                    if (status == OK)
                    {
                        /* Apply the new biss session word immediately, if the update is for current decoding service */
                         ApplyBissSessionWord(&biss_config, &is_catalog_to_be_updated, is_recording_service_updated);   

                /* There is some change which needs NVRAM update */
                        update_nvram = TRUE;
                    }
                } /* End if action_type == ACTION_BISS_KEY_ADD */
             }

            if (update_nvram == TRUE)
            {
                /* Write into NVRAM only if there is any change */
                status = STORAGE_PutBissConfigList(nvram_biss_config);
                EPGE_DBG(("UpdateServiceInNVRAM: Nvram write status = %d", status));

            if  ((status == OK) && (TRUE == is_catalog_to_be_updated))
            {
                /* Set the Biss Words in catalog */
                UpdateBissDataInCatalog(is_recording_service_updated);          
            }
            }
         }
         else
         {
             EPGE_DBG(("UpdateServiceInNVRAM: Nvram read failed status = %d", status));
         }
         
         APIFree(nvram_biss_config);
    }
    else
    {
      EPGE_DBG(("UpdateServiceInNVRAM: nvram_biss_config memory allocation failed"));
    }
    return status;
}

static void UpdateBissDataInCatalog(_in_ BOOLEAN *is_recording_service_updated)
{
	STATUS status = ERROR;
	LOCATOR xtv_locator = {0};
	USHORT count = 0;

	for (count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
	{        
	     if (is_recording_service_updated[count] == TRUE)
	     {
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
			status = PPM_GetCurrentRecordingXTVEventFromService(&f_biss_service_state.recording_biss_serv_ref[count], &xtv_locator);
#else
			status = XTVSIM_GetCurrentRecordingXTVEventFromService(&f_biss_service_state.recording_biss_serv_ref[count], &xtv_locator);
#endif
			EPGE_DBG(("UpdateCatalogPropAndSetWordsInCatalog: Current recoridng event = %ld & status = %d",
			    xtv_locator.loc.xtv_prog_id, status));
			if (status == OK && xtv_locator.loc.xtv_prog_id != XPROGRAM_ID_ILLEGAL)
			{			   
			    SetBissWordsInCatalog(&f_biss_service_state.recording_biss_serv_ref[count], &xtv_locator);	   
			}
	     }
	}
}

/* Add the biss session word for the service in NVRAM Biss configuration.
This Function in called only when biss keys are updated through EMM. It checks if
(a)already the biss entry sent from EMM is present in NVRAM . OR,
(b)Check if the biss entry from EMM can be stored in NVRAM as a new Entry depending
on the max keys supported per service. If a service already has max biss keys stored,
replace the biss entry stored at the latest nv index with the new one for that serv*/

static STATUS AddBissService(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,_in_ BISS_CONFIG_DATA *biss_config,_in_ USHORT remaining_biss_keys)
{
    STATUS status = ERROR;
    BOOLEAN is_biss_config_updated = FALSE;
    USHORT nvram_index = 0;
    USHORT count = 0;
    USHORT svc_biss_keys_count = 0;
    USHORT max_retainable_srv_biss_keys = EPGE_NV_MAX_BISS_KEYS_PER_SERVICE - remaining_biss_keys;

    for (count = 0;count < BISS_MAX_BROADCASTER_ENTRIES; count++)
    {
        if ((nvram_biss_config[count].service_id != 0)
            && (BISS_CompareBissServiceRef(&nvram_biss_config[count],
            &biss_config->locator.loc.srv_ref) == TRUE))
        {
            svc_biss_keys_count++;
            /* Once num of biss keys per serv exceeds the max value, replace the existing with new one*/
            if (svc_biss_keys_count > max_retainable_srv_biss_keys)
            {
                CopyBISSConfigToNVRAMCache(&nvram_biss_config[count],biss_config);
                is_biss_config_updated = TRUE;
                status = OK;
            }
            else if ((CompareBissWords(biss_config->biss_word,
                 nvram_biss_config[count].biss_word) == TRUE)
                    && (biss_config->biss_key_type == nvram_biss_config[count].biss_key_type))
            {
                /* Do Nothing as already entry is present*/
                is_biss_config_updated = TRUE;
            }	     
        }

        if (svc_biss_keys_count == EPGE_NV_MAX_BISS_KEYS_PER_SERVICE)
        {
            break;
        }	
    }

    if (is_biss_config_updated != TRUE)
    {
        /*If biss key is not updated/not present in NVRAM, find the free slot and update*/
        status = BISS_FindFreeNVRAMSlot(nvram_biss_config, &nvram_index,0,BISS_MAX_BROADCASTER_ENTRIES);
        if (status == OK)
        {
            CopyBISSConfigToNVRAMCache(&nvram_biss_config[nvram_index],biss_config);
        }
    }
    return status;
}

/* Delete a biss service from NVRAM config */
static STATUS DeleteBissService(_in_ NVRAM_BISS_CONFIG *nvram_biss_config, _in_ BISS_CONFIG_DATA *biss_config)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT nvram_index = 0;
    BOOLEAN found_biss_config = FALSE;

    /* Check if Biss session word is 0 */
    if (CompareBissWords(biss_config->biss_word, f_invalid_biss_word) == TRUE)
    {
        EPGE_DBG((" DeleteBissService called for biss word 0"));
        /* if Biss session word = 0, then delete All the keys with the same service reference */
        for (count = 0; count < BISS_MAX_BROADCASTER_ENTRIES; count++)
        {
            if ((nvram_biss_config[count].service_id != 0)
                && (BISS_CompareBissServiceRef(&nvram_biss_config[count], &biss_config->locator.loc.srv_ref) == TRUE)
                && (nvram_biss_config[count].biss_key_type == biss_config->biss_key_type))
            {
                nvram_biss_config[count].service_id = 0;
                nvram_biss_config[count].original_network_id = 0;
                nvram_biss_config[count].transport_stream_id = 0;
                nvram_biss_config[count].biss_key_type = 0;
                status = OK;
            }
        }
    }
    else
    {
        /* Find for the service and biss session word in NVRAM */
        found_biss_config = FindBissConfigInNVRAM(nvram_biss_config, biss_config, &nvram_index);
        if (found_biss_config == TRUE)
        {
             /* Delete the service from NVRAM */
            nvram_biss_config[nvram_index].service_id = 0;
            nvram_biss_config[nvram_index].original_network_id = 0;
            nvram_biss_config[nvram_index].transport_stream_id = 0;
            nvram_biss_config[nvram_index].biss_key_type = 0;
            status = OK;
        }
    }

    return status;
}

/* Apply the new BISS session word if the update is for current decoding service or if it has any recordings going on */
static STATUS ApplyBissSessionWord(_in_ BISS_CONFIG_DATA *biss_config, _out_ BOOLEAN* is_catalog_to_be_updated, _out_ BOOLEAN *is_recording_serv_updated)
{
    STATUS status = ERROR;
    DVB_EVENT_REF event_ref = {0};
    XCONNECTION xconnection = 0;
    STREAM_TYPE stream_type = 0;
    XULONG comp_status = 0;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
	USHORT count = 0;
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
    SERVICE_REF         default_broadcaster_serv_ref = BROADCASTER_DEFAULT_BISS_SERV_REF;
    SERVICE_REF         default_mdu_serv_ref = MDU_DEFAULT_BISS_SERV_REF;
    BOOLEAN             is_default_broadcaster_serv_ref = FALSE;
    BOOLEAN             is_default_mdu_serv_ref = FALSE;
#endif
	BOOLEAN             is_service_specific_ref = FALSE;
    /* Get the VIDEO component status for the current decoding service */
    if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
    {
        status = ENGAPIStreamGetCurrentComponentStatus(context_id, CA_STREAM_TYPE_VIDEO_MASK, &comp_status);
        EPGE_DBG(("ApplyBissSessionWord: Video comp status = %ld & return status = %d", comp_status, status));
    }
    is_service_specific_ref = APPBASE_CompareDVBServiceRef(&biss_config->locator.loc.srv_ref,&f_biss_service_state.decoding_biss_serv_ref);
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING	
    is_default_broadcaster_serv_ref = APPBASE_CompareDVBServiceRef(&biss_config->locator.loc.srv_ref,&default_broadcaster_serv_ref);
    is_default_mdu_serv_ref = APPBASE_CompareDVBServiceRef(&biss_config->locator.loc.srv_ref,&default_mdu_serv_ref);
#endif

    if ((f_biss_service_state.is_decoding_biss_service == TRUE) && 
		(comp_status != CS_RUNNING) && (
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
         (is_default_broadcaster_serv_ref == TRUE) || 
		  (is_default_mdu_serv_ref == TRUE) || 
#endif
		  (is_service_specific_ref == TRUE) ))
    {
        status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection,&stream_type);
        EPGE_DBG(("ApplyBissSessionWord: Current decoding xconn = %ld & stream type = %ld", \
            xconnection,stream_type));
        /* If biss session word update is for current LIVE viewing service then set it to casm */
        if (stream_type == STREAM_TYPE_LIVE)
        {
            event_ref.event_id = 0;
            event_ref.service_id = f_biss_service_state.decoding_biss_serv_ref.service_id ;
            event_ref.original_network_id = f_biss_service_state.decoding_biss_serv_ref.original_network_id ;
            event_ref.transport_stream_id = f_biss_service_state.decoding_biss_serv_ref.transport_stream_id ;
            EPGE_DBG(("Calling APICaSetBISSSessionWord for xconn = %ld", xconnection));
            status = APICaSetBISSSessionWord(biss_config->biss_word,event_ref,(void *)xconnection);
            EPGE_DBG(("APICaSetBISSSessionWord return status = %d ", status));
        }
    }

	/* Check if the update is for the current recoding service */
     for (count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
     {

		is_service_specific_ref = APPBASE_CompareDVBServiceRef(&biss_config->locator.loc.srv_ref,
			&f_biss_service_state.recording_biss_serv_ref[count]); 
			
          if ((is_recording_serv_updated[count] == FALSE) 
		  	&& (f_biss_service_state.is_valid[count] == TRUE) && (
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
			(is_default_broadcaster_serv_ref == TRUE) || 
			  (is_default_mdu_serv_ref == TRUE) || 
#endif
			  (is_service_specific_ref == TRUE) ) )
		 /* If the recording Serv is already updated, then dont cache it again */
		{
			is_recording_serv_updated[count] = TRUE;
			*is_catalog_to_be_updated = TRUE;
			break;
		}
	}
    return status;
}

/* Delete all the services from NVRAM */
static STATUS ResetBISSConfigInNVRAM(void)
{
    STATUS status = ERROR;
    USHORT count = 0;
    NVRAM_BISS_CONFIG *nvram_biss_config = NULL;

	EPGE_DBG(("ResetBISSConfigInNVRAM: Called"));
    nvram_biss_config = APIMalloc(EPGE_NV_MAX_BISS_WORDS * sizeof(NVRAM_BISS_CONFIG));
    if (nvram_biss_config != NULL)
    {
        memset(nvram_biss_config, 0, EPGE_NV_MAX_BISS_WORDS * sizeof(NVRAM_BISS_CONFIG));
	    for (count = 0; count < EPGE_NV_MAX_BISS_WORDS; count++)
	    {
	        nvram_biss_config[count].service_id = 0;
	        nvram_biss_config[count].original_network_id = 0;
	        nvram_biss_config[count].transport_stream_id = 0;
	        nvram_biss_config[count].biss_key_type = 0;
	    }
	    status = STORAGE_PutBissConfigList(nvram_biss_config);
	    EPGE_DBG(("ResetBISSConfigInNVRAM: Nvram write status = %d", status));
	    APIFree(nvram_biss_config);
   }
   else
   {
	   EPGE_DBG(("ResetBISSConfigInNVRAM: memory allocation failed for nvram_biss_config"));
   }
   return status;
}

/* Search the BISS config (service and session word) in NVRAM
    If  Biss config found       - returns TURE and the corresponding NVRAM index
        Biss config not found   - returns FASLE  */
static BOOLEAN
    FindBissConfigInNVRAM(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,_in_ BISS_CONFIG_DATA *biss_config,_out_ USHORT *nvram_index)
    {
        BOOLEAN     found_biss_config   = FALSE;
        USHORT       count               = 0;

        for(count = 0; count < BISS_MAX_BROADCASTER_ENTRIES; count++)
        {
            if(nvram_biss_config[count].service_id != 0 &&
                (BISS_CompareBissServiceRef(&nvram_biss_config[count],&biss_config->locator.loc.srv_ref) == TRUE) &&
                (CompareBissWords(biss_config->biss_word,nvram_biss_config[count].biss_word) == TRUE) &&
                (nvram_biss_config[count].biss_key_type == biss_config->biss_key_type))
            {
            found_biss_config = TRUE;
            *nvram_index = count;
            break;
        }
    }

    EPGE_DBG(("FindBissConfigInNVRAM: Is Biss Config found? %d",found_biss_config));
    return found_biss_config;
}

/* Function for invoking the handler for BISS Messages */
static void NotifyBISSStatus(_in_ BISS_STATUS biss_status)
{
    if (f_statusHandler != NULL)
    {
        f_statusHandler((USHORT)biss_status);
    }
}

/* Compares the 2 biss session words of length EPGE_NV_MAX_BISS_WORD_LENGTH */
static BOOLEAN CompareBissWords(_in_ UBYTE *biss_word1,_in_ UBYTE *biss_word2)
{
    USHORT count = 0;
    BOOLEAN is_same = FALSE;

    if (biss_word1 != NULL && biss_word2 != NULL)
    {
        is_same = TRUE;
        for (count = 0; count < EPGE_NV_MAX_BISS_WORD_LENGTH; count++)
        {
            if (biss_word1[count] != biss_word2[count])
            {
                is_same = FALSE;
                break;
            }
        }
    }

    return is_same;
}

/* Set the biss words in catalog which is retrieved from NVRAM for that service */
static STATUS SetBissWordsInCatalog(_in_ SERVICE_REF *biss_serv_ref,_in_ LOCATOR *xtv_locator)
{
    STATUS status = ERROR;
    USHORT catalog_index = 0;
    USHORT nvram_index = 0;
    UBYTE biss_word[EPGE_NV_MAX_BISS_WORD_LENGTH] = {0};
    UBYTE  catalog_data[MAX_CATALOG_BISS_CONFIG_LENGTH] = {0};
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING		
    USHORT key_type_index = 0;
#else
	USHORT key_type_index = BISS_KEY_TYPE_SERVICE_SPECIFIC;
#endif
    SERVICE_REF  serv_ref = {0};

    /*Before checking for the Service specific key, try with the default Broadcaster and MDU keys to descramble the service.
          Preference- 1) Broadcaster key  2) MDU key  3) Service specific key*/
    for(key_type_index ; ((catalog_index < EPGE_MAX_BISS_WORD_IN_CATALOG) && (key_type_index < MAX_KEY_TYPES )); key_type_index++)
    {
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
        /* To search for Broadcaster Key*/
        if (key_type_index == BISS_KEY_TYPE_BROADCASTER_DEFAULT)
        {
            serv_ref = (SERVICE_REF )BROADCASTER_DEFAULT_BISS_SERV_REF;
        }
        /* To search for MDU Key*/
        else if (key_type_index == BISS_KEY_TYPE_MDU_DEFAULT)
        {
            serv_ref = (SERVICE_REF )MDU_DEFAULT_BISS_SERV_REF;
        }
        else if (key_type_index == BISS_KEY_TYPE_SERVICE_SPECIFIC)
#endif
        {
            /* pass the same service ref of the biss service*/
            serv_ref = *biss_serv_ref;
        }

        while ((nvram_index < EPGE_NV_MAX_BISS_WORDS) && (catalog_index < EPGE_MAX_BISS_WORD_IN_CATALOG))
        {
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
            /* Get the BISS words from NVRAM and store in catalog while recording */
            status = GetBissWordFromNVRAMForRecording(&serv_ref,biss_word,&nvram_index);
#else
			status = BISS_GetBissWordFromNVRAM(biss_serv_ref,biss_word,&nvram_index);
#endif
            if (status == OK)
            {
                /* Check whether same BISS word is already updated in catalog, if so don't store again*/
                if(IsBISSWordAvailableInCatalog(biss_word,catalog_data,catalog_index) == FALSE)
                {
                    memcpy(catalog_data + (catalog_index * EPGE_NV_MAX_BISS_WORD_LENGTH),
                        biss_word, EPGE_NV_MAX_BISS_WORD_LENGTH);
                    catalog_index += 1;
                }
                nvram_index += 1;
            }
            else
            {
                /* No more biss words availabe in NVRAM */
                break;
            }
        }
    } /* End for loop */

    /* Check if there is at least one biss word available for the service */
    if (catalog_index != 0)
    {
        EPGE_DBG(("SetBissWordsInCatalog: Set catalog private data for progId = %ld",xtv_locator->loc.xtv_prog_id));

        status = ENGAPIXtvEimSetXTVEventPrivateData(xtv_locator, XTV_BISS_CONFIG, catalog_data,MAX_CATALOG_BISS_CONFIG_LENGTH);

        EPGE_DBG(("SetBissWordsInCatalog: Setting private data return status = %d", status));
    }

    return status;
}

static BOOLEAN IsBISSWordAvailableInCatalog(UBYTE *biss_word,UBYTE *catalog_data,USHORT catalog_index)
{
    USHORT word_index = 0;
    BOOLEAN is_same = FALSE;
    
    for (word_index = 0;word_index < catalog_index; word_index++)
    {
        catalog_index = (word_index * EPGE_NV_MAX_BISS_WORD_LENGTH);
        if (CompareBissWords(&catalog_data[catalog_index] ,biss_word) == TRUE)
        {
            is_same = TRUE;
            break;
        }
    }
    return is_same;
}

/* Get the biss word from catalog on the requested index */
static STATUS GetBissWordFromCatalog(_in_ XPROGRAM_ID rec_prog_id,_in_ UBYTE *biss_word,_in_ USHORT word_index)
{
    UBYTE catalog_data[MAX_CATALOG_BISS_CONFIG_LENGTH] = {0};
    LOCATOR xtv_locator = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT catalog_index = 0;
    USHORT length = 0;

    if (word_index < EPGE_MAX_BISS_WORD_IN_CATALOG)
    {
        xtv_locator.loc.xtv_prog_id = rec_prog_id;
        EPGE_DBG(("GetBissWordFromCatalog: Get Catalog private data for progId = %ld", rec_prog_id));

        xstatus = ENGAPIXtvEimGetXTVEventPrivateData(&xtv_locator, XTV_BISS_CONFIG,catalog_data, &length);

        EPGE_DBG(("GetBissWordFromCatalog: Setting private data return status = %d", xstatus));
        if (xstatus == XSTATUS_OK)
        {
            catalog_index = (word_index * EPGE_NV_MAX_BISS_WORD_LENGTH);
            if (CompareBissWords(&catalog_data[catalog_index] ,f_invalid_biss_word) != TRUE)
            {
                memcpy(biss_word,&catalog_data[catalog_index],EPGE_NV_MAX_BISS_WORD_LENGTH);
            }
            else
            {
                xstatus = XSTATUS_ERROR;
            }
        }
    }

    return xstatus;
}

/* Checks if the recording service is a BISS service */
static BOOLEAN IsBissRecordingService(_in_ SERVICE_REF *serv_ref,_in_ XCONNECTION xconn)
{
    USHORT count = 0;
    BOOLEAN is_biss = FALSE;

    for (count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
    {
        if (f_biss_service_state.is_valid[count] == TRUE)
        {
            if ((APPBASE_CompareDVBServiceRef(serv_ref, &f_biss_service_state.recording_biss_serv_ref[count]) == TRUE) &&
                f_biss_service_state.recording_xconn[count] == xconn)
            {
                is_biss = TRUE;
                break;
            }
        }
    }

    return is_biss;
}


/* Store the BISS recording service info (Service ref and Xconn) */
static void SetBissRecordingServiceInfo(_in_ SERVICE_REF *serv_ref,_in_ XCONNECTION xconn)
{
    USHORT count = 0;

    for (count = 0;count < EPGE_MAX_NUM_TUNERS;count++)
    {
        if (f_biss_service_state.is_valid[count] != TRUE)
        {
            EPGE_DBG(("SetBissRecordingServiceInfo record service info  stored at index [%d] ", count));
            f_biss_service_state.recording_biss_serv_ref[count] = *serv_ref;
            f_biss_service_state.is_valid[count] = TRUE;
            f_biss_service_state.recording_xconn[count] = xconn;
            break;
        }
    }
}

#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
/* Gets the Biss session word from NVRAM for the corresponding service to store in catalog*/
static STATUS GetBissWordFromNVRAMForRecording(_in_ SERVICE_REF *serv_ref, _out_ UBYTE *biss_word, USHORT *nv_index)
{
    STATUS status = ERROR;
    USHORT nvram_index,i = 0;
    NVRAM_BISS_CONFIG nvram_biss_config[EPGE_NV_MAX_BISS_WORDS] = {{0}};

    if (serv_ref != NULL && biss_word != NULL && nv_index != NULL)
    {
        status = STORAGE_GetBissConfigList(nvram_biss_config);
        EPGE_DBG(("GetBissWordFromNVRAMForRecording Nvram read status  %d ", status));
    }

    if (status == OK)
    {
        status = ERROR;

        for(nvram_index = *nv_index; nvram_index < EPGE_NV_MAX_BISS_WORDS; nvram_index++)
        {
            if ((BISS_CompareBissServiceRef(&(nvram_biss_config[nvram_index]), serv_ref)) == TRUE)
            {
                memcpy(biss_word,nvram_biss_config[nvram_index].biss_word, EPGE_NV_MAX_BISS_WORD_LENGTH);
                *nv_index = nvram_index;
                status = OK;
                break;
            }
        }
        if(status == ERROR)
        {
            *nv_index = 0;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GetBissWordFromNVRAMForRecording: Nvram read Failed "));
    }

    EPGE_DBG(("GetBissWordFromNVRAMForRecording for service id = %d status = %d ", serv_ref->service_id, status));
    EPGE_EXIT_DBG((" GetBissWordFromNVRAMForRecording "));

    return status;
}
#endif

BOOLEAN BISS_CompareBissServiceRef(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,
    _in_ SERVICE_REF *srv_ref)
{
    BOOLEAN is_equal = FALSE;
    if ((nvram_biss_config->service_id == srv_ref->service_id)
        && (nvram_biss_config->original_network_id == srv_ref->original_network_id)
        && (nvram_biss_config->transport_stream_id == srv_ref->transport_stream_id))
    {
        is_equal = TRUE;
    }
    EPGE_DBG(("BISS_CompareBissServiceRef:  is_equal= %ld", is_equal));
    return is_equal;
}

#endif /* FEATURE_BISS */



