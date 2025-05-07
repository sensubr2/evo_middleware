#include "ofs_communicator_fake.h"


int recent_event;
MEMORY_OBJECT ofs_obj;
STATUS PostToOfsTask(void *payload, int size_of_payload, int event_to_post)
{
    STATUS ret_status = NOT_OK;

    STATUS  status;
#if 0
    if (OK == (OSQEasyPost(payload,
                    size_of_payload,
                    OFS_EV_QUEUE,
                    HTT_TASK,
                    OFS_TASK,
                    event_to_post)))
    {
        ret_status = OK;
    }
#endif
    ofs_obj.size = size_of_payload;
    status = RequestMemory(&ofs_obj);
    status = CopyDataToMemory(&ofs_obj,payload,size_of_payload);
    if(status == OK)
    {
        recent_event = event_to_post;
        ret_status = OK;
    }
    return ret_status;
}

void FreeRecentPayload(void)
{
    ReleaseMemory(&ofs_obj);
}

int getrecentpostedevent(void)
{
    return recent_event;
}

void* GetRecentPayload(void)
{
    return ofs_obj.ptr;
}

int GetPayloadSize(void)
{
    return ofs_obj.size;
}
