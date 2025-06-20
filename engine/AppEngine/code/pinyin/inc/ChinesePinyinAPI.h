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
*  File Name           :  ChinesePinyinAPI.h                                  *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  API declarations of Pinyin IME module for NF plugin *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0.0.0  $$Author:  pxshu  $$Date: Jan 30 2013 14:26:02  $    *
*                                                                             *
******************************************************************************/

#ifndef _CHINESE_PINYIN_IME_API_H_
#define _CHINESE_PINYIN_IME_API_H_

#include "ChinesePinyinTypes.h"

#define PINYIN_API

/*****************************************************************************/
/* Function: ENGAPIPinyinIMEInputNumber                                      */
/*                                                                           */
/* Description: Get pinyin string candidates from number string.             */
/*                This number string is the sequence of key presses from RC  */
/*                                                                           */
/* Returns:                                                                  */
/*   PINYIN_IME_STATUS_OK  : Function returned successfully                  */
/*   PINYIN_IME_STATUS_INTERNAL_ERR  : Internal errors occured. May be       */
/*                                       caused by corruption of internal    */
/*                                       data structures                     */
/*   PINYIN_IME_STATUS_INVALID_ARG  :  Some of input arguments are invalid   */
/*   PINYIN_IME_STATUS_NO_CANDIDATES:  No pinyin candidates could be given.  */
/*                                       This return status means that input */
/*                                       cannot make a valid pinyin string   */
/* Parameters:                                                               */
/*      number_str          : sequence of key press on RC                    */
/*      number_str_len      : string length of number_str                    */
/*      pinyin_str_array    : buffer to store pinyin strings returned        */
/*      pinyin_str_count    : As input, it means bytes of buffer allocated   */
/*                              by caller; as output it means number of      */
/*                              pinyin strings returned                      */
/*                                                                           */
/*****************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputNumber(
    UBYTE *number_str,
    PINYIN_IME_SIZE_TYPE number_str_len,
    UBYTE **pinyin_str_array,
    PINYIN_IME_SIZE_TYPE *pinyin_str_count );


/*****************************************************************************/
/* Function: ENGAPIPinyinIMEInputPinyin                                      */
/*                                                                           */
/* Description: Get Chinese candidates as a string(UTF8) from pinyin string. */
/*                                                                           */
/* Returns:                                                                  */
/*   PINYIN_IME_STATUS_OK  : Function returned successfully                  */
/*   PINYIN_IME_STATUS_INTERNAL_ERR  : Internal errors occured. May be       */
/*                                       caused by corruption of internal    */
/*                                       data structures                     */
/*   PINYIN_IME_STATUS_INVALID_ARG  :  Some of input arguments are invalid   */
/*   PINYIN_IME_STATUS_NO_CANDIDATES:  No Chinese candidates could be given. */
/*                                       This return status means that no    */
/*                                       Chinese characters are associated   */
/*                                       to input pinyin string              */
/* Parameters:                                                               */
/*      pinyin_str          : pinyin string as input                         */
/*      pinyin_str_len      : string length of pinyin_str                    */
/*      chinese_candidate_str    : buffer to store returned Chinese          */
/*                                   candidate characters                    */
/*      chinese_candidates_str_len    : As input, it means bytes of buffer   */
/*                                        allocated by caller;               */
/*                                      As output it means number of bytes   */
/*                                        returned                           */
/*                                                                           */
/*****************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputPinyin(
    UBYTE *pinyin_str,
    PINYIN_IME_SIZE_TYPE pinyin_str_len,
    UBYTE *chinese_candidate_str,
    PINYIN_IME_SIZE_TYPE *chinese_candidates_str_len );


/*****************************************************************************/
/* Function: ENGAPIPinyinIMEInitPinyin                                       */
/*                                                                           */
/* Description: initializes Chinese Pinyin IME module                        */
/*                                                                           */
/* Returns:                                                                  */
/*   PINYIN_IME_STATUS_OK  : Function returned successfully                  */
/*   PINYIN_IME_STATUS_INTERNAL_ERR  : Internal errors occured. May be       */
/*                                       caused by corruption of internal    */
/*                                       data structures                     */
/* Parameters: void                                                          */
/*                                                                           */
/*****************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInitPinyin( void );


/*****************************************************************************/
/* Function: ENGAPIPinyinIMEInitPinyin                                       */
/*                                                                           */
/* Description: destroys Chinese Pinyin IME module                           */
/*                                                                           */
/* Returns:                                                                  */
/*   PINYIN_IME_STATUS_OK  : Function returned successfully                  */
/*   PINYIN_IME_STATUS_INTERNAL_ERR  : Internal errors occured. May be       */
/*                                       caused by corruption of internal    */
/*                                       data structures                     */
/* Parameters: void                                                          */
/*                                                                           */
/*****************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEDestroyPinyin( void );


/*****************************************************************************/
/* Function: ENGAPIPinyinIMEGetInformation                                   */
/*                                                                           */
/* Description: This function returns statistical data such as maximum       */
/*                length of pinyin strings in DB file, maximum pinyin        */
/*                strings for each number string, and maximum string length  */
/*                for Chinese characters associated to each pinyin string    */
/*                                                                           */
/* Returns:                                                                  */
/*   PINYIN_IME_STATUS_OK  : Function returned successfully                  */
/*   PINYIN_IME_STATUS_INVALID_ARG  : input is invalid                       */
/* Parameters:                                                               */
/*   pinyin_stat_info : buffer to store statistical data                     */
/*                                                                           */
/*****************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEGetInformation(
    PINYIN_IME_STAT_INFO *pinyin_stat_info );

#endif

