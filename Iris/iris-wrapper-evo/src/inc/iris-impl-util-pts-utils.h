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
*  Project Name       : IRIS-IMPL
*  Task/Module Name   : IRIS-IMPL utils
*  File Name          : iris-mpl-live-pts-utils.h
*  Author             : Pravin Chenthilkumar
*  Originated         :
*  Description        : This file provides some Presentation TimeStamp (PTS)
*                       related types, macros and util function interfaces.
*
******************************************************************************/

#ifndef IRIS_UTIL_PTS_UTILS_H_
#define IRIS_UTIL_PTS_UTILS_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "nds/xstd.h"

#include "iris-impl-types.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_UTIL_PTS_UTILS
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
#define IRIS_IMPL_UTIL_UINT64_PTS_MASK        (0x1FFFFFFFFull)    /* 33 bits */

#define IRIS_IMPL_UTIL_PTS_HIGH_FIELD_MASK    (0x1u)              /* 33rd bit */
#define IRIS_IMPL_UTIL_PTS_LOW_FIELD_MASK     (0xFFFFFFFFu)       /* least 32 bits */

/* Adds an PTS offset 'b' stored in unsigned type to PTS 'a' stored
 * in dai_uint64_t type taking care of 33bit wrap.
 */
#define IRIS_IMPL_UTIL_PTS_ADD(a, b)          (IRIS_IMPL_UTIL_UINT64_PTS_MASK & (a + b))

/* Subtracts PTS 'b' stored in dai_uint64_t type from another PTS 'a'
 * stored in dai_uint64_t type taking care of 33bit wrap.
 */
#define IRIS_IMPL_UTIL_PTS_SUB(a, b)          (IRIS_IMPL_UTIL_UINT64_PTS_MASK & (a - b))

#define IRIS_IMPL_UTIL_PTS_TICKS_PER_MS             (90u)

typedef xuint64_t IRIS_IMPL_PTS_t;
typedef xuint64_t dai_uint64_t;

/* constant to represent INVALID PTS stored in IRIS_IMPL_PTS_t type */
#define IRIS_IMPL_UTIL_PTS_INVALID                  (IRIS_IMPL_PTS_t) (0xFFFFFFFFFFFFFFFFull)

#define IRIS_IMPL_UTIL_PTS_HIGH(p_pts)              xuint64_t_high(p_pts)
#define IRIS_IMPL_UTIL_PTS_LOW(p_pts)               xuint64_t_low(p_pts)
#define IRIS_IMPL_UTIL_PTS_FROM_U32(high, low)      u32_to_xuint64_t(high, low)

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual
 ****************************************************************************/
 /*!
 *  \brief          Checks whether pts_target >= pts_origin even if there is a
 *                  PTS wrap. For example, say pts_target just after 0 and
 *                  pts_origin just before 0. This function returns TRUE.
 *                  Note: This logic only works when the values being compared
 *                  differ by less than UINT32_MAX hence we call it NearPts.
 *                  Reason: This function works by calculating (pts_target -
 *                  pts_origin) and if the result is too high (we assume
 *                  UINT32_MAX which is half of maximum PTS value (33bits) as
 *                  too high), we consider that target is not greater or equal
 *                  to origin.
 *
 *  \param[in]      pts_target - first param to >= operator
 *  \param[in]      pts_origin - second param to >= operator
 *
 *  \return         TRUE if pts_target >= pts_origin else FALSE
 *
 *****************************************************************************/
bool IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(IRIS_IMPL_PTS_t pts_target, IRIS_IMPL_PTS_t pts_origin);

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_PTS_IsPtsInRange
 ****************************************************************************/
 /*!
 *  \brief          Checks whether pts_to_check is falls within range of
 *                  pts_range_start and pts_range_end
 *
 *  \param[in]      pts_to_check - pts to check
 *  \param[in]      pts_range_start - start pts for range check
 *  \param[in]      pts_range_end - end pts for range check
 *
 *  \return         TRUE if pts_to_check is within range of from start to end
 *
 *****************************************************************************/
bool IRIS_IMPL_UTIL_PTS_IsPtsInRange(IRIS_IMPL_PTS_t pts_to_check, IRIS_IMPL_PTS_t pts_range_start,
                            IRIS_IMPL_PTS_t pts_range_end);

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_PTS_IsPtsNear
 ****************************************************************************/
 /*!
 *  \brief          Checks whether given 'pts_to_check' is close/nearer to
 *                  another given PTS 'reference_pts'. If the two given PTSes
 *                  differ in either direction by less than or equal to given
 *                  'max_expected_pts_diff', then the two given PTSes are
 *                  considered 'NEAR' else 'NOT NEAR'.
 *
 *  \param[in]      pts_to_check - pts to check
 *  \param[in]      reference_pts - reference PTS against which to check
 *  \param[in]      max_expected_pts_diff - maximum difference at which
 *                                          pts_to_check is considered near
 *                                          to reference_pts
 *
 *  \return         'true' if given PTSes NEAR else 'false'
 *
 *****************************************************************************/
bool IRIS_IMPL_UTIL_PTS_IsPtsNear(IRIS_IMPL_PTS_t pts_to_check, IRIS_IMPL_PTS_t reference_pts,
                         IRIS_IMPL_PTS_t max_expected_pts_diff);

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_PTS_IsNearPtsGreater
 ****************************************************************************/
 /*!
 *  \brief          pts_target is greater than pts_origin pts
 *
 *  \param[in]      pts_target - first param to > operator
 *  \param[in]      pts_origin - second param to > operator
 *
 *  \return         TRUE if pts_target > pts_origin else XFALSE
 *
 *****************************************************************************/
bool IRIS_IMPL_UTIL_PTS_IsNearPtsGreater(IRIS_IMPL_PTS_t pts_target, IRIS_IMPL_PTS_t pts_origin);


/** @} IRIS_UTIL_PTS_UTILS */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_UTIL_PTS_UTILS_H_ */
