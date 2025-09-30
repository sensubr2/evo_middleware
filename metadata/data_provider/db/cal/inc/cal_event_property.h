
#ifndef __CAL_EVENT_PROPERTY_HEADER__
#define __CAL_EVENT_PROPERTY_HEADER__

#include "event_property.h"

#define CAL_EVENT_PROPERTY_TIME_OUT (5 * 50)
#define CAL_EVENT_PROPERTY_TIME_OUT_ERROR (25)

#define MAX_SERVICES_IN_OOB_EVENT_PROP_QUERY (5)

typedef struct
{
    ULONG event_prop_session_id;
    UBYTE next_handler_indx;
    EventPropertyHandler callback;
}CAL_EVENT_PROPERTY_REQ;

typedef struct
{
    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    SERVICE_REF service_ref[MAX_SERVICES_IN_OOB_EVENT_PROP_QUERY];
    SYSTEMLOCATOR_Handle serv_id_handle[MAX_SERVICES_IN_OOB_EVENT_PROP_QUERY];
    ULONG num_of_services;
}OOB_EVENT_PROP_QUERY;

/****************************************************************************
*
*  Function Name :  ActionEventPropertyRequest   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void ActionEventPropertyRequest(void *payload);

/****************************************************************************
*
*  Function Name :  ActionEventPropertyResponse   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void ActionEventPropertyResponse(void *payload);

/****************************************************************************
*
*  Function Name :  ActionEventPropertyTimeout   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void ActionEventPropertyTimeout(void *payload);

/****************************************************************************
*
*  Function Name :  GetEventPropSessionFromCalSession   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
EVENT_PROPERTY_SESSION *GetEventPropSessionFromCalSession(const void *cal_session);

/****************************************************************************
*
*  Function Name :  CAL_CmdcEventPropertyResponseCb   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void CAL_CmdcEventPropertyResponseCb(CMDC_API_Notify_Response_t *response);

/****************************************************************************
*
*  Function Name :  Cal_EventPropertyCallback   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void Cal_EventPropertyCallback(void *cal_session);

/****************************************************************************
*
*  Function Name : Cal_EventPropertyCallback   
*  Description   : Does internal callback
*  Parameters    : [In] void *cal_session
*  Returns       : none
*    
*****************************************************************************/
void Cal_EventPropertyCallback(void *cal_session);

#endif /* __CAL_EVENT_PROPERTY_HEADER__ */

