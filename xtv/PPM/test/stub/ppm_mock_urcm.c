#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "urcm.h"

static URCM_CHECK_CONFLICT_CALLBACK f_conflict_callback = NULL;


URCM_STATUS URCM_CheckConflict(URCM_CONFLICT_INITIATOR      *initiator,
                               URCM_CHECK_CONFLICT_CALLBACK  callback,
                               URCM_USER_TAG                 user_tag)
{
    f_conflict_callback = callback;
    return URCM_STATUS_OK;
}

URCM_STATUS PPM_Mock_ConflictCallback(URCM_RESPONSE               *response,
                                      URCM_TARGET_CONFLICT_STATUS *targets,
                                      USHORT                   no_of_targets)
{
    URCM_STATUS status = URCM_STATUS_ERROR;

    if (NULL != f_conflict_callback)
    {
        status = f_conflict_callback(response, targets, no_of_targets);

    }

    return status;
}

