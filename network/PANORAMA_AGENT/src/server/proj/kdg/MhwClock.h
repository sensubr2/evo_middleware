#ifndef  _MHWCLOCK_H_
#define  _MHWCLOCK_H_

/*
 * Copyright (c) NDS Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS Technologies.
 */

#include <time.h>
#include <sys/time.h>
#include <stdbool.h>
#include <stdint.h>

#define LOCAL_TIME 0
#define GMT_TIME 1

/* 13H (DST) = 13 * 60 * 60 * 1000 */
#define GMT_OFFSET_RANGE 46800000

typedef void (*MhwClock_TimeCallBack_t)(unsigned char* section, int length, int64_t timeDifference, void* ctx);

void MhwClockSetTime(int64_t ms, char flag, bool fromStream);

bool MhwClockIsTimeFromStream(void);

int64_t MhwClockGetTime(char flag);

void MhwClockSetOffsetGMT(int64_t offset);

int64_t MhwClockGetOffsetGMT(void);

int64_t MhwClockGetClock(void);

void MhwClockMillisToUTC(int64_t timeMillis, unsigned char* buffer);

int64_t MhwClockUTCToMillis(unsigned char* buffer, int32_t offset);

int32_t MhwClockInit(int updatePeriod);

void MhwClockTimeMillis(uint32_t *seconds, uint32_t *milliseconds);

int MhwClockGmtime(time_t *timeSecond, struct tm *timeTM);

void MhwClockLocaltime(time_t *timeSecond, struct tm *timeTM);

uint32_t MhwClockGetTickCount(void);

uint32_t MhwClockConvertTicksToTime(uint32_t timeTicks, uint32_t *seconds, uint32_t *microseconds);

void MhwClockRegisterTOTCallBack(MhwClock_TimeCallBack_t function, void* ctx);

void MhwClockRemoveTOTCallBack(MhwClock_TimeCallBack_t function);

uint32_t MhwClockBCDToSecond(unsigned char* buffer, int32_t offset);
/*
 * convert tm structure to millisecond (since the Epoch)
 */
int64_t MhwClockTMToMillis(struct tm *timeTM);
/*
 * convert millisecond (since the Epoch) to tm structure
 */
void MhwClockMillisToTM(int64_t timeMillis, struct tm *timeTM);

void MhwClockWakeUp(void);

/********************************************************
 *      EXTERNAL FUNCTIONS     *
 ********************************************************/

/*!
 * \brief ProbeSet start function : registers the ProbeSet to SMI.
 *
 * \return an error code which specifies the function call result.
 */
//MHAP_SMI_ErrorCode_e Clock_ProbeSet_Start(MHAP_SMI_smiFunctions_t* smiFunctions);


/*!
 * \brief ProbeSet stop function : unregisters the ProbeSet to SMI.
 *
 * \return an error code which specifies the function call result.
 */
//MHAP_SMI_ErrorCode_e Clock_ProbeSet_Stop(void);



/*!
 * \brief ProbeSet destroy function.
 *
 * \return an error code which specifies the function call result.
 */
//MHAP_SMI_ErrorCode_e Clock_ProbeSet_Destroy(void);

#endif
