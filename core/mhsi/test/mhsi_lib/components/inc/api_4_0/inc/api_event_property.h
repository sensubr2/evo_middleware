
#ifndef __API_EVENT_PROPERTY_HEADER__
#define __API_EVENT_PROPERTY_HEADER__

/*******************************************************************************
 *
 *  Function Name : EventPropertyCallback
 *
 *******************************************************************************/
/*!
 *  \brief          Callback function, once the response is ready core does
 *                  this callback to Engine
 *
 *  \param[in]      STATUS request_status       
 *
 *  \param[in]      ULONG request_handle       
 *
 *  \return         none        
 *
 *******************************************************************************/
typedef void (*EventPropertyCallback)(STATUS request_status, ULONG request_handle);



/*********************************/


typedef struct 
{
    NDS_TIME start_date_time;
    ULONG window_duration;
    ULONG num_of_services;
    ULONG max_events_per_service;
    EVENT_PROPERTY_TYPE *property_list;
    ULONG num_of_properties;
    EventPropertyCallback callback;
}EVENT_PROPERTY_REQUEST;


/******** Response structures **************/

typedef struct
{
	UBYTE *data;
    ULONG length;
} EVENT_STRING_PROPERTY;


typedef struct
{
    EVENT_PROPERTY *event_property_list;
    ULONG num_of_properties;
}EVENT_PROPERTY_LIST;


typedef struct
{
    SERVICE_REF service_ref;
    EVENT_PROPERTY_LIST *event_list;
    ULONG num_of_events;
}EVENT_PROPERTY_SERVICE;


typedef struct
{
    EVENT_PROPERTY_SERVICE *service_list;
    ULONG num_of_services;
}EVENT_PROPERTY_RESPONSE;



/*******************************************************************************
 *
 *  Function Name : APIRequestEventProperty
 *
 *******************************************************************************/
/*!
 *  \brief          API is called to request CORE for event property 
 *
 *  \param[in]      const EVENT_PROPERTY_REQUEST *request        
 *  \param[in]      EVENT_PROPERTY_RESPONSE *response
 *  \param[out]     ULONG *request_handle
 *
 *  \return         STATUS        
 *
 *******************************************************************************/
STATUS APIRequestEventProperty(const EVENT_PROPERTY_REQUEST *request, 
                               EVENT_PROPERTY_RESPONSE *response,
                               ULONG *request_handle);


/*******************************************************************************
 *
 *  Function Name : APICancelEventPropertyRequest
 *
 *******************************************************************************/
/*!
 *  \brief           Cancels event property request       
 *
 *  \param[in]       ULONG request_handle
 *
 *  \return          STATUS       
 *
 *******************************************************************************/
STATUS APICancelEventPropertyRequest(ULONG request_handle);

#endif /* __API_EVENT_PROPERTY_HEADER__ */

