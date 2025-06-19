/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * systemui_util.h
  * ============================
  */

#ifndef __SYSTEMUI_UTIL_H__
#define __SYSTEMUI_UTIL_H__

STATUS SYSTEMUIUTIL_GetImageData (uint8_t *image_path, uint8_t **file_data, uint32_t *file_size);

STATUS SYSTEMUIUTIL_PutImageData (uint8_t *image_path, uint8_t *image_data, uint32_t image_size);

STATUS SYSTEMUIUTIL_AppendImageData(uint8_t *image_path, uint8_t *image_data, uint32_t image_size);

#endif /* __SYSTEMUI_UTIL_H__ */

