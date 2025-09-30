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
*  Project Nam      : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : test-dvb-pid.h
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : Provides fixed DVB PIDs to be used by multiple modules
*
******************************************************************************/

#ifndef TEST_DVB_PID_H_
#define TEST_DVB_PID_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @TEST_DVB_PID
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

#define SCD_STREAM_PID      1288
#define TMS_STREAM_PID_1    480
#define TMS_STREAM_PID_2    481
#define TMS_STREAM_PID_3    490
#define LIVE_STREAM_AUDIO_PID 1289
#define LIVE_STREAM_VIDEO_PID 1290

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* #ifndef TEST_DVB_PID_H_ */
