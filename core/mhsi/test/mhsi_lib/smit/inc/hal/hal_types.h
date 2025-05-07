/*******************************************************************************
* Copyright (C), 2003-2011, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_types.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2011-04-27
* Description:  SM1670 HAL trace types header
* History:
*               Jollen 2011-04-27  v1.0 created
*******************************************************************************/

#ifndef __HAL_TYPES_H
#define __HAL_TYPES_H

#include <cyg/infra/cyg_type.h>
#include <hal_core.h>

#ifdef __cplusplus
extern "C"{
#endif

#define __CORTEX_CM3_

typedef enum
{
    FALSE = 0ul,    /* false */
    TRUE  = 1,      /* true */
}bool_t;

//common types definiation
#ifndef OK
#define OK 0
#endif

#ifndef NULL
#define NULL ((void*)0)
#endif

//common macro
#ifndef LOBYTE
#define LOBYTE(w)           ((unsigned char)((w) & 0xFF))
#endif

#ifndef HIBYTE
#define HIBYTE(w)           ((unsigned char)(((unsigned short)(w) >> 8) & 0xFF))
#endif

#define SAFE_PSET(ptr, value)   {if(ptr) *ptr = value;}

#ifndef countof
#define countof(array) (sizeof(array)/sizeof(array[0]))
#endif

#define SM_MACRO_START do {
#define SM_MACRO_END   } while (0)

#ifndef EMPTY_STATEMENT
#define EMPTY_STATEMENT SM_MACRO_START SM_MACRO_END
#endif

#ifndef BIT
#define BIT(n) (0x01uL << (n))
#define BIT0  0x00000001uL
#define BIT1  0x00000002uL
#define BIT2  0x00000004uL
#define BIT3  0x00000008uL
#define BIT4  0x00000010uL
#define BIT5  0x00000020uL
#define BIT6  0x00000040uL
#define BIT7  0x00000080uL
#define BIT8  0x00000100uL
#define BIT9  0x00000200uL
#define BIT10 0x00000400uL
#define BIT11 0x00000800uL
#define BIT12 0x00001000uL
#define BIT13 0x00002000uL
#define BIT14 0x00004000uL
#define BIT15 0x00008000uL
#define BIT16 0x00010000uL
#define BIT17 0x00020000uL
#define BIT18 0x00040000uL
#define BIT19 0x00080000uL
#define BIT20 0x00100000uL
#define BIT21 0x00200000uL
#define BIT22 0x00400000uL
#define BIT23 0x00800000uL
#define BIT24 0x01000000uL
#define BIT25 0x02000000uL
#define BIT26 0x04000000uL
#define BIT27 0x08000000uL
#define BIT28 0x10000000uL
#define BIT29 0x20000000uL
#define BIT30 0x40000000uL
#define BIT31 0x80000000uL
#endif //BIT

#ifndef NIB0
#define NIB0 ((unsigned char)(BIT0  | BIT1  | BIT2  | BIT3))
#define NIB1 ((unsigned char)(BIT4  | BIT5  | BIT6  | BIT7))
#define NIB2 ((unsigned short)(BIT8  | BIT9  | BIT10 | BIT11))
#define NIB3 ((unsigned short)(BIT12 | BIT13 | BIT14 | BIT15))
#define NIB4 ((unsigned long)(BIT16 | BIT17 | BIT18 | BIT19))
#define NIB5 ((unsigned long)(BIT20 | BIT21 | BIT22 | BIT23))
#define NIB6 ((unsigned long)(BIT24 | BIT25 | BIT26 | BIT27))
#define NIB7 ((unsigned long)(BIT28 | BIT29 | BIT30 | BIT31))
#endif //NIB0

#ifndef BYTE0
#define BYTE0 (NIB0 | NIB1)
#define BYTE1 (NIB2 | NIB3)
#define BYTE2 (NIB4 | NIB5)
#define BYTE3 (NIB6 | NIB7)
#endif //BYTE0

#ifndef WORD0
#define WORD0 (BYTE0 | BYTE1)
#define WORD1 (BYTE2 | BYTE3)
#endif //WORD0

// HAL read/write macro
#define HAL_READ_U8(_register_)               *((volatile unsigned char *)(_register_))
#define HAL_READ_U16(_register_)             *((volatile unsigned short *)(_register_))
#define HAL_READ_U32(_register_)             *((volatile unsigned long *)(_register_))

#define HAL_WRITE_U8(_register_, _value_)     (*((volatile unsigned char *)(_register_)) = (_value_))
#define HAL_WRITE_U16(_register_, _value_)   (*((volatile unsigned short *)(_register_)) = (_value_))
#define HAL_WRITE_U32(_register_, _value_)   (*((volatile unsigned long *)(_register_)) = (_value_))

#ifdef __CORTEX_CM3_
#define ASN_READ_UINT16(ptr)   (__REV16((*(unsigned short*)(ptr))))

#define ASN_WRITE_UINT16(ptr, value)  do{   \
                                *((unsigned short*)(ptr)) = (unsigned short)(__REV16((value))); }while(0);

#define ASN_READ_UINT24(ptr)    (__REV((*(unsigned long*)(ptr))) >> 8)

#define ASN_WRITE_UINT24(ptr, value)  do{   \
                                *((unsigned char*)(ptr)+0) = (unsigned char)(((value) >> 16)&0xFF); \
                                *((unsigned char*)(ptr)+1) = (unsigned char)(((value) >> 8)&0xFF);      \
                                *((unsigned char*)(ptr)+2) = (unsigned char)(((value) >> 0)&0xFF); }while(0);

#define ASN_READ_UINT32(ptr)    (__REV((*(unsigned long*)(ptr))))

#define ASN_WRITE_UINT32(ptr, value)   do{   \
                                *((unsigned long*)(ptr)) = (unsigned long)(__REV((value))); }while(0);

#else
#define ASN_READ_UINT16(ptr)    ((unsigned short)((((unsigned short)(*(unsigned char*)(ptr)))<<8)   \
                                | *((unsigned char*)(ptr)+1)))
#define ASN_WRITE_UINT16(ptr, value)  do{   \
                                *((unsigned char*)(ptr)+0) = (unsigned char)(((value)>>8)&0xFF);        \
                                *((unsigned char*)(ptr)+1) = (unsigned char)(((value)>>0)&0xFF); }while(0);
#define ASN_READ_UINT24(ptr)    (((unsigned long)*(unsigned char*)(ptr) + 0) << 16  \
                                | ((unsigned long)*((unsigned char*)(ptr) + 1)) << 8    \
                                | ((unsigned long)*((unsigned char*)(ptr) + 2)) << 0)
#define ASN_WRITE_UINT24(ptr, value)  do{   \
                                *((unsigned char*)(ptr)+0) = (unsigned char)(((value) >> 16)&0xFF); \
                                *((unsigned char*)(ptr)+1) = (unsigned char)(((value) >> 8)&0xFF);      \
                                *((unsigned char*)(ptr)+2) = (unsigned char)(((value) >> 0)&0xFF); }while(0);
#define ASN_READ_UINT32(ptr)    ((((unsigned long)*((unsigned char*)(ptr) + 0)) << 24)  \
                                | (((unsigned long)*((unsigned char*)(ptr) + 1)) << 16) \
                                | (((unsigned long)*((unsigned char*)(ptr) + 2)) << 8)  \
                                | ((unsigned long)*((unsigned char*)(ptr) + 3)) << 0)
#define ASN_WRITE_UINT32(ptr, value) do{    \
                                *((unsigned char*)(ptr)+0) = (unsigned char)(((value) >> 24)&0xFF); \
                                *((unsigned char*)(ptr)+1) = (unsigned char)(((value) >> 16)&0xFF); \
                                *((unsigned char*)(ptr)+2) = (unsigned char)(((value) >> 8)&0xFF);      \
                                *((unsigned char*)(ptr)+3) = (unsigned char)(((value) >> 0)&0xFF); }while(0);
#endif


#ifdef __cplusplus
}
#endif

#endif // __HAL_TYPES_H
