/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  Interface to EPG Engine used by the package
*                         EPGEngine in the microchai Java VM
*  File Name           :  Parental.h
*  Author              :  LatishG
*  Originated          :  24/08/05
*
*  Description         :  Parental Rating management module
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   latishg  $$Date:   Jun 08 2007 20:21:08  $
*
******************************************************************************/

#ifndef  _PARENTAL_H_
#define _PARENTAL_H_

/*
    PARENTAL RATING RELATED EVENTS
*/

typedef enum
    _PARENTAL_EVENT
    {
        PARENTAL_EVENT_NONE,                        /* 0*/
        PARENTAL_EVENT_CHANNEL_CHANGE,              /* 1*/
        PARENTAL_EVENT_NEW_PMT_UPDATE,              /* 2*/
        PARENTAL_EVENT_EIT_PF_CHANGE,               /* 3*/
        PARENTAL_EVENT_VALID_PIN_ENTRY,             /* 4*/
        PARENTAL_EVENT_FROM_STANDBY,                /* 5*/
        PARENTAL_EVENT_SMART_CARD_RESET,            /* 6*/
        PARENTAL_EVENT_SMART_CARD_READY,            /* 7*/
        PARENTAL_EVENT_RATING_PROBLEM,              /* 8*/
        PARENTAL_EVENT_USER_RATING_CHANGE,          /* 9*/
        PARENTAL_EVENT_MW_PARENTAL_RATING,          /* 10*/
        PARENTAL_EVENT_SERVICE_RUNNING,             /* 11*/
        PARENTAL_EVENT_SERVICE_UNAVAILABLE          /* 12*/
    } PARENTAL_EVENT;


/*
    PARENTAL HANDLER RETURN STATUS
*/

typedef enum
    _PARENTAL_STATUS
    {
        PARENTAL_STATUS_OK,
        PARENTAL_STATUS_REPORT_PROBLEM,
        PARENTAL_STATUS_ERROR
    } PARENTAL_STATUS;


typedef struct
    _PL_PARENTAL_EVENT
    {
        PARENTAL_EVENT event;
        LOCATOR evt_ref;
        BOOLEAN force;
        TAG private_data;
    } PL_PARENTAL_EVENT;

/* Structure is used to define Parental Rating configure data*/
typedef struct _PARENTAL_RATING_CONFIG
{
    BOOLEAN is_av_shown_on_timeOut;
    BOOLEAN is_pr_enabled_for_FTA;
    USHORT default_timeout;
}PARENTAL_RATING_CONFIG;

/****************Functions Internal To AppEngine ******************************/

/* Its function just verify FD is properly defined */
void PARENTAL_Init(void);

/* Handler for parental rating related events */
PARENTAL_STATUS
    PARENTAL_Handler(PL_PARENTAL_EVENT *payload);

/*  Determine whether current service is parentally locked and EPG is in waiting
    state, for user to enter valid PIN to override the restriction */
BOOLEAN
    PARENTAL_IsWaitingForOverride(void);

BOOLEAN
    PARENTAL_IsParentalViewingProblem(void);

void
    PARENTAL_ClearParentalViewingProblem(void);

void
    PARENTAL_ClearParentalTimer(void);

/***********************************************************************************************
 *  Function Name : PARENTAL_HandleStreamStop
 *
 *  Description   : This function is called on stream stop. This will set the parental
 *                  state to "WAITING_FOR_LOCKED_CHANNEL" and also sets the timer.
 *
 *  Arguments In  : void
 *
 *  Returns       : void
 *
 **********************************************************************************************/
void PARENTAL_HandleStreamStop(TAG private_data);

/***********************************************************************************************
 *  Function Name : PARENTAL_GetUserRetriction
 *
 *  Description   : This function is called on get restriction enabled by Engine
 *
 *  Arguments In  : void
 *
 *  Returns       : STATUS
 *
 **********************************************************************************************/
STATUS PARENTAL_GetUserRetriction(UBYTE *user_restrictions);

#endif  /* _PARENTAL_H_*/
