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
#ifndef STORE_H
#define STORE_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Put the calling thread to sleep based on the current limit and the amount acquired so far.
 * @param[in] amountAcquired Bytes acquired so far.
 */
void throttle(const unsigned long amountAcquired);

#ifdef __cplusplus
}
#endif

#endif
