/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Watermark                                           *
*  Task/Module Name    :  Watermark API's
*  File Name           :  wm_utils.h
*  Description         :  API's for accessing the common utility functions    *
*..Author              :  dchellam
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _WM_UTILS_H
#define _WM_UTILS_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

#define WM_TLV_INVALID_TAG  (0x00)

#define WM_CONVERT_SEC_TO_MICS                   (1000000)       /* convert seconds to microseconds */

#define WM_IMAGE_PROP_TAG_SIZE         1
#define WM_IMAGE_PROP_LENGTH_SIZE      1

/*gets the current screen width*/
int32_t WmUtils_GetCurrentScreenWidth(void);

/*gets the current screen height*/
int32_t WmUtils_GetCurrentScreenHeight(void);

/* gettimeofday returns seconds since epoch time
   here we clip the seconds in a [0-64s] range */
uint32_t WmUtils_GetCurrentTime(void);

/* gets the Stb's NDS time converts to Ansi type. */
WM_STATUS WmUtils_GetCurrentPOSIXTime(uint32_t* posix_time);

void WmUtils_GetUlongFromByteArray(uint8_t* in_buffer, uint16_t num_bytes, uint32_t* data);

void WmUtils_GetUlongFromBEByteArray(uint8_t const* in_buffer, uint8_t num_bytes, uint32_t* data);

uint32_t WmUtils_PutValueIntoBigEndien(uint8_t* buffer, int32_t length, uint32_t value);

uint32_t WmUtils_ExtractVerifierDesc(uint8_t user_tag, uint8_t const* in_buffer, uint32_t buff_length, void* pvOutDesc);

void WmUtils_CreateDataDestDesc(uint32_t value, DATA_DESTINATION_008_DESCRIPTOR* data_dest);


#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _WM_UTILS_H */

