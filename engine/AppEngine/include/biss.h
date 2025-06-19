/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  Interface to EPG Engine used by the package
*                         EPGEngine in the microchai Java VM
*  File Name           :  Biss.h
*  Author              :  Baskar A
*  Originated          :
*
*  Description         :  application interface to the Biss channel management
*                         module
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   baskara  $$Date:   Aug 20 2007 15:31:46  $
*
******************************************************************************/
#ifdef FEATURE_BISS
#ifndef _BISS_H_
#define _BISS_H_


#define ILLEGAL_BISS_INDEX  (0xfffe)

#define ILLEGAL_BISS_TIMEOUT_COMPONENT_ID (0xfffe)

#define ACTION_BISS_KEY_ADD (1)

#define ACTION_BISS_KEY_DELETE (2)

#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
/* Default Broadcaster defined biss service reference values */
#define BROADCASTER_DEFAULT_BISS_SERV_REF {0x1,0x0,0x0}

/* Default MDU defined biss service reference values */
#define MDU_DEFAULT_BISS_SERV_REF {0x2,0x0,0x0}
#endif
/*structure declarations*/
typedef struct
    _EMM_BISS_CONFIG
    {
        UBYTE       action_type;
        SERVICE_REF biss_serv_ref;
        UBYTE       bissWord[EPGE_NV_MAX_BISS_WORD_LENGTH];
    } EMM_BISS_CONFIG;

typedef enum biss_status
{
    NEW_BISS_SERVICE                = 0,
    BISS_SERVICE_NOT_AUTHORIZED,
    BISS_SERVICE_AUTHORIZED
} BISS_STATUS;

typedef struct
    _BISS_SERVICE_INFO
    {
        SERVICE_REF decoding_biss_serv_ref;
        BOOLEAN     is_decoding_biss_service;
        USHORT      biss_word_search_index;     /* last applied NVRAM index + 1 */
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
        BOOLEAN     is_default_broadcaster_key_search_complete;     /* Applicable for the decoding biss service */
        BOOLEAN     is_default_mdu_key_search_complete;             /* Applicable for the decoding biss service */
#endif
        BOOLEAN     pending_notify;             /* state for notifying BISS_SERVICE_NOT_AUTHORIZED */
        SERVICE_REF recording_biss_serv_ref[EPGE_MAX_NUM_TUNERS];
        XCONNECTION recording_xconn[EPGE_MAX_NUM_TUNERS];
        BOOLEAN     is_valid[EPGE_MAX_NUM_TUNERS];
        BISS_STATUS biss_status;
    } BISS_SERVICE_INFO;

typedef struct _BISS_CONFIG_DATA
{
    LOCATOR locator;
    UBYTE biss_word[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BISS_WORD_LENGTH)];
    UBYTE biss_key_type;
} BISS_CONFIG_DATA;

typedef struct _BISS_CONFIG_FILTER
{
    USHORT key_type_filter_mask;
}BISS_CONFIG_FILTER;

typedef struct _BISS_CONFIG_LIST
{
    BISS_CONFIG_DATA *biss_config;
    BISS_CONFIG_FILTER biss_filter;
    USHORT list_size;
} BISS_CONFIG_LIST;


typedef enum _BISS_KEY_TYPE_INDEX
{
#ifdef FEATURE_DEFAULT_BISS_KEY_HANDLING
    BISS_KEY_TYPE_BROADCASTER_DEFAULT,
    BISS_KEY_TYPE_MDU_DEFAULT,
#endif
    BISS_KEY_TYPE_SERVICE_SPECIFIC,
    MAX_KEY_TYPES
}BISS_KEY_TYPE;


/* callback for BISS Messages */
typedef void
    (*BISSStatusHandler)(USHORT status);

/*************************FUNCTION DECLARATIONS*******************************/

/********************FUNCTIONS EXPOSED TO NATIVE LAYER************************/

/******************************************************************************
Function    :   ENGAPIBISSRegisterBISSStatusHandler

Description :   Registers the handler in AppEngine

Parameters  :   _in_ BISSStatusHandler  handler: handler to be registered

Returns     :   Void
******************************************************************************/
void ENGAPIBISSRegisterBISSStatusHandler(_in_ BISSStatusHandler handler);

/******************************************************************************
Function    :   ENGAPIBISSGetListSize

Description :   Gives the list size of the Biss Config list saved in NVRAM according to
                the filter appplied.

Parameters  :   out_ USHORT *size - list size
                _in_ BISS_CONFIG_FILTER *biss_filter - filter applied from EPG

Returns     :   STATUS OK - If list could be retrieved from NVRAM succesfully and size
                 could be determined.
                ERROR - otherwise.
******************************************************************************/
STATUS ENGAPIBISSGetListSize(_out_ USHORT *size, _in_ BISS_CONFIG_FILTER *biss_filter);

/******************************************************************************
Function    :   ENGAPIBISSGetList

Description :   Gets the BISS config list from NVRAM.

Parameters  :   _out_ BISS_CONFIG_LIST *biss_config_list.

Returns     :  STATUS OK - If list could be retrieved from NVRAM succesfully
                      ERROR - otherwise.
******************************************************************************/
STATUS ENGAPIBISSGetList(_out_ BISS_CONFIG_LIST *biss_config_list);

/******************************************************************************
Function    :   ENGAPIBISSCommitList

Description :   Commits/Saves the BISS Config list into NVRAM

Parameters  : _out_ BISS_CONFIG_LIST *biss_config_list

Returns     :  STATUS OK - If successfully saved in NVRAM.
                      ERROR  - Otherwise.
******************************************************************************/
STATUS ENGAPIBISSCommitList(_in_ BISS_CONFIG_LIST *biss_config_list);


/********************FUNCTIONS INTERNAL TO APPENGINE *************************/



/****************************************************************************************/
/* Function: BISS_RegisterForXDebug 														*/
/*																						*/
/* Description: Function To Register the BISS component with XDebug 								*/
/*			   																			*/
/* Returns:None																			*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
/*****************************************************************************************/
void
    BISS_RegisterForXDebug(void);



/****************************************************************************************/
/* Function: BISS_InitGlobals 																*/
/*																						*/
/* Description: Function To Initialize Unitialized global variables 									*/
/*			   																			*/
/* Returns: 																				*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
/*****************************************************************************************/
void BISS_InitGlobals(void);

/******************************************************************************
Function    :   BISS_HandleServiceStatus

Description :   Handle for BISS which is applying BISS words to decode the stream

Parameters  :   _in_ ULONG event: event type posted
                _in_ void *payload: contains the component status

Returns     :   STATUS returns OK
******************************************************************************/
STATUS
    BISS_HandleServiceStatus(_in_ ULONG event, _in_ void *payload);

/******************************************************************************
Function    :   BISS_NewBISSServiceHandler

Description :   Handler for EV_CA_NEW_BISS_PROGRAM

Parameters  :   _in_ ULONG event: event type posted
                _in_ void *payload: contains the component status

Returns     :   STATUS returns OK
******************************************************************************/
STATUS
    BISS_NewBISSServiceHandler(_in_ ULONG event, _in_ void *payload);

/******************************************************************************
Function    :   BISS_ClearBissDecodingServiceState

Description :   Clears the BISS decoding service status info

Parameters  :   NONE

Returns     :   Void
******************************************************************************/
void
    BISS_ClearBissDecodingServiceState(void);

/******************************************************************************
Function    :   BISS_GetBissWordFromNVRAM

Description :   Gets the Biss session word from NVRAM for the corresponding service

Parameters  :   SERVICE_REF serv_ref, UBYTE biss_word,USHORT nvram_index

Returns     :   STATUS
******************************************************************************/
STATUS
    BISS_GetBissWordFromNVRAM(_in_ SERVICE_REF *serv_ref, _out_ UBYTE *biss_word,
        _in_out_ USHORT *nvram_index);

/******************************************************************************
Function    :   BISS_ProcessBissKeyUpdates

Description :   Parse the EMM received for BISS key words update in NVRAM

Parameters  :   payload

Returns     :   STATUS
******************************************************************************/
STATUS
    BISS_ProcessBissKeyUpdates(_in_ UBYTE *payload);

/******************************************************************************
Function    :   BISS_HandleRecordStartNotification

Description :   Handles the record start notification if it is for the BISS service.

Parameters  :   [IN] LOCATOR
                [IN] XCONNECTION

Returns     :   STATUS
******************************************************************************/
STATUS
    BISS_HandleRecordStartNotification(_in_ LOCATOR *xtv_locator,_in_ XCONNECTION xconn);

/******************************************************************************
Function    :   BISS_ClearBissRecordingServiceState

Description :   Clear the BISS recording service status info

Parameters  :   [IN] XCONNECTION

Returns     :   None
******************************************************************************/
void
    BISS_ClearBissRecordingServiceState(_in_ XCONNECTION xconn);

/******************************************************************************
Function    :   BISS_HandleEITPFNotification

Description :   Handle the EIT PF notification to try all the keys for the new
                event if video is not running

Parameters  :   [IN] LOCATOR - Service Locator

Returns     :   None
******************************************************************************/
void
    BISS_HandleEITPFNotification(_in_ LOCATOR *serv_loc);

/******************************************************************************
Function    :   BISS_RefreshBISSListOnFTAUpdate

Description :   Function updates the BISS list in NVRAM on FTA update.

Parameters  :   [OUT] NVRAM_BISS_CONFIG *biss_list
                       [OUT] BOOLEAN *is_refreshed

Returns     :   STATUS OK - If biss list was acquired successfully, else ERROR;
                *is_refreshed - If the biss list is refreshed with updated values.
******************************************************************************/
STATUS BISS_RefreshBISSListOnFTAUpdate( _out_ NVRAM_BISS_CONFIG *biss_list,
    _out_ BOOLEAN *is_refreshed);

/******************************************************************************
Function    :   BISS_FindFreeNVRAMSlot

Description :   Function updates the BISS list in NVRAM on FTA update.

Parameters  :   [IN] NVRAM_BISS_CONFIG *nvram_biss_config
                _out_ USHORT *nvram_index: Index which is free .
                _in_ USHORT nv_start_idx : Start index to search from for
                    free nvram index.
                _in_ USHORT max_biss_entries : Max entries to search in.

Returns     :   STATUS OK - If free index is found, else ERROR
******************************************************************************/
STATUS BISS_FindFreeNVRAMSlot(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,_out_ USHORT *nvram_index,
    _in_ USHORT nv_start_idx, _in_ USHORT max_biss_entries);

/******************************************************************************
Function    :   BISS_CompareBissServiceRef

Description :   Function compares the service ref with the ones stored in NVRAM.

Parameters  :   [IN] NVRAM_BISS_CONFIG *nvram_biss_config
                       [IN] SERVICE_REF *srv_ref

Returns     :   BOOLEAN TRUE: if serv ref are same , else FALSE.
******************************************************************************/
BOOLEAN BISS_CompareBissServiceRef(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,
    _in_ SERVICE_REF *srv_ref);


/******************************************************************************
Function    :   ENGAPIGetBISSServiceInfo

Description :   Returns the BISS_SERVICE_INFO which has biss related info of a
                tuned service.

Parameters  :   void

Returns     :  BISS_SERVICE_INFO*
******************************************************************************/
BISS_SERVICE_INFO* ENGAPIGetBISSServiceInfo(void);

#endif /*#ifndef _BISS_H_*/
#endif /* FEATURE_BISS */
