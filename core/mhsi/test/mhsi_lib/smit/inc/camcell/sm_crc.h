/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2008-2018.
//
//  File	:	sm_crc.h
//	Purpose	:	crc
//	History :
//				2012-06-08 created  by Jimmy Zhang.
//              2012-08-10 Modified by Jollen Wang
//
---------------------------------------------------------------------------*/

#ifndef  _CI_CRC_H_
#define  _CI_CRC_H_

unsigned short SM_CRCCode16(void* pvData, unsigned long dwSize);
unsigned short SM_CRCCode16Seq(void *pvData, unsigned long dwSize, unsigned short wInitValue);
unsigned long SM_CRCCode32(void* pvData, unsigned long dwSize);
unsigned long SM_CRCMPEG32(void* pvData, unsigned long dwSize);

#endif
