#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
/********************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems               *
*                                                                               *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                *
*********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.         *
* without whose prior written permission its contents must not be published,    *
* adapted or reproduced in any form or disclosed or issued to any third party.  *
*********************************************************************************
*                                                                               *
*  Project Name        :  AppEngine                                             *
*  Task/Module Name    :  Swicth back Mdodule                                   *
*  File Name           :  Switchback.h                                          *
*  Author              :  Kunal Kishor                                          *
*                                                                               *
*  Description         : Switch back module. Blackout is the feature where      *
*                        broadcast will block the event for a certain region    *
*                        And Box tunes to alternate service  during black out   *
*                        Once blackout period is over, Box tunes back to        *
*                        original service. This is known as Switch Back         *
********************************************************************************/
#ifndef _SWITCH_BACK_H_
#define _SWITCH_BACK_H_

/**
@brief Enum for defining type of cached service type . This value is mapped 
       from java constant {class name :SwitchBackDataEventImpl}
**/

typedef enum _SWITCH_BACK_SERVICE_TYPE{
    SWITCH_BACK_SERVICE_TYPE_ALTERNATE,
    SWITCH_BACK_SERVICE_TYPE_ORIGINAL,
}SWITCH_BACK_SERVICE_TYPE;

/**
@brief Function pointer declaration for callback function
**/
typedef void (*SwitchBackHandler)(void);

/**
@brief Function to register Swicth back listener
@param[in] clbkFunc    function pointer for callback function
@return void.
*/
void ENGAPISwitchBackRegisterSwitchBackHandler(_in_ SwitchBackHandler handler);

/**
@brief Function to validate the STB is still tuned to switch over service.
       if the STB tunes away from switch over service , Switch back time becomes
       Invalid.
@param[in] CONTEXT_ID    context id
@return #TRUE     if the box is swicth back state.
@return #FALSE    if the box is not in switch back state.
*/
BOOLEAN ENGAPISwitchBackIsValid(_in_ CONTEXT_ID context_id);

/**
@brief Function to get cached switch back service depending the service type 
    and context id. These caches services are valid if Box has tuned to switch 
    over service
@param[in] CONTEXT_ID    context id
@param[in] service type    #SWITCH_BACK_SERVICE_TYPE_ALTERNATE
                           #SWITCH_BACK_SERVICE_TYPE_ORIGINAL
@param[out] #LOCATOR     locator of service.
@return #XSTATUS  OK   if an error occurred.
@return #XSTATUS ERROR if an error occurred.

*/
STATUS ENGAPISwitchBackGetService(_in_ CONTEXT_ID context_id,
    _in_ SWITCH_BACK_SERVICE_TYPE serv_type, _out_ LOCATOR *loc);

/**
@brief Function to populate cached switch back service on each tune request.
@param[in] CONTEXT_ID               context id
@param[in] SWITCH_BACK_ATTRIBUTE    structure containing swithc over information
@param[in] LOCATOR                  Switch service locator
@return #XSTATUS  OK   if an error occurred.
@return #XSTATUS ERROR if an error occurred.
*/
    STATUS ENGAPISwitchBackSetParams(_in_ CONTEXT_ID context_id, _in_ LOCATOR *so_loc,
        _in_ SWITCH_BACK_ATTRIBUTE *switch_back_attrubute);

/**
@brief Function to handle switch back data depending on stream change
@param[in] #CONTEXT_ID      context id for respectective stream type
@param[in] #STREAM_TYPE     type of stream
@return void.
*/

void SWITCHBACK_HandleTransition(_in_ CONTEXT_ID context_id,_in_ STREAM_TYPE stream_type);


/**
@brief Function to handle system event which could either standby or itv Exit
@param[in] void 
@return void.
*/
void SWITCHBACK_HandleSystemEvent(void);

/**
@brief Function to validate current PF information is arrived for proper switch 
        back service . If the STB is switch back mode , then current event 
        duration is populated and start the timer of that duration .if the PF 
        arrived is not for valid service , then it is ignored.
@param[in] #CONTEXT_ID      context id for respectective stream type
@param[in] #Locator    service for which PF table is acquired.
@return void.
*/
void SWITCHBACK_HandleEITPFNotification(_in_ CONTEXT_ID context_id,_in_ LOCATOR *serv_loc);

/**
@brief Function to validate the cached is removed or refreshed either  
       on BAT update/ FTA Scanning.
@param[in] void
@return void.
*/
void SWITCHBACK_RefreshService(void);

/**
@brief Function to Initalize switch back structure with context index
@param[in] void
@return void.
*/
void SWITCHBACK_Init(void);

/**
@brief Function to clear the timer on stream stop notification.
@param[in] #CONTEXT_ID  context id for respectective stream type
@return void.
*/
void SWITCHBACK_HandleStreamStop(_in_ CONTEXT_ID context_id);


#endif /*_SWITCH_BACK_H_*/
#endif /*FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE*/

