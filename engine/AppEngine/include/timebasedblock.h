/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Time based Blocked module                           *
*  File Name           :  Timebasedblock.h                                    *
*  Author              :  Kunal Kishor                                        *
*                                                                             *
*  Description         :  This module enables the viewer to block all the     *
*                         services from normal viewing and playback of        *
*                      :  recorded contents, for specified time period .      *
*                         State could be overided by entering the pin         *
*******************************************************************************/
#ifdef FEATURE_TIME_BASED_BLOCK

#ifndef _TIME_BASED_BLOCK_H_
#define _TIME_BASED_BLOCK_H_

/*Time based block External Events . These events are mapped to state
    machine event internally in c file */
typedef enum _TIME_BASED_BLOCK_EV
{
    TIME_BASED_BLOCK_EV_NONE                    = 0,
    TIME_BASED_BLOCK_EV_INIT                    = 1, /*Event generated to trigger initialization */
    TIME_BASED_BLOCK_EV_STANDBY_EXIT            = 2, /*Event generated to Standby Exit*/
    TIME_BASED_BLOCK_EV_SC_INSERTED             = 3, /*Event generated to Smart Card Reinserted*/
    TIME_BASED_BLOCK_EV_CHANNEL_CHANGE          = 4, /*Event generated to Channel Change*/
    TIME_BASED_BLOCK_EV_CONFIG_CHANGE           = 5  /*Event genrated on storage config change */
} TIME_BASED_BLOCK_EVENT;


/*Time Based Mode */
#define TIME_BASED_BLOCKED_DISABLED (0)   /*false, if mode is disable*/
#define TIME_BASED_BLOCKED_ENABLED  (1)   /*true, if mode is enabled*/

/*Time based States */
typedef enum _TIME_BASED_RECURRENCE_MODE
{
    TIME_BASED_RECURRENCE_MODE_REPEAT,                 /*Repeat mode   */
    TIME_BASED_RECURRENCE_MODE_ONCE                    /*Only for once */
}TIME_BASED_RECURRENCE_MODE;
/*Time based States */
typedef enum _TIME_BASED_BLOCKED_STATE
{
    TIME_BASED_BLOCKED_STATE_UNBLOCKED,                 /*Unblocked state , Av is shown */
    TIME_BASED_BLOCKED_STATE_BLOCKED                    /*Blocked state , Av is blocked */
}TIME_BASED_BLOCKED_STATE;

typedef enum _TIME_BASED_BLOCKED_MODE
{
    TIME_BASED_BLOCKED_MODE_INVALID,                 
    TIME_BASED_BLOCKED_MODE_SERVICE_LOCK,                 /*Seleceted services are blocked */
    TIME_BASED_BLOCKED_MODE_MASTER_LOCK                    /*All Serives are blocked */
}TIME_BASED_BLOCKED_MODE;

/*Time based paylod */
typedef struct _PL_TIME_BASED_BLOCKED_STATUS
{
    CONTEXT_ID context_id;
}PL_TIME_BASED_BLOCKED_STATUS;

/*****************************************************************************
* Function Name : ENGAPITimeBasedBlockOverrideBlocking
* Description   : This interface temporarily overrides the timebased restrictions
*                 for the current time period
* @param[_in_]  : void
* @return       : Returns the status of the request as STATUS.
*                  Possible values are
*                   OK - System has overirde Time based block successfully
*                   ERROR -System has failed to overirde Time based block
*****************************************************************************/
BOOLEAN ENGAPITimeBasedBlockOverrideBlocking(void);

/*****************************************************************************
*
* Function Name :  TIMEBASEDBLOCK_EventHandler
* Description   :  Interface to handle multiple event for time based block module.
*                  Box process the event and moves to next state depending state
                   machine matrix
* @param[_in_]  : Input value as input event
                   Possible value are
                   IIME_BASED_BLOCK_EV_INIT
                   TIME_BASED_BLOCK_EVENT_STANDBY_EXIT
                   TIME_BASED_BLOCK_EVENT_SMART_CARD_INTERTED
                   TIME_BASED_BLOCK_STREAM_CHANGE
                   TIME_BASED_BLOCK_EVENT_CONFIG_CHANGE
* @return       : void
*****************************************************************************/
void TIMEBASEDBLOCK_EventHandler(_in_ TIME_BASED_BLOCK_EVENT event);

/*****************************************************************************
* Function Name : ENGAPITimeBasedBlockGetCurrentState
* Description   : Interface to get the current time based state
* @param[_in_]  : void
* @return       : Returns gets the current state as TIME_BASED_BLOCKED_STATE
*                   Possible values are
*                   TIME_BASED_UNBLOCKED - Unblocked state
*                   TIME_BASED_BLOCKED - Blocked state
*****************************************************************************/
TIME_BASED_BLOCKED_STATE ENGAPITimeBasedBlockGetCurrentState(void);

/*****************************************************************************
* Function Name : TIMEBASEDBLOCK_InitGlobals
* Description   : This Interface initalize these static global varaible
* @param[_in_]  : void
* @return       : void
*****************************************************************************/
void TIMEBASEDBLOCK_InitGlobals(void);

BOOLEAN TIMEBASEDBLOCK_IsBoxInBlockPeriod(TIME_BASED_BLOCKED_MODE mode);

STATUS TIMEBASEDBLOCK_CalculateWaitDuration(TIME_BASED_BLOCKED_MODE mode,TIME_BASED_BLOCKED_STATE to_state,ULONG *duration);

#endif /*_TIME_BASED_BLOCK_H_*/
#endif /*FEATURE_TIME_BASED_BLOCK*/

