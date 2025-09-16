
extern "C"
{
	#include "xporting.h"
    #include "cmediasessionmgr.hpp"
	int X_NDS_OS_CreateSemaphore (void **sem_handle, int init_val)
	{
		return X_NDS_OS_STATUS_OK;
	}

    unsigned long X_NDS_OS_Get_Task_Handle (void)
    {
        return 0;
    }
    int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
    {
        MEDIA_SESSION_EVENT *session_event;
        session_event = (MEDIA_SESSION_EVENT *)(item);

        if ((session_event->src_type == E_EVENT_SRC_TYPE_AVCU) || (session_event->event == E_MSP_EVENT_TIMER_MSG) ||
            (session_event->event == E_MSP_EVENT_CONN_STATUS_CONNECTED) || (session_event->event == E_MSP_EVENT_CONN_STATUS_DISCONNECTED))
        {
            (CMediaSessionMgr::GetInstance ())->ProcessEvents (session_event);
        }

        return (X_NDS_OS_STATUS_OK);
    }
}

