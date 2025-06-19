/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Pinyin IME                                          *
*  File Name           :  ChinesePinyinOSSupport.h                            *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Declarations of OS abstraction layer of Pinyin      *
*                           IME module                                        *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0.0.0  $$Author:  pxshu  $$Date: Jan 30 2013 14:26:02  $    *
*                                                                             *
******************************************************************************/

#ifdef FEATURE_CHINESE_INPUT_METHOD

#ifndef _CHINESE_PINYIN_IME_OS_SUPPORT_H_
#define _CHINESE_PINYIN_IME_OS_SUPPORT_H_

#include "ChinesePinyinTypes.h"
#include "ChinesePinyinCfg.h"

#ifdef WIN32_VC
/* For windows env */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* File handler type for C lib file opreating functions */
typedef  FILE*  PINYIN_FILE_HANDLE;

#else
#ifdef PINYIN_MODULE_USE_OFS
/* use OFS interfaces */
/* File handler type(for OFS) */
typedef struct
{
    OBJ_TAG file_handle;
    UBYTE *file_content_start;
}PINYIN_FILE_HANDLE;
#else
/* use FFS interfaces */
/* File handler type(for FFS/JFFS) */
typedef ULONG   PINYIN_FILE_HANDLE;
#endif

#endif

/* Allocate memory blocks */
PINYIN_IME_STATUS PinyinOS_MemoryAlloc(
    PINYIN_IME_SIZE_TYPE memory_block_size,
    void **new_memory_block );

/* Resize allocated memory blocks */
PINYIN_IME_STATUS PinyinOS_MemoryRealloc(
    PINYIN_IME_SIZE_TYPE memory_block_size_new,
    void **memory_block );

/* Free memory blocks */
PINYIN_IME_STATUS PinyinOS_MemoryFree(
    void *memory_block );

/* Open a file in read-only mode and get file length */
PINYIN_IME_STATUS PinyinOS_FileOpenForRead(
    const UBYTE *file_name,
    PINYIN_FILE_HANDLE *file_handle,
    PINYIN_IME_SIZE_TYPE *file_length );

/* Read file content */
PINYIN_IME_STATUS PinyinOS_FileRead(
    PINYIN_FILE_HANDLE *file_handle,
    void *read_buffer,
    PINYIN_IME_SIZE_TYPE file_read_offset,
    PINYIN_IME_SIZE_TYPE file_read_length,
    PINYIN_IME_SIZE_TYPE *file_read_actual );

/* Close a file */
PINYIN_IME_STATUS PinyinOS_FileClose(
    PINYIN_FILE_HANDLE *file_handle );

/* Compare strings */
PINYIN_IME_STATUS PinyinOS_Strcmp(
    UBYTE *string1,
    UBYTE *string2 );

/* Get string length */
PINYIN_IME_SIZE_TYPE PinyinOS_Strlen(
    UBYTE *string );

/* Copy strings */
void PinyinOS_Strcpy(
    UBYTE *dest,
    UBYTE *src );

#endif

#endif

