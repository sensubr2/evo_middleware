/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Event manager header file, in charge of polling all active devices
  for event suscribed to.
 
  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $
 
\*****************************************************************************/

#ifndef EVENTMGR_HPP
#define EVENTMGR_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */

#include "ms_utils.hpp"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* used for calling EVENTMGR_RegisterEventNfyFunc with no timeout */
#define NO_TIMEOUT -1

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_CLIENTS    30
#define INVALID_REQUEST_HANDLE 0
#define EVENT_MGR_MAX_ARG_SIZE 2048

/* the defenitions for the event maneger poll and loop monitor */
#define OPERATION_NAME "OPERATION"
#define MAX_OPERATION_TIME_THRESHOLD_TRACE_MSEC   200
#define MAX_OPERATION_TIME_THRESHOLD_WARNING_MSEC 500

#define POLL_OP_NAME "POLL"
#define POLL_TIMEOUT_TOLERANCE_TRACE_MSEC    200
#define POLL_TIMEOUT_TOLERANCE_WARNING_MSEC  500

#define TIMEOUT_OCCURED(p_request, current_time) \
          (((p_request)->request_timeout == XTRUE) && \
          ((current_time) >= (p_request)->absolute_timeout))

typedef enum
{
    E_EVENT_MGR_REGISTER_CONTROL_MESSAGE,
    E_EVENT_MGR_CALL_NOW_CONTROL_MESSAGE,
    E_EVENT_MGR_UNREGISTER_CONTROL_MESSAGE,
    E_EVENT_MGR_TERM_CONTROL_MESSAGE
} EVENT_MGR_CONTROL_MESSAGE_TYPE;


typedef enum _EVENTMGR_NOTIFY_TYPE
{
    E_EVENTMGR_NFY_TYPE_EVENT_INVALID,
    E_EVENTMGR_NFY_TYPE_EVENT_OCCURED,
    E_EVENTMGR_NFY_TYPE_NFY_REQUESTED,
    E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED,
    E_EVENTMGR_NFY_TYPE_EVENT_LAST
} EVENTMGR_NOTIFY_TYPE;

typedef struct _EVENTMGR_EVENT_OCCURED_DATA
{
    XULONG handle;
    int fd;
    short events;
    void *p_user_data;
}EVENTMGR_EVENT_OCCURED_DATA;


typedef struct _EVENTMGR_NFY_REQUESTED_DATA
{
    void *p_user_data;
    void *p_arg;
    int  arg_size;
}EVENTMGR_NFY_REQUESTED_DATA;

typedef struct _EVENTMGR_REGISTRATION_CANCELED_DATA
{
    XULONG handle;
    void *p_user_data;
}EVENTMGR_REGISTRATION_CANCELED_DATA;

typedef struct _EVENTMGR_NFY_DATA
{
    EVENTMGR_NOTIFY_TYPE 	type;
    union
    {
        EVENTMGR_EVENT_OCCURED_DATA             event_occured_data;
        EVENTMGR_NFY_REQUESTED_DATA             nfy_requested_data;
        EVENTMGR_REGISTRATION_CANCELED_DATA     registration_cancel_data;
    } data;
}EVENTMGR_NFY_DATA;

typedef void (*EVENT_MGR_NFY_FUNC)(EVENTMGR_NFY_DATA data);

typedef struct _NOTIFICATION_REQUEST
{
    XULONG              request_handle;

    /* ILLEGAL_FD will be used to flag empty slot */
    int                 fd;
    short               requested_events;

    /* XTRUE if the client is interested in timeout */
    XBOOL               request_timeout;

    /*
       absolute time after which the notify
       function should be called with a timeout
       event - 0 means no timeout
    */
    unsigned int        absolute_timeout;
    EVENT_MGR_NFY_FUNC  notify_func;
    void                *p_user_data;
} NOTIFICATION_REQUEST;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#ifdef __cplusplus
/* eventmgr object */
namespace MSCPP
{
class EVENTMGR
{
public:

/*===========================================================================*/
static MS_STATUS Init(void);
/*!<
  \Description: Initialize the event manager
  \Parameters: 
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
static void RegisterEventNfyFunc(
    _in_  EVENT_MGR_NFY_FUNC   nfy_func,
    _in_  int               fd,
    _in_  short             requested_events,
    _in_  int               timeout,
    _in_  void              *p_user_data,
    _out_ XULONG            *p_handle);
/*!<
  \Description: Registers a callback function for the given event(s)
  on the given fd. If timeout is specified, the event manager will call the
  nfy function even if no events occured but the given timeout has passed.
  The user may also only request timeout. In that case requested_events must
  be 0 and fd has no meaning.
  Note: Registration is one-shot. This means that after the event/timeout
  occurs, the client is no longer registered.
  \Parameters:     
    \- nfy_func : The function to be called when an event occurs on the
       given file descriptor, or when a timout occured.
    \- fd : The file descriptor to be monitored. has no meaning if 
       requested_events is zero.
    \- requested_events : bit mask of the requested events 
       (see MS_PORT for events definition)
    \- timeout : number of miliseconds after which the notify function 
       should be called in any case.
    \- user_data : Pointer to GIGO data.
    \- p_handle : returns a handle to the registration request which can be 
       later used to unregister the request.       
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
static void UnregisterEventNfyFunc(
    _in_ XULONG handle);
/*!<
  \Description: Cancels a previous registeration  
                Note that events may arrive after calling the function.
		In this case, although the registration has effectively
		stopped, a cancelation event will NOT arrive.
  \Parameters:     
    \- handle : The handle that was returned at the time of the registration
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
static void CallNfyFunc(
    _in_  EVENT_MGR_NFY_FUNC   nfy_func,
    _in_  void                *p_user_data,
    _in_  const void          *p_arg, 
    _in_  unsigned int         arg_size);
/*!<
  \Description: Requests to call the given notification function on the 
                event manager thread immediately.
  \Parameters:     
    \-  nfy_func - the notification function that will be
       called immediately.
    \- p_user_data : pointer to the user data (GIGO) that will be returned
    at the notification function.
    \- p_arg : pointer to an extra argument that will be returned at the 
       notification function.
    \- arg_size : size in bytes of the extra argument.
  \Returns:
\*===========================================================================*/
static void CallNfyFunc_FromEM(
    _in_ EVENT_MGR_NFY_FUNC      nfy_func,
    _in_  void                  *p_user_data,
    _in_  const void            *p_arg,
    _in_  unsigned int           arg_size);
/*!<
  \Description: Requests to call the given notification function on the 
                event manager thread immediately.
  \Parameters:     
    \-  nfy_func - the notification function that will be
       called immediately.
    \- p_user_data : pointer to the user data (GIGO) that will be returned
    at the notification function.
    \- p_arg : pointer to an extra argument that will be returned at the 
       notification function.
    \- arg_size : size in bytes of the extra argument.
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
static void Term(void);
/*!<
  \Description: Terminates the event manager and deallocates all resources
  \Temporal Properties: Asynchronous, Immediate
\*===========================================================================*/

private:




typedef struct _REGISTER_DATA
{
    NOTIFICATION_REQUEST nfy_req;
}REGISTER_DATA;

typedef struct _UNREGISTER_DATA
{
    XULONG handle;
}UNREGISTER_DATA;

typedef struct _CALL_NOW_DATA
{
    EVENT_MGR_NFY_FUNC   notify_func;
    void                *p_user_data;
    unsigned int         arg_size;
}CALL_NOW_DATA;

typedef struct _CONTROL_MESSAGE
{
    EVENT_MGR_CONTROL_MESSAGE_TYPE tag;
    union
    {
        REGISTER_DATA       reg_data;
        CALL_NOW_DATA       call_now_data;
        UNREGISTER_DATA     unreg_data;
    } data;
}CONTROL_MESSAGE;



static void CallNfyFuncLogic(
    _in_ EVENT_MGR_NFY_FUNC      nfy_func,
    _in_  void                  *p_user_data,
    _in_  const void            *p_arg,
    _in_  unsigned int           arg_size);
/*!<
  \Description: Requests to call the given notification function on the 
                event manager thread immediately.
  \Parameters:     
    \-  nfy_func - the notification function that will be
       called immediately.
    \- p_user_data : pointer to the user data (GIGO) that will be returned
    at the notification function.
    \- p_arg : pointer to an extra argument that will be returned at the 
       notification function.
    \- arg_size : size in bytes of the extra argument.
  \Returns:
\*===========================================================================*/

 static void* EventManagerThread(_in_ void  *p_user_data);


 static void PrepareToPoll(struct MS_PORT_POLLFD *fds,
			   unsigned int 	 *p_nfds,
			   int 			 *minimum_timeout);

static void CheckOpTime(uint32_t* p_start_time,
			uint32_t trace_threshold,
			uint32_t warning_threshold,
			const char *op);

 static void ProcessControlMessages(XBOOL *p_is_running);
 static void CheckTimeoutsAndEvents(
    struct MS_PORT_POLLFD *fds, 
    unsigned int           nfds,
    XBOOL                 *p_is_running);

    static void HandleTerm(XBOOL *p_is_running);

    static void HandleUnregister(XULONG handle);  
    static void GetUniqueHandle(XULONG *p_handle);
    static void HandleRegister(
	XULONG              request_handle,
	int                 fd,
	short               requested_events,
	XBOOL               request_timeout,
	unsigned int        absolute_timeout,
	EVENT_MGR_NFY_FUNC  notify_func,
	void                *p_user_data);

/* storage of all clients notification requests */
    static NOTIFICATION_REQUEST  m_clientsArray[MAX_CLIENTS];
/* cross reference array, used to find client request from fd */
    static XULONG    m_lookupArray[MAX_CLIENTS+1];
 
/* file descriptor used solely for interrupting the poll() */
    static int m_pipeReadFd;
    static int m_pipeWriteFd;

/* semaphore used to protect the unique handle generator */
    static void *m_eventMgrUniqueIdSem;
/* semaphore used to protect the writings to pipes */
    static void *m_eventMgrPipeWriteSem;
/* semaphore to make sure read/write pipes are updated before thread starts */
    static void *m_eventMgrThreadActivationSem ;

/* counter which is used for generating unique handles */
    static XULONG m_counter;
/* background thread handle */
    static uint32_t m_backgroundThreadID;

    static char m_extraParamBuffer[EVENT_MGR_MAX_ARG_SIZE];


};

};
#endif

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

PUBFUNC void EVENTMGR_RegisterEventNfyFunc(
    _in_  EVENT_MGR_NFY_FUNC   nfy_func,
    _in_  int               fd,
    _in_  short             requested_events,
    _in_  int               timeout,
    _in_  void              *p_user_data,
    _out_ XULONG            *p_handle);

PUBFUNC void EVENTMGR_UnregisterEventNfyFunc(
    _in_ XULONG handle);

PUBFUNC void EVENTMGR_CallNfyFunc(
    _in_  EVENT_MGR_NFY_FUNC        nfy_func,
    _in_  void                      *p_user_data,
    _in_  void                      *p_arg, 
    _in_  unsigned int               arg_size);
#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* EVENTMGR_HPP */
