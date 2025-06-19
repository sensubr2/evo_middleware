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
*  File Name           :  ChinesePinyinCfg.h                                  *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Configurations of Pinyin IME module                 *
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

#ifndef _CHINESE_PINYIN_IME_CFG_H_
#define _CHINESE_PINYIN_IME_CFG_H_

/* Use OFS in IME. FFS is not used anymore */
#define PINYIN_MODULE_USE_OFS                            (1)

/* Maximum length of input number string(also pinyin string) */
#define PINYIN_MAX_INPUT_LEN                            (8)

/* Delete key.code.  Not used currently */
#define PINYIN_DELETE_KEY                               '*'

#ifdef PINYIN_MODULE_USE_OFS
/* Pinyin dictionary file name. On STB please put this file into root dictionary of OFS(internal FM) */
#define PINYIN_TRIE_DATABASE_FILE                       "file:/PinyinDB.txt"
#else
/* Pinyin dictionary file name. On STB please put this file into root dictionary of FFS/JFFS/WIN32 */
#define PINYIN_TRIE_DATABASE_FILE                       "PinyinDB.txt"
#endif

/* Separator char. This char can separate the number string into 2 syllabus. Not used currently */
#define PINYIN_TRIE_SEPARATOR_CHAR                      '#'

/* Bytes to read each time in dictionary file during module initialization */
#define PINYIN_FILE_READ_STEP_LEN                       (512)

/* Maximum number of pinyin strings for each input number string */
#define PINYIN_MAX_PINYIN_STRINGS_FROM_NUMBER_STR       (10)

/* Maximum number of trie nodes PinyinTrie_GetTrieNodesFromInput() would return */
#define PINYIN_MAX_TRIE_NODES_RETURN                    (PINYIN_MAX_INPUT_LEN)

/* Maximum string length of Chinese candidate string for each pinyin string */
#define PINYIN_MAX_STRING_LENGTH_CHINESE_CHAR           (512)

/* Minimum length of a single Chinese character in current encoding method(UTF8) */
#define PINYIN_MIN_LEN_SINGLE_CHINESE_CHAR_ENCODED      (2)

/* Boundary of valid digits in number strings */
#define PINYIN_VALID_T9_NUM_KEY_MIN                     '2'
#define PINYIN_VALID_T9_NUM_KEY_MAX                     '9'

/* Character in dictionary file that separates different data sections in a single line */
#define PINYIN_DB_FILE_SECTION_SEPARATOR_CHAR           ' '

/* Boundary of valid chars in pinyin strings */
#define PINYIN_DB_FILE_VALID_PINYIN_CHAR_MIN            'a'
#define PINYIN_DB_FILE_VALID_PINYIN_CHAR_MAX            'z'

/* Length of BOM for UTF8 encoded files(EB BB BF) */
#define PINYIN_DB_FILE_UTF8_BOM_LENGTH                  (0)

/* Length of newline char(for WINDOWS it's 0D 0A, and for linux it's 0A only) */
#ifdef WIN32_VC
#define PINYIN_DB_NEWLINE_CHAR_LENGTH                   (2)
#else
#define PINYIN_DB_NEWLINE_CHAR_LENGTH                   (1)
#endif

#endif

#endif

