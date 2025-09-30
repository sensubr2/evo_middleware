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
*  Task/Module Name : test
*  File Name        : cdi-mock.h
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : This file declares the interface provided to control the
*                     behavior of mock CDI implementation.
*
******************************************************************************/

#ifndef IRIS_IMPL_TEST_CDI_MOCK_H_
#define IRIS_IMPL_TEST_CDI_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */

/* External dependencies */

#include "iris-impl-util-pts-utils.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_TEST_CDI_MOCK
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
typedef struct _CDI_MOCK_STATS
{
    int demuxoutput_bytes_read;

    int chunkinput_bytes_written;
    uint32_t last_ready_chunkid;
} CDI_MOCK_STATS;

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

void CDI_MOCK_ResetStats(void);
void CDI_MOCK_GetStats(CDI_MOCK_STATS *p_stats);

void CDI_MOCK_SetDisplayPTS(IRIS_IMPL_PTS_t display_pts);
void CDI_MOCK_SetClockSTC(IRIS_IMPL_PTS_t current_stc);

void CDI_MOCK_SetScdViaLiveSharingRemux(int is_set);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_CDI_MOCK_H_ */
