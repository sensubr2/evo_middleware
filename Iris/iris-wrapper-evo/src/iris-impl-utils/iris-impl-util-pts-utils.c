/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : IRIS-IMPL
*  Task/Module Name : IRIS-IMPL utils
*  File Name        : iris-impl-util-pts-utils.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : This file implements some Presentation TimeStamp (PTS)
*                     related util functions
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include <stdint.h>     /* For UINT32_MAX */

#include "iris-impl-util-pts-utils.h"
#include "iris-impl-util-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID          g_IRIS_MPL_LIVE_logging_id

#define MAX_PTS_RANGE_DURATION_MS       (180000u)

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */


/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*============================================================================*/
bool IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(IRIS_IMPL_PTS_t pts_target, IRIS_IMPL_PTS_t pts_origin)
{
    IRIS_IMPL_PTS_t diff = IRIS_IMPL_UTIL_PTS_SUB(pts_target, pts_origin);
    return (diff >= UINT32_MAX) ? false : true;
}

/*============================================================================*/
bool IRIS_IMPL_UTIL_PTS_IsPtsInRange(IRIS_IMPL_PTS_t pts_to_check, IRIS_IMPL_PTS_t pts_range_start,
                            IRIS_IMPL_PTS_t pts_range_end)
{
    IRIS_IMPL_PTS_t duration = IRIS_IMPL_UTIL_PTS_SUB(pts_range_end, pts_range_start);

    if (duration > (MAX_PTS_RANGE_DURATION_MS * IRIS_IMPL_UTIL_PTS_TICKS_PER_MS))
    {
        IRIS_LOG_ERROR(("Given range duration (%u,%u) greater than max expected",
                        IRIS_IMPL_UTIL_PTS_HIGH(&duration), IRIS_IMPL_UTIL_PTS_LOW(&duration)));
    }
    return ((IRIS_IMPL_UTIL_PTS_SUB(pts_to_check,pts_range_start) <= duration) ? true : false);
}

/*============================================================================*/
bool IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_PTS_t pts_to_check, IRIS_IMPL_PTS_t reference_pts,
                         IRIS_IMPL_PTS_t max_expected_pts_diff)
{
    if ((IRIS_IMPL_UTIL_PTS_SUB(reference_pts, pts_to_check) <= max_expected_pts_diff) ||
        (IRIS_IMPL_UTIL_PTS_SUB(pts_to_check, reference_pts) <= max_expected_pts_diff))
    {
        return true;
    }
    else
    {
        return false;
    }
}

/*============================================================================*/
bool IRIS_IMPL_UTIL_PTS_IsNearPtsGreater(IRIS_IMPL_PTS_t pts_target, IRIS_IMPL_PTS_t pts_origin)
{
    IRIS_IMPL_PTS_t diff = IRIS_IMPL_UTIL_PTS_SUB(pts_target, pts_origin);

    return (( diff > 0 ) && (diff < UINT32_MAX)) ? true : false;
}

/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

