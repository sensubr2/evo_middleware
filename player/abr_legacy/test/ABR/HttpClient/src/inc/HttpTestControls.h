/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef __ABR_HTTP_TEST_CONTROLS_H__
#define __ABR_HTTP_TEST_CONTROLS_H__

/** First bit of async control flag changes memory layout */
#define ABR_TEST_HTTP_MEMORY_BIT 0
/** Second bit of async control flag changes free behaviour */
#define ABR_TEST_HTTP_FREE_BIT 1

/** Usage flag specifying memory layout, Circular Buffer is used and adjacent memory can be combined */
#define ABR_TEST_HTTP_USE_CIRCULAR_MEMORY (1 << ABR_TEST_HTTP_MEMORY_BIT)
/** Usage flag specifying memory layout, every allocation is separate and requires a separate free call */
#define ABR_TEST_HTTP_USE_MALLOC_MEMORY (0 << ABR_TEST_HTTP_MEMORY_BIT)

/** Usage flag specifying free behaviour, every free call returns PENDING and frees on an internal thread */
#define ABR_TEST_HTTP_FREE_ALWAYS_ASYNC (1 << ABR_TEST_HTTP_FREE_BIT)
/** Usage flag specifying free behaviour, every free call returns COMPLETE and frees synchronously */
#define ABR_TEST_HTTP_FREE_ALWAYS_SYNC (0 << ABR_TEST_HTTP_FREE_BIT)

/** Enables throttling of synchronous downloads */
#define ABR_TEST_HTTP_THROTTLING_ENABLED 1
/** Disables throttling of synchronous downloads */
#define ABR_TEST_HTTP_THROTTLING_DISABLED 0

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Control function to adjust behaviour of async Http client.
 * Default setting is (ABR_HTTP_POOL_IS_CIRCULAR | ABR_TEST_HTTP_FREE_ALWAYS_SYNC)
 * @param flags Bit-mask selecting various internal options
 */
void TestEnableHttpAsyncControl(int flags);

/**
 * Control function to adjust behaviour of sync Http client.
 * @param flags Specifies control flags, only throttling of synchronous downloads supported
 */
void TestEnableHttpThrottling(int flags);

/**
 * A store for the value of Bitrate you want to throttle the downloads to.
 **/
extern long _brLimit;

#ifdef __cplusplus
}
#endif

#endif // __ABR_HTTP_TEST_CONTROLS_H__
