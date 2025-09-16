
#ifndef __EVENT_PROPERTY_HEADER__
#define __EVENT_PROPERTY_HEADER__

#include "apisienq.h"
#include "api_event_property.h"


typedef struct
{
	BOOLEAN in_use;
	EVENT_PROPERTY_REQUEST req;
	EVENT_PROPERTY_RESPONSE *resp;
    ULONG session_id; /* Uniquely identifies each session */	
}EVENT_PROPERTY_SESSION;

void InitEventMatrix(void);

typedef void (*EventPropertyHandler)(ULONG session_id, UBYTE next_handler_indx, void *callback);

/****************************************************************************
*
*  Function Name :  Cal_SendEventPropertyRequest   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
STATUS Cal_SendEventPropertyRequest(ULONG event_prop_session_id, 
									UBYTE next_handler_indx,
									EventPropertyHandler callback);

/****************************************************************************
*
*  Function Name : CreateAsyncEventPropertySemaphore   
*  Description   : Creates semaphore
*  Returns       : none
*    
*****************************************************************************/
void CreateAsyncEventPropertySemaphore(void);

/****************************************************************************
*
*  Function Name : GetEventPropertySessionBySessionId   
*  Description   : Get event property session by session id
*  Parameters    : [In] ULONG session_id
*  Returns       : EVENT_PROPERTY_SESSION*  session entry
*    
*****************************************************************************/
EVENT_PROPERTY_SESSION* GetEventPropertySessionBySessionId(ULONG session_id);

/****************************************************************************
*
*  Function Name : GetEventPropertyReqParams   
*  Description   : Get event property request parameters
*  Parameters    : [In] ULONG session_id
*  Returns       : EVENT_PROPERTY_REQUEST *  request parameters
*    
*****************************************************************************/
EVENT_PROPERTY_REQUEST *GetEventPropertyReqParams(ULONG session_id);

/****************************************************************************
*
*  Function Name:  Cal_InitEventProperty   
*  Description   : Initialise session object pool and register object handlers
*  Parameters    : none
*  Returns       : none
*    
*****************************************************************************/
void Cal_InitEventProperty(void);

/****************************************************************************
*
*  Function Name :  Dvb_SendEventPropertyRequest   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void Dvb_SendEventPropertyRequest(ULONG session_id, UBYTE next_handler_indx, EventPropertyHandler callback);

/****************************************************************************
*
*  Function Name:  LockEventPropertySem   
*  Description   : Pend on semaphore
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void LockEventPropertySem(void);

/****************************************************************************
*
*  Function Name:  UnlockEventPropertySem   
*  Description   : Post semaphore
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void UnlockEventPropertySem(void);

#endif /* __EVENT_PROPERTY_HEADER__ */


