/* System include */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/errno.h>
#include <unistd.h>
#include "pal_cgms.h"


/*===========================================================================*/
/**  @brief PAL_CGMS_Set
This routine is called by the DRM Agent to set CGMS copy protection restriction. 
This value should be set to drivers to enforce the restriction.

@param[in]     cgms_value           The CGMS value to set to drivers. 
                                    See PAL_CGMS_XXX definitions for valid values.
@param[in]     cgms_enforcement     CGMS enforcement policy
                                    See PAL_CGMS_ENFORCEMENT_XXX definitions for valid values.

@retval #PAL_STATUS_OK   - the request succeeded
@retval #PAL_STATUS_FAIL - the request failed
*/

int32_t PAL_CGMS_Set (uint32_t cgms_value, uint32_t cgms_enforcement)
{
    int status = PAL_STATUS_OK;
    return (status);
}


