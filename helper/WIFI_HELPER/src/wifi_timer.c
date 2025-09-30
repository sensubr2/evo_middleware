/**
*   @file wifi_timer.c
*
*
*   Copyright (c) NDS Limited 2011
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*
*----------------------------------------------------------------------
*   This file provides the functionality of timer.
*   Following functionality is provided
*       - to register the timers
*       - to set the timer values of the registered timers
*       - to delete the registered timers
*       - to delete all the timers 
*       - a tick function - wifi_tick_timer which has to be called every second, if bTimerCheckRequired is set to true.
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <fcntl.h>
#include <unistd.h>

#include "wifi_handler.h"
#include "wifi_timer.h"
#include "wifi_supp_pae_sm.h"


/**
*   @brief timer list head
*/
static WifiTimerList *timerListHead = NULL;

/**
*   @brief timer list head
*/
static WifiTimerList *timerListTail = NULL;

/**
*   @brief This variable is set to true, if a timer is activated.
*          When this variable is set to true, wifi_manager thread, should call wifi_tick_timer function every second.
*          wifi_tick_timer function decrements the timer values of registered timers and call the registered functions
*          when the timer value reaches 0.
*          This variable is set to false, if there are no timers activated.
*
*   @comment - this is not a great design as wifi_manager thread has to extern this variable.
*              Need to think of a proper design
*/
bool bTimerCheckRequired;


/**
*   @brief This function adds a timer to the timer list
*   @param[in] ifName - name of the interface device on which this timer has to be added
*   @param[in] wifiTimer - the caller should fill the WifiTimer structure with a timer id and initialize with proper values before calling this function.
*/
void wifi_add_timer(const char *ifName,WifiTimer *wifiTimer)
{
    WifiTimerList *timerList;

    /* allocate  a WifiTimerList object */
    timerList = malloc(sizeof(WifiTimerList));

    if(!timerList)
    {
        WIFIH_INFO(("malloc failed :"));
        return;
    }
    memset(timerList,0,sizeof(WifiTimerList));

    /* store the interface name and initial timer parameters */
    strcpy(timerList->ifName,(char *)ifName);
    timerList->wifiTimer.timerId = wifiTimer->timerId;
    timerList->wifiTimer.timerValue = wifiTimer->timerValue;
    timerList->wifiTimer.wifi_timer_expired_fn = wifiTimer->wifi_timer_expired_fn;
    timerList->next = NULL;

    /* update the timer list head and tail */
    if(timerListHead == NULL)
    {
        timerListHead = timerList;
        timerListTail = timerList;
    }
    else
    {
        timerListTail->next = timerList;
        timerListTail = timerList;
    }
        
}


/**
*   @brief This function removes a timer from the timer list with timerId
*/
void wifi_remove_timer(int timerId)
{
    WifiTimerList *timerList = NULL;
    WifiTimerList *prev = NULL;
    

    do
    {
        /* search for the WifiTimerList with the matching timerId in the timer list */

        /* check if the timerId is in the first object */
        if(timerListHead->wifiTimer.timerId == timerId)
        {
            timerList = timerListHead;
            timerListHead = timerListHead->next;
            free(timerList);

            if(timerListHead == NULL)
                timerListTail = NULL;
            
            break;
        }

        timerList = timerListHead;

        /* loop through the timer list searching for timerId */
        while(timerList)
        {
            if(timerList->wifiTimer.timerId == timerId)
                break;

            prev = timerList;
            timerList = timerList->next;
        }

        if(timerList)
        {
            /* timer with timerId present in the timer list. Delete the timer and free up the structure */
            prev->next = timerList->next;
            free(timerList);

            if(prev->next == NULL)
                timerListTail = prev;
        }
        
    }while(0);

    
}


/**
*   @brief This function sets a timer value to the timer with timer Id. The timer with the timer id should have been
*          added to the timer list by calling wifi_add_timer
*   @param[in] timerId - id of the timer whose timer value has to be set. 
*   @param[in] timerValue - value of the timer. If the value is zero, it means that the timer is disabled.
*   @param[in] timerCbFn - call back function which will be called by the wifi_timer when the timer value expires
*/
void wifi_set_timer(int timerId,uint32_t timerValue,wifi_timer_expired_cb timerCbFn)
{
    WifiTimerList *wifiTimerList;

    wifiTimerList = timerListHead;

    if(timerValue)
    {
        /* set bTimerCheckRequired to true, so that wifi_tick_timer is called by the wifi_manager thread */
        bTimerCheckRequired = true;
    }

    /* loop through the timer list to find the timer object with timer id */
    while(wifiTimerList)
    {
        if(wifiTimerList->wifiTimer.timerId == timerId)
        {
            /* timer object found. Update the timerValue and the call back function */
            wifiTimerList->wifiTimer.timerValue = timerValue;

            if(timerCbFn)
                wifiTimerList->wifiTimer.wifi_timer_expired_fn = timerCbFn;

            if(timerValue)
                wifiTimerList->wifiTimer.startTime = time(NULL);  /* store the start time of the timer */
            break;
        }

        wifiTimerList = wifiTimerList->next;
    }
}


/**
*   @brief This function deletes all the timers in the timer list
*/
void wifi_delete_all_timers(void)
{
    while(timerListHead)
    {
        timerListTail = timerListHead;
        timerListHead = timerListHead->next;
        free(timerListTail);
    }

    timerListTail = NULL;
}

/**
*   @brief This function decrements the timer values by one of all the active timers in the timer list.
*          wifi_timer expects this function to be called every second, so that the timer values are decremented by one.
*          If a timer value reaches zero, then the registered timer function is called, so that the timer function can take appropriate action
*         
*/  
void wifi_tick_timer(void)
{
    WifiTimerList *wifiTimerList;
    bool bTimersFound;
    
    wifiTimerList = timerListHead;

    bTimersFound = false;
    while(wifiTimerList)
    {
        /* decrement all the timers in the list */

        if(wifiTimerList->wifiTimer.timerValue)
        {
            bTimersFound = true;
            wifiTimerList->wifiTimer.timerValue--;

            if(!wifiTimerList->wifiTimer.timerValue)
            {
                /* give call back to the timer expired function registered */
                if(wifiTimerList->wifiTimer.wifi_timer_expired_fn)
                    wifiTimerList->wifiTimer.wifi_timer_expired_fn(wifiTimerList->ifName,wifiTimerList->wifiTimer.timerId);
            }
        }

        wifiTimerList = wifiTimerList->next;
    }

    /* if there are no active timers, then set the bTimerCheckRequired to false */
    if(!bTimersFound)
        bTimerCheckRequired = false;
}


    
  
void wifi_tick_timer_by(time_t currentTime)
{
    WifiTimerList *wifiTimerList;
    bool bTimersFound;
    wifiTimerList = timerListHead;

    bTimersFound = false;
    while(wifiTimerList)
    {
        /* decrement all the timers in the list */

        if(wifiTimerList->wifiTimer.timerValue)
        {
            bTimersFound = true;

            if((currentTime - wifiTimerList->wifiTimer.startTime) >= wifiTimerList->wifiTimer.timerValue)
            {
                WIFIH_INFO(("Time expired for timer id - [%d]",wifiTimerList->wifiTimer.timerId));
                wifiTimerList->wifiTimer.timerValue = 0;
            }

         
            if(!wifiTimerList->wifiTimer.timerValue)
            {
                /* give call back to the timer expired function registered */
                if(wifiTimerList->wifiTimer.wifi_timer_expired_fn)
                    wifiTimerList->wifiTimer.wifi_timer_expired_fn(wifiTimerList->ifName,wifiTimerList->wifiTimer.timerId);
            }
        }

        wifiTimerList = wifiTimerList->next;
    }

    /* if there are no active timers, then set the bTimerCheckRequired to false */
    if(!bTimersFound)
        bTimerCheckRequired = false;
}


/* end of file */
