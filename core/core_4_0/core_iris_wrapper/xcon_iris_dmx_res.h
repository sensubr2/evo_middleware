/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : [IRIS-SDK][IRIS-2.0]
*  File Name        : xcon_iris_dmx_res.h
*
*  Description      : This file implements extensions to CORE for supporting
*                     Demux related functionality
*
*****************************************************************************/

#ifndef _XCON_IRIS_DMX_RES_H_
#define _XCON_IRIS_DMX_RES_H_

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* Ansi includes */
#include <string.h>     /* for memset */


/* General includes */
#include "ucos.h"       /* for OS_EVENT in svmxconn.h */

/* SERVMON includes */
#include "svmcmpnt.h"   /* for res_mang.h, svmxconn.h */
#include "svmxconn.h"   /* for CORE_CONNECTION, RES_UNALLOCATED, RES_ALLOCATED, res_mang.h */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/*                       FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
#if defined(IRIS_LIVE_SWTSP)
XC_DEMUX* ResSelectPlayDemuxForSWTSP(void);
void AllocateDemuxSWTSP(CORE_CONNECTION *pcc);
void ReleaseDemuxSWTSP(CORE_CONNECTION *pcc);
#endif

#if defined(IRIS_DATA_VIA_REMUX) && !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
void AllocateDemuxSCDRemux(CORE_CONNECTION *pcc);
XC_DEMUX* ResSelectDemuxForSCDRemux(void);
void ReleaseDemuxSCDRemux(CORE_CONNECTION *pcc);
#endif


#ifdef __cplusplus
}
#endif

#endif

