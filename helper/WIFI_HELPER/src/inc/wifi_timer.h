/**
*   @file wifi_timer.h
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
*
*   This file along with wifi_timer.c provides the functionality of the timers
*/

#ifndef _WIFI_TIMER_H
#define _WIFI_TIMER_H

/**
*   @brief Timer call back function pointer. This function has to be registered when a timer is added to the timer list.
*          This timer call back function will be called by the wifi_timer when the timervalue expires.
*   @param[in] ifName - name of the wifi interface        
*   @param[in] timerId - id of the timer whose timer value expired
*/
typedef void (*wifi_timer_expired_cb)(const char *ifName,int timerId);


/**
*   @brief structure to represent a timer. This structure has to be filled by the caller before calling wifi_add_timer
*   Caller of the function wifi_add_timer should set a unique timer id. wifi_add_timer will not generate a timer id. This timer id
*   will be used for later purposes - like setting the timer value and when the timer value expires.
*/
typedef struct wifi_timer
{
    int timerId;            /**< id of the timer */
    uint32_t timerValue;   /**< initial timer value. If set to zero, will be deactivated. The timer value can be set later by calling wifi_set_timer */
    time_t  startTime;     /**< start time of the timer */
    wifi_timer_expired_cb wifi_timer_expired_fn;  /**< call back function, which will be called when the timer value expired ie becomes zero */
}WifiTimer;



/**
*   @brief structure to maintain the timer list
*/
typedef struct wifi_timer_list
{
    XWifiIfName ifName;   /**< name of the wifi interface. This wifi name will be passed in the call back function when the timer expires */
    WifiTimer wifiTimer;  /**< wifi timer structure, containing the timer id, timer value and the call back function pointer */
    struct wifi_timer_list *next;  /**< next timer object in the timer list */
}WifiTimerList;


/**
*   @brief This function adds a timer to the timer list
*   @param[in] ifName - name of the interface device on which this timer has to be added
*   @param[in] wifiTimer - the caller should fill the WifiTimer structure with a timer id and initialize with proper values before calling this function.
*/
extern void wifi_add_timer(const char *ifName,WifiTimer *wifiTimer);


/**
*   @brief This function removes a timer from the timer list with timerId
*/
extern void wifi_remove_timer(int timerId);

/**
*   @brief This function deletes all the timers in the timer list
*/
extern void wifi_delete_all_timers(void);

/**
*   @brief This function decrements the timer values by one of all the active timers in the timer list.
*          wifi_timer expects this function to be called every second, so that the timer values are decremented by one.
*          If a timer value reaches zero, then the registered timer function is called, so that the timer function can take appropriate action
*         
*/  
extern void wifi_tick_timer(void);


extern void wifi_tick_timer_by(time_t currentTime);
/**
*   @brief This function sets a timer value to the timer with timer Id. The timer with the timer id should have been
*          added to the timer list by calling wifi_add_timer
*   @param[in] timerId - id of the timer whose timer value has to be set. 
*   @param[in] timerValue - value of the timer. If the value is zero, it means that the timer is disabled.
*   @param[in] timerCbFn - call back function which will be called by the wifi_timer when the timer value expires
*/
extern void wifi_set_timer(int timerId,uint32_t timerValue,wifi_timer_expired_cb timerCbFn);

#endif

