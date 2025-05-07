/*---------------------------------------------------------------------------
//
//  Copyright(C) SMIT Corporation, 2008.
//
//  File     :  sm_rng.h
//  Purpose  :  des module header
//  History  :
//
//
---------------------------------------------------------------------------*/

#ifndef __RNG_H
#define __RNG_H

#ifdef  __cplusplus
extern "C" {
#endif

#define RNG_ID_CNT      0
#define RNG_ID_RDD      1
#define RNG_ID_LC       2
#define RNG_ID_OSC      3
#define RNG_ID_BITOUT   4

#define RNG_ID_LC_MODE1			0
#define RNG_ID_LC_MODE2			1
#define RNG_ID_LC_MODE3			2
#define RNG_ID_LC_MODE4			3
int SM_RNG_Set_Mode(unsigned int i_iMode_ID, unsigned int i_iEn, unsigned int i_iMode);
void SM_GeneratePRNG(unsigned long i_rng_len, unsigned char *o_rng, unsigned long *o_rng_len);

//读取随机数宏，为了效率高特定义宏形式
#define SM_RNG_Get_LC_RDATA()   SM_HAL_READ_UINT32(( 0xfff38000 + 0x0c ))
#define SM_RNG_Get_RDD_RDATA()  SM_HAL_READ_UINT32(( 0xfff38000 + 0x08 ))
#define SM_RNG_Get_CNT_RDATA()  SM_HAL_READ_UINT32(( 0xfff38000 + 0x04 ))

#ifdef  __cplusplus
}
#endif

#endif

