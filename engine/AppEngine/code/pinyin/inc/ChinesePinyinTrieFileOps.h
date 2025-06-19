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
*  File Name           :  ChinesePinyinAPI.c                                  *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Declarations of functions regarding pinyin          *
*                           dictionary file's reading/parsing for Pinyin IME  *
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

#ifndef _CHINESE_PINYIN_IME_PINYIN_TRIE_FILE_OPS_H_
#define _CHINESE_PINYIN_IME_PINYIN_TRIE_FILE_OPS_H_

#include "ChinesePinyinTypes.h"

/* File handler definition */
typedef PINYIN_IME_STATUS ( *PINYIN_TRIE_PROCESS_LINE_FROM_FILE_HANDLER )(
    const UBYTE *single_line_str,
    PINYIN_IME_SIZE_TYPE line_str_len,
    void *args );

/* From a given line in dictionary , insert a trie tree node and/or a 
   candidate node */
PINYIN_IME_STATUS PinyinTrie_BuildTrieTree( const UBYTE *file_name );

#endif

#endif

