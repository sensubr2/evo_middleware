#include "swconfig.h"
#include "type.h"
#include "hditype.h"
#include "hdifront.h"

HDI_STATUS    HDIRequestDTTVLockXt(DEVICE_NO device_no, 
                    DTTV_MODULATION_PARAMS *modulation_p)
{

#ifndef DTTV_FRONTEND_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined DTTV_FRONTEND_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(device_no >= NUM_DTTV_FRONTENDS)
        return PARAMETER_ERROR;
    if(modulation_p == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS    HDIRequestDTTVStatusXt(DEVICE_NO device_no,
                    DTTV_LOCK_STATUS *dttv_status_p,
                    DTTV_MODULATION_PARAMS *dttv_params_p)
{
#ifndef DTTV_FRONTEND_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined DTTV_FRONTEND_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(device_no >= NUM_DTTV_FRONTENDS)
        return PARAMETER_ERROR;
    if(dttv_status_p == NULL)
        return PARAMETER_ERROR;
    if(dttv_params_p == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS    HDIGetDTTVInfoXt(DEVICE_NO device_no, DTTV_INFO *dttv_info_p)
{
#ifndef DTTV_FRONTEND_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined DTTV_FRONTEND_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(device_no >= NUM_DTTV_FRONTENDS)
        return PARAMETER_ERROR;
    if(dttv_info_p == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS    HDIGetDTTVAFCOffsetXt(DEVICE_NO device_no, LONG *dttv_offset_p)
{
#ifndef DTTV_FRONTEND_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined DTTV_FRONTEND_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(device_no >= NUM_DTTV_FRONTENDS)
        return PARAMETER_ERROR;
    if(dttv_offset_p == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS    HDISetDTTVHierarchyStreamXt(DEVICE_NO device_no,
                    DTTV_HIERARCHY_STREAM selected_stream)
{
#ifndef DTTV_FRONTEND_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined DTTV_FRONTEND_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(device_no >= NUM_DTTV_FRONTENDS)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}


