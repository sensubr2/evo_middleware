/*
  Copyright (C) 2020  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Useful PTS (Presentation TimeStamp) related defines, types and
            helper functions.
  ===========================================================================


\*****************************************************************************/

#ifndef MS_PTS_UTILS_H
#define MS_PTS_UTILS_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#ifdef __cplusplus
extern "C"
{
#endif
#include "xtvtypes.h"
#include "ms_types.h"
#ifdef __cplusplus
}
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* constant to represent INVALID_PTS stored in uint64_t type */
#define MS_PTS_UTILS_INVALID_PTS        (0xFFFFFFFFFFFFFFFFull)

#define MS_PTS_UTILS_UINT64_PTS_MASK    (0x1FFFFFFFFull) /* 33 bits */

/* Adds an PTS offset 'b' stored in unsigned type to PTS 'a' stored
 * in uint64_t type taking care of 33bit wrap.
 */
#define MS_PTS_UTILS_PTS_ADD(a, b)      (MS_PTS_UTILS_UINT64_PTS_MASK & (a + b))

/* Subtracts PTS 'b' stored in uint64_t type from another PTS 'a'
 * stored in uint64_t type taking care of 33bit wrap.
 */
#define MS_PTS_UTILS_PTS_SUB(a, b)      (MS_PTS_UTILS_UINT64_PTS_MASK & (a - b))

#define MS_PTS_TICKS_PER_MILLISEC       (90u)

#ifdef __cplusplus
namespace MSCPP
{

class MS_PTS_UTILS
{
    public:
        /*===========================================================================*/
        static XBOOL IsNearPtsGreaterOrEqual(uint64_t pts_target, uint64_t pts_origin);
        /*!<
          \Description: Checks whether pts_target >= pts_origin even if there is a PTS
                        wrap. For example, say pts_target just after 0 and pts_origin
                        just before 0. This function returns XTRUE.
                        Note: This logic only works when the values being compared
                        differ by less than UINT32_MAX hence we call it NearPts.
                        Reason: This function works by calculating (pts_target - pts_origin)
                        and if the result is too high (we assume UINT32_MAX which is half
                        of maximum PTS value (33bits) as too high), we consider that target
                        is not greater or equal to origin.
          \Parameters:
          \- pts_target : first param to >= operator
          \- pts_origin : second param to >= operator
          \Returns: XTRUE if pts_target >= pts_origin else XFALSE
        \*===========================================================================*/

};

};
#endif /* __cplusplus */

#endif /* MS_PTS_UTILS_H */

