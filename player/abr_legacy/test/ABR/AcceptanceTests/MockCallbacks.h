/*
 * Copyright (c) 2011: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef __MOCK_CALLBACKS_H__
#define __MOCK_CALLBACKS_H__

#include "ABR.h"

const char *const getMockName(const void *const func);

void mockStreamingReady(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo, const int followingFlush, const int followingEcmPmtChange);
void mockStartOfChunk(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo);
void mockEndOfChunk(ABR_SESSION s);
void mockHandleData(ABR_SESSION s, const char *const ts, const unsigned long tsLength);
void mockStatusCatcher(ABR_SESSION s, const ABR_STATUS status);

extern ABR_CALLBACKS call;
extern ABR_CALLBACKS demuxCall;

#endif //__MOCK_CALLBACKS_H__
