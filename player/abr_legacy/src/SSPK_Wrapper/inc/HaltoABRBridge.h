/*
 * Copyright (c) 2012: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef __HAL_TO_ABR_BRIDGE__
#define __HAL_TO_ABR_BRIDGE__

/**
 * This file contains the details of the SmoothStream HAL to ABR API C interface.
 */

#include "pkPAL.h"
#include "IPTVDecoderHal.h"
#include "IPTVCryptoHal.h"
#include "pkExecutive.h"
#include "platPrivate.h"

#include "ABR_legacy.h"
#include "AbrCommon.h"

#ifdef __GNUC__
#include "stdint.h"
#endif

#define IPTV_HAL_NO_DECRYPT     (0x0)
#define IPTV_HAL_CHAIN_DECRYPT  (0x1)
#define IPTV_HAL_BLOCK_DECRYPT  (0x2)
#define IPTV_HAL_FLUSH_ONLY     (0x4)

/**
 * An Intermediate function to call the HandlePes function of the Smooth Streaming Bridge.
 * @param[in] pBridge A pointer to the bridge instance to make this call on.
 * @param[in] pts The PTS associated with the PES data.
 * @param[in] id The ID of the stream the PES data is from.
 * @param[in] pBuffer Pointer to the PES data.
 * @param[in] bufferFlags A flag to indicate if the data is encrypted or not, whether to discard it etc..
 */
void intermediatePesHandler(void * pBridge, DEPRECATED_ABR_PTS_90_KHZ pts, legacy_abr::porting::uint16_t id, PIPTV_HAL_BUFFER pBuffer, unsigned char bufferFlags);

/**
 * An intermediate function to initiate the RenderData callback of the Smooth Streaming Bridge.
 * This is done once The SSPK has indicated we have enough data to start the decoders.
 * @param[in] pBridge A pointer to the bridge instance to make this call on.
 * @param[in] renderType The type of rendering to begin.
 * @return A flag indicating if the renderData callback was actually made
 */
bool callRenderData(void * pBridge, const DEPRECATED_ABR_RENDER_TYPE renderType);

/**
 * @brief Callback to get the last displayed PTS
 * @param[in] pBridge A pointer to the bridge instance to make this call on.
 * @return The last displayed PTS in 90kHz format
 */
DEPRECATED_ABR_PTS_90_KHZ getLastDisplayPts(void * pBridge);

/**
 * @brief Callback to get the system time
 * @param[in] pBridge A pointer to the bridge instance to make this call on.
 * @return The system time in 90kHz format
 */
DEPRECATED_ABR_PTS_90_KHZ getSystemTime90kHz(void * pBridge);

/**
 * @brief Copy the buffer list from the SSPK buffer pool memory space to a separate memory space.
 * This is used to copy the data to a memory region that can be accessed by decryption hardware etc.
 * @param[in] pBridge A pointer to the bridge instance to make this call on.
 * @param[in] isVideo A flag to indicate whether the buffer list is video data.
 * @param[in] pInBufList Pointer to the input (SSPK) buffer list.
 * @param[out] pOutBufList Pointer to the output buffer list.
 * @return \li true if the data was successfully copied.
 *         \li false if the data was not successfully copied.
 */
bool copyBufferList(void * pBridge, bool isVideo, PIPTV_HAL_BUFFER pInBufList, PIPTV_HAL_BUFFER * pOutBufList);

/**
 * @brief Get the pointer to the current bridge instance
 * @retval Pointer to the current bridge instance
 */
void * getBridge();

/**
 * @brief Callback to determine the elapsed time since the bridges timer was last reset.
 * @param[in] pBridge A pointer to the bridge instance to make this call on.
 * @return The time in ms that has elapsed since the timer was last reset.
 */
unsigned long getTimerElapsedMS(void * pBridge);

/**
 * @brief Callback to reset the ebridges timer.
 * @param[in] pBridge A pointer to the bridge instance to make this call on.
 */
void resetTimer(void * pBridge);

/**
 * @brief Callback to determine if the bridge is currently delivering data
 * @param[in] pBridge A pointer to the bridge instance to make this call on.
 * @return The current delivery mode of the bridge..
 */
DEPRECATED_ABR_DELIVERY_MODE getCurrentDeliveryMode(void * pBridge);


#endif
