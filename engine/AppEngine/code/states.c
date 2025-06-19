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
*  Task/Module Name    :  States control Module                               *
*  File Name           :  States.c                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG States                   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.4  $$Author:   ramarajb  $$Date:   12 Oct 2006 17:56:00  $ *
*                                                                             *
******************************************************************************/

#include <time.h>
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apisvm.h"

#include "apisienq.h"

#include "memcfg.h"
#include "appbase.h"
#include "states.h"
#include "applog.h"
#include "appmgrevent.h"

#if (defined _DEBUG  || defined WIN32)
	#define EPGE_DBG(params) \
	{ \
		  APPENG_INFO_HDR; \
		  EPGE_STATES_DBG(params); \
	}
#else
	#define EPGE_DBG(params)
#endif

#define MAX_STATE_NAME_LENGTH 25

/* for debug messages only in ChangeState() */
extern OSDSTATE native_state;
extern OSDSTATE TriggerPage_State;
extern OSDSTATE engine_state;
extern OSDSTATE ErrorMessage_state;
/* previous state */
extern OSDSTATE *f_PrevState;

extern void HandlePendingMarkerEvent(void);
extern BOOLEAN ENGAPISystemisGraphicsPlaneReConfigRequired(void);

/* stored default, main, and standby event handlers */
static EVENTHDL *app_default_event_handler = NULL;


/* Flags whether the Browser can be started in the current state */
static BOOLEAN f_bCanShowBrowser = FALSE;

static ENGINE_TYPE          engine_type = E_NONE;
static APPLICATION_TYPE     application_type = A_NONE;


/*********************Static Functions*****************************/
static void GetStateName(OSDSTATE *current_state, BYTE* state_name, USHORT str_size);


/*********************External Functions exposed*****************************/

/*****************************************************************************
*
* Function Name :   ENGAPIStatesSetApplicationType
* Description   :   Set the Current Engine Type
* Parameters    :   new_app_type the new application type
* Changes       :
* Returns       :   None
*
*****************************************************************************/
void
    ENGAPIStatesSetApplicationType(APPLICATION_TYPE new_app_type)
    {
        ONSCREEN_APP_TYPE app_type = ONSCREEN_APP_TYPE_NONE;
        EPGE_ENTRY_DBG(("ENGAPIStatesSetApplicationType"));
        EPGE_DBG(("ENGAPIStatesSetApplicationType:Set Application Type from %d -- > %d", application_type, new_app_type));
        switch(new_app_type)
        {
            case A_NONE:
                app_type = ONSCREEN_APP_TYPE_NONE;
                break;
            case A_EPG:
                app_type = ONSCREEN_APP_TYPE_EPG;
                break;
            case A_ITV:
                app_type = ONSCREEN_APP_TYPE_ITV;
                break;
        }
        application_type = new_app_type;
        APISetCoreConfigParam(RUNNING_APP_TYPE, (TAG)app_type);
        EPGE_EXIT_DBG(("ENGAPIStatesSetApplicationType"));
    }


/*****************************************************************************
*
* Function Name :   ENGAPIStatesGetApplicationType
* Description   :   Get the Current Application Type
* Parameters    :
* Changes       :
* Returns       :   APPLICATION_TYPE
*
*****************************************************************************/
APPLICATION_TYPE
    ENGAPIStatesGetApplicationType(void)
    {
        return application_type;
    }

/****************Functions Internal To AppEngine ******************************/

/*****************************************************************************
*
* Function Name :   GetEngineType
* Description   :   Get the Current Engine Type
* Parameters    :
* Changes       :
* Returns       :   ENGINE_TYPE
*
*****************************************************************************/
ENGINE_TYPE
    GetEngineType(void)
    {
        return engine_type;
    }

/*****************************************************************************
*
* Function Name :   SetEngineType
* Description   :   Set the Current Engine Type
* Parameters    :   new_eng_type the new engine type
* Changes       :
* Returns       :   None
*
*****************************************************************************/
void
    SetEngineType(ENGINE_TYPE new_eng_type)
    {
        EPGE_DBG(("SetEngineType:Set Engine Type from %d -- > %d ", engine_type, new_eng_type));
        engine_type = new_eng_type;
    }

/*****************************************************************************
*
* Function Name :   ChangeState
* Description   :   Change the state of the EPG Engine state machine, using the
*                   Properties in OSDSTATE new_state
*                   Register a new Default (BootJava) handler
*                   Call the Display() function associated with that state,
*                   stored in the OSDSTATE structure
* Parameters    :
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
void
    ChangeState(OSDSTATE *new_state)
    {
        /* Will treat a NULL next_state as meaning 'change to the current state' e.g. refresh */
        USHORT obj_no;
        static OSDSTATE *current_state = NULL;
        OSDSTATE *next_state;
        ULONG ticks = 0;
        BYTE current_state_name [MAX_STATE_NAME_LENGTH] = {0};
        BYTE new_state_name [MAX_STATE_NAME_LENGTH] = {0};

        EPGE_ENTRY_DBG(("ChangeState"));
        APIGetOSTime(&ticks);

        GetStateName(current_state, current_state_name, MAX_STATE_NAME_LENGTH);
        GetStateName(new_state, new_state_name, MAX_STATE_NAME_LENGTH);

        EPGE_DBG(("-->Change state at t=%lu from %s to %s ",
            ticks, current_state_name, new_state_name));

        if (new_state)
        {
            next_state=new_state;
            f_PrevState = current_state;
        }
        else
        {
            next_state=current_state;
        }

        if(next_state)
        {
            if(current_state)
            {
                current_state->Exit(current_state); /* call engine_Remove() etc... */
                /* Delete the objects associated with the current state */
                for(obj_no=0; obj_no<current_state->num_objs; obj_no++)
                {
                    APIDeleteObject(current_state->obj_tag[obj_no]);
                }
            }

            if (ENGAPISystemisGraphicsPlaneReConfigRequired())
            {
                /* Check to see if the number of OSD lines has changed etc. */
#ifndef	ENABLE_ANDROID_SUPPORT
              SetupOSD();
#endif	//ENABLE_ANDROID_SUPPORT
            }

            /* Register the Default handler list of the next state */
            if (new_state == &engine_state)
            {
                EPGE_DBG(("ChangeState: setting Default handler to evnt_hndl_default"));
            }
            if (new_state == &TriggerPage_State)
            {
                EPGE_DBG(("ChangeState: setting Default handler to NULL"));
            }
            if (new_state == &native_state)
            {
                EPGE_DBG(("ChangeState: setting Default handler to evnt_hndl_norm"));
            }

            SetDefaultHandlerList((EVENTHDL *)(next_state->handler_list));

            /* Call the Display function associated with the next state,
                eg. engine_Display(), nativeDisplay(), etc... */

			#if !defined(ENABLE_ANDROID_SUPPORT) || defined(ENABLE_ANDROID_DROID_SETUP)
				next_state->Display(next_state);
			#endif  //!ENABLE_ANDROID_SUPPORT || ENABLE_ANDROID_DROID_SETUP

            /* If the next state will allow us to show the Browser */
            if (next_state == &native_state)
            {
                f_bCanShowBrowser = TRUE;

                /* Handle any pending marker event; this ensures that
                   marker events are only sent when we are in a valid
                   state for showing the Browser */
                HandlePendingMarkerEvent();
            }
            else
            {
                f_bCanShowBrowser = FALSE;
            }

            current_state = next_state;
        }
        EPGE_EXIT_DBG(("ChangeState"));
    }


/*****************************************************************************
*
* Function Name :   GotoPreviousState
* Description   :   Go back to the previous state
*
* Parameters    :   None
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS
    GotoPreviousState(void)
    {
        STATUS status=ERROR;

        if (f_PrevState)
        {
            if (f_PrevState == &ErrorMessage_state)
            {
                ChangeState(&native_state);
                status = OK;
            }
            else
            {
                ChangeState(f_PrevState);
                status = OK;
            }
        }
        EPGE_DBG(("GotoPreviousState: Return status = %u", status));
        return(status);
    }

/*****************************************************************************
*
* Function Name :   GetDefaultHandlerList
* Description   :   Get stored default event handler
*
* Parameters    :   None
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS
    GetDefaultHandlerList(EVENTHDL **event_hdl)
    {
        *event_hdl = app_default_event_handler;
        return (OK);
    }

/*****************************************************************************
*
* Function Name :   SetDefaultHandlerList
* Description   :   Set and store default event handler
*
* Parameters    :   None
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS
    SetDefaultHandlerList(EVENTHDL *event_hdl)
    {
        STATUS status;

        EPGE_ENTRY_DBG(("SetDefaultHandlerList"));
        status = APPMGR_SetDefaultHandlerList(event_hdl);
        if (status == OK)
        {
            app_default_event_handler = event_hdl;
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR:Failed to Set Default handler!"));
        }
        EPGE_EXIT_DBG(("SetDefaultHandlerList"));
        return status;
    }

/*****************************************************************************
*
* Function Name : CanShowBrowser
* Description   : Determines whether we are allowed to show (start) the
*                 Browser in the current state
*
* Parameters    :
*
* Changes       :
* Returns       : BOOLEAN - TRUE if we can, otherwise FALSE
*
*****************************************************************************/
BOOLEAN
    CanShowBrowser(void)
    {
        return f_bCanShowBrowser;
    }


/*********************Static Functions*****************************/
static void GetStateName(OSDSTATE *current_state, BYTE* state_name, USHORT str_size)
{
    if (current_state == NULL)
    {
        strncpy((char*)state_name, "NULL ", str_size);
    }

    else if (current_state == &native_state)
    {
        strncpy((char*)state_name, "native_state ", str_size);
    }

    else if (current_state == &TriggerPage_State)
    {
        strncpy((char*)state_name, "TriggerPage_State ", str_size);
    }

    else if (current_state == &engine_state)
    {
        strncpy((char*)state_name, "engine_state ", str_size);
    }

    else if (current_state == &ErrorMessage_state)
    {
        strncpy((char*)state_name, "ErrorMessage_state ", str_size);
    }

}


