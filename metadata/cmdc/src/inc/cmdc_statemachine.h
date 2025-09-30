#ifndef _CMDC_STATEMACHINE_H_
#define _CMDC_STATEMACHINE_H_

#define CMDC_SM_STATUS_OK      (0)
#define CMDC_SM_STATUS_NOT_OK  (1)

/*STATES*/
typedef enum _CMDC_STATEMACHINE_States
{
    CMDC_STATE_READY                = 0,
    CMDC_STATE_REQUEST_IN_PROGRESS  = 1,
    CMDC_STATE_CAPTURE_DATA         = 2,
    CMDC_STATE_PROCESS_DATA         = 3,
    CMDC_STATE_NOTIFY_CLIENT        = 4,
    CMDC_STATE_PENDING_DESTROY      = 5,
    CMDC_STATE_INVALID              = 6,
    CMDC_STATE_LAST                 = 7

}CMDC_STATE;

typedef enum _CMDC_STATEMACHINE_Events
{
    CMDC_EVENT_CREATE                           = 0,
    CMDC_EVENT_PERFORM_REQUEST                  = 1,
    CMDC_EVENT_RECV_DATA                        = 2,
    CMDC_EVENT_PARSE_DATA                       = 3,
    CMDC_EVENT_NOTIFY_RESPONSE                  = 4,
    CMDC_EVENT_RESPONSE_NOTIFIED                = 5,
    CMDC_EVENT_CANCEL                           = 6,
    CMDC_EVENT_INITIATE_DESTROY                 = 7,
    CMDC_EVENT_DESTROY_COMPLETE                 = 8,
    CMDC_EVENT_LAST                             = 9
}CMDC_EVENT;


typedef CMDC_STATE (*stateHandler)(CMDC_EVENT event);

typedef struct
{
    CMDC_STATE stateVariable;
/*    pthread_mutex_t stateLock;
      stateHandler stateSwitch;*/
}CMDC_STATEMACHINE;


/*to remove cyclic dependency !*/
struct CMDC_API_Request_Handle;

int CMDC_SM_LOCK(void);
int CMDC_SM_UNLOCK(void);

SYSTEM_STATUS attempt_to_state_Change(CMDC_API_Request_Handle request_handle,
                                       HTTP_API_Handle_t *httpSession_Handle,
                                       CMDC_EVENT event,
                                       CMDC_STATE *previous_state);

#endif


