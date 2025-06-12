/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/



/******************************************************************************\
  Include files
\******************************************************************************/


/******************************************************************************\
  Definitions
\******************************************************************************/

#ifndef _PLAYER_INTERNAL_H_
#define _PLAYER_INTERNAL_H_



#include "type.h"
#include "uplayer.h"
#include "uplugin.h"


#define PLAYER_MAXIMUM_CLIENTS_SUPPORTED  (5) /* App engine, AppEngine httpagent and MSP, 2 added for MGW feature */


typedef enum _PLAYER_INPUT
{
    PLAYER_INPUT_START = 0,                 /* Post star instructure */
    PLAYER_INPUT_STARTED = 1,               /* Post started notification */
    PLAYER_INPUT_START_ERROR = 2,           /* Some error occurred during start */
    PLAYER_INPUT_START_SUSPENDED = 3,       /* Some issue happenned temporarily */
    PLAYER_INPUT_PLAY_ERROR = 4,            /* Error happenned during start playback  */
    PLAYER_INPUT_PLAY_SUSPENDED = 5,        /* Some issue happenned temporarily */  
    PLAYER_INPUT_RESUME_LOP = 6,            /* Resume from suspended state (start or play)*/    
    PLAYER_INPUT_STOP = 7,                  /* Trigger stop process */
    PLAYER_INPUT_STOP_ERROR = 8,            /* Some error (irrecoverable)occurred during stop */
    PLAYER_INPUT_STOPPED = 9,               /* Stop operation is completed for the particular plugin */
    PLAYER_INPUT_LAST = 10                  /* End of input enum */
        
}   PLAYER_INPUT;


typedef struct player_client_info{
    UBYTE                           ClientName [ PLAYER_CLIENT_NAME_SIZE]; /* Client name which will be used as identification and debugging */
    BOOLEAN                         IsInUse;    /* If the client slot is free or not */
    PLAYER_CLIENT_CALLBACK_FUNC     cbFunc;     /* Callback function which should be invoked on notifying event to client */
    PLAYER_NOTIFY_EVENT_MASK        EventMask;  /* Mask of the event group in which the client is interested in */  
    LONG                            client_data;/* Optional data info which will be passed along with the callback */
    
} PLAYER_CLIENT_INFO;

/*
 * Structure that contains information about any particular play session 
 * of any particular plug-in type
 * it contains information like the content type and state of that particular 
 * instance, source and destination
 */

typedef struct player_instance{
    PLAYER_SESSION_TYPE         pType;
    BOOLEAN                     isInUse;    /* TRUE - if the instance is under use FALSE otherwise*/
    PLAYER_SESSION_STATE_ENUM   state;
    PLAYER_SESSION_HANDLE       hPlayer;    /* Handle to actual playback instance in plug-in */
    UBYTE                       content_id[MAX_CONENTID_STRING_SIZE];
    ULONG                       context_id;
    ULONG                       session_user_data;
    ULONG                       session_reference_index;
    ULONG                       param1;
    ULONG                       param2;
    void*                       error_reason;
} PLAYER_SESSION_INSTANCE;

/*
 * Structure containing information about each plug-in reigsterd with unified player
 * it contains content type and initialization function pointer and 
 * handle all instances of that plug-in type
 * His handle is the reference to the actual actual session array
 */

typedef struct player_plug_in_instance{
    
    PLAYER_SESSION_TYPE         pType;  
    BOOLEAN                     IsInUse;
    PLAYER_PLUGIN_PARAMS        plugin_init_params;
    USHORT                      NoOfInstances;
    PLAYER_SESSION_INSTANCE     sessions[MAX_SESSIONS_PER_PLUGIN]; /* Handle to the client plug-in sessions */  

}  PLAYER_PLUGIN_INSTANCE;

typedef STATUS (*FSM_ACTION) (void*);

typedef struct _fsm_entry {
    
    USHORT      state;              /* state to which this transition belongs or FSM_ALL_STATES */
    USHORT      input;              /* input on which the transition works */
    USHORT      new_state;          /* new state */
    FSM_ACTION action;          /* action on this transition */
    char        *state_str;         /* to support trace */
    char        *input_str;         /* to support trace */
    
} FSM_ENTRY;



/*------------------------------------------------------------------------------------------------------*/
/*                                      DEBUG APIS                                                      */
/*------------------------------------------------------------------------------------------------------*/

#ifdef ENABLE_UNIFIED_PLAYER_DEBUG

#define PLAYER_LOW_REPORT_0(flags,fmt) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__)
#define PLAYER_LOW_REPORT_1(flags,fmt,p1) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__,p1)
#define PLAYER_LOW_REPORT_2(flags,fmt,p1,p2) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__,p1,p2)
#define PLAYER_LOW_REPORT_3(flags,fmt,p1,p2,p3) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__,p1,p2,p3)
#define PLAYER_LOW_REPORT_4(flags,fmt,p1,p2,p3,p4) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__,p1,p2,p3,p4)
#define PLAYER_LOW_REPORT_5(flags,fmt,p1,p2,p3,p4,p5) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__,p1,p2,p3,p4,p5)
#define PLAYER_LOW_REPORT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__,p1,p2,p3,p4,p5,p6)
#define PLAYER_LOW_REPORT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define PLAYER_LOW_REPORT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define PLAYER_LOW_REPORT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define PLAYER_LOW_REPORT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    printf("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", "UNIFIED_PLAYER", __FILE__, __FUNC__, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#else
#define PLAYER_LOW_REPORT_0(flags,fmt)                                          /* No Operation */
#define PLAYER_LOW_REPORT_1(flags,fmt,p1)                                       /* No Operation */
#define PLAYER_LOW_REPORT_2(flags,fmt,p1,p2)                                    /* No Operation */
#define PLAYER_LOW_REPORT_3(flags,fmt,p1,p2,p3)                                 /* No Operation */
#define PLAYER_LOW_REPORT_4(flags,fmt,p1,p2,p3,p4)                              /* No Operation */
#define PLAYER_LOW_REPORT_5(flags,fmt,p1,p2,p3,p4,p5)                           /* No Operation */      
#define PLAYER_LOW_REPORT_6(flags,fmt,p1,p2,p3,p4,p5,p6)                        /* No Operation */
#define PLAYER_LOW_REPORT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)                     /* No Operation */  
#define PLAYER_LOW_REPORT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)                  /* No Operation */
#define PLAYER_LOW_REPORT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)               /* No Operation */
#define PLAYER_LOW_REPORT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)          /* No Operation */
#endif

/******************************************************************************\
  Functions prototypes
\******************************************************************************/

STATUS PLAYER_GetSession ( 
                _in_ PLAYER_SESSION_HANDLE      hPlayer,
                _out_ PLAYER_SESSION_INSTANCE   **session_param );

STATUS PLAYER_GetPluginParams (
                _in_    PLAYER_SESSION_TYPE     session_type,
                _out_   PLAYER_PLUGIN_PARAMS    **plugin_fp );

void PLAYER_Lock ( void );

void PLAYER_Release ( void );

PLAYER_SESSION_TYPE PLAYER_GetPluginType  (UBYTE *content_id, 
                                           PLAYER_TYPE_ENUM play_type, 
                                           PLAYER_SOURCE_DEVICE_TYPE source_device_type,
                                           PLAYER_DESTINATION_DEVICE_TYPE destn_device_type);

PLAYER_SESSION_HANDLE PLAYER_GenerateHandle (PLAYER_SESSION_TYPE session_type);

void PLAYER_UpdatePluginHandle (PLAYER_SESSION_HANDLE player_handle, PLAYER_SESSION_HANDLE plugin_handle, ULONG plugin_specific_index);

STATUS PLAYER_ValidateHandle ( PLAYER_SESSION_HANDLE player_handle );

STATUS PLAYER_FreeSession ( PLAYER_SESSION_HANDLE   player_handle);

STATUS PLAYER_HandleStateTransition (PLAYER_SESSION_INSTANCE *session, ULONG param);

void PLAYER_ConvertStatetoInput (
                    PLAYER_SESSION_STATE_ENUM   current_state,
                    PLAYER_SESSION_STATE_ENUM   new_state, 
                    PLAYER_INPUT                *player_input );

STATUS PLAYER_NotifyClients (
                        PLAYER_SESSION_INSTANCE *session,
                        PLAYER_NOTIFY_ENUM      notification,
                        ULONG                   param1,
                        ULONG                   param2 );

STATUS PLAYER_HandleFSMInput ( 
                    _in_ PLAYER_SESSION_INSTANCE     *session, 
                    _in_ PLAYER_INPUT               player_input );

#endif /* _PLAYER_INTERNAL_H_ */

