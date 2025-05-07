/*******************************************************************************
* Copyright (C), 2003-2012, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    sm_zlib.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2012-07-05
* Description:  Zlib compatible layer APIs header file
* History:
*               Jollen Wang  2012-07-05  v1.0 created
*******************************************************************************/

#ifndef __SM_ZLIB_H
#define __SM_ZLIB_H

#ifdef  __cplusplus
extern "C" {
#endif

unsigned long SM_ZlibUnCompress(unsigned char *o_data, unsigned long *o_data_len,
                                const unsigned char *i_data, unsigned long i_data_len);
/*
unsigned long SM_ZlibCompress(unsigned char *dest,unsigned long *destLen, 
                              const unsigned char *source, unsigned long sourceLen);
*/

#ifdef  __cplusplus
}
#endif

#endif // __SM_ZLIB_H
