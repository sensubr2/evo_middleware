/* System include */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/errno.h>
#include <unistd.h>
#include "pal_network.h"

PAL_NETWORK_STATUS_NOTIFY_FN f_nw_notify_func = NULL;
NETWORK_STATE f_nw_state = NETWORK_STATE_UNDEFINED;


/**************************************************************************************************
 *
 *  Function Name : PAL_NETWORK_SetStatusNotify
 *  Description   : This routine is called by the VGDRM Client to register a notification routine 
 *                  that will be called by the platform to notify the VGDRM Client when the 
 *                  network status changes.
 *
 *  Arguments In  : PAL_NETWORK_STATUS_NOTIFY_FN p_notify_func 
 *
 *  Returns       : PAL_STATUS_OK               Success
 *                  PAL_STATUS_INVALID_PARAMETER  Parameter Error 
 *                  PAL_STATUS_FAIL      Failed
 *
 *************************************************************************************************/
int32_t PAL_NETWORK_SetStatusNotify ( PAL_NETWORK_STATUS_NOTIFY_FN p_notify_func )
{
    int status = PAL_STATUS_FAIL;

    if(NULL != p_notify_func)
    {
        f_nw_notify_func = p_notify_func;
        if(f_nw_state != NETWORK_STATE_UNDEFINED)
        {
            f_nw_notify_func((PAL_NETWORK_STATE)f_nw_state);
        }
        status = PAL_STATUS_OK;
    }
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : UpdateAndNotify_NW_Status
 *  Description   : This routine is called from the client thread in CA process to update and notify
 *                  the NW status received from MW process to VGDRMClient 
 *
 *  Arguments In  : NETWORK_STATE nw_state 
 *
 *  Returns       : void
 *
 *************************************************************************************************/
void UpdateAndNotify_NW_Status(NETWORK_STATE nw_state)
{
    f_nw_state = nw_state;
    if((NULL != f_nw_notify_func) && (f_nw_state != NETWORK_STATE_UNDEFINED))
    {
        f_nw_notify_func((PAL_NETWORK_STATE)f_nw_state);
    }
}
