#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "coretask.h"

#include "ofs_communicator.h"

STATUS PostToOfsTask(void *payload, int size_of_payload, int event_to_post)
{
    STATUS ret_status = NOT_OK;

    if (OK == (OSQEasyPost(payload,
                    size_of_payload,
                    OFS_EV_QUEUE,
                    HTT_TASK,
                    OFS_TASK,
                    event_to_post)))
    {
        ret_status = OK;
    }

    return ret_status;
}
