
/*******************************************************************************
* Copyright (C), 2003-2011, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_version.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2011-04-27
* Description:
*     Software Version Schemes on individual sequences:
*         major.minor[.build[.revision]]
*
*     Designating development stage
*     	The schemes use a zero in the first sequence to designate 'alpha' or 'beta' status
*     	for releases that are not stable enough for general or practical deployment and
*     	are intended for testing or internal use only.
*
*     It can be used in the third position:
*        0 for alpha (status)
*        1 for beta (status)
*        2 for release candidate
*        3 for (public) release
*     For instance:
*        1.2.0.1 instead of 1.2-a
*        1.2.1.2 instead of 1.2-b2 (beta with some bug fixes)
*        1.2.2.3 instead of 1.2-rc (release candidate)
*        1.2.3.0 instead of 1.2-r (commercial distribution)
*        1.2.3.5 instead of 1.2-r5 (commercial distribution with many bug fixes)
*
* History:
*               Jollen 2011-04-27  v1.0 created
*
*
*******************************************************************************/

#ifndef __HAL_VERSION_H
#define __HAL_VERSION_H

#ifdef __cplusplus
extern "C"
{
#endif /*__cplusplus*/

#define HAL_VERSION      0x02060000

#define SM_CHIP_1658     1658
#define SM_CHIP_1659     1659
#define SM_CHIP_1660     1660
#define SM_CHIP_1670     1670
#define SM_CHIP_TYPE     SM_CHIP_1670


#define HAL_GET_MAJOR(fv)    (((fv) & 0xFF000000) >> 24)
#define HAL_GET_MINOR(fv)    (((fv) & 0xFF0000) >> 16)
#define HAL_GET_BUILD(fv)    (((fv) & 0xFF00) >> 8)
#define HAL_GET_REVISION(fv) ((fv) & 0xFF)

#define HAL_COMBINE_VERSION(major,minor,build,revision) (((major) & 0xFF) << 24 | ((minor) & 0xFF) << 16 \
                                               | ((build) & 0xFF) << 8 | ((revision) & 0xFF))


#ifdef __cplusplus
extern "C"
}
#endif /*__cplusplus*/


#endif // end __HAL_VERSION_H
