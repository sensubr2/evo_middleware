/*
 * Copyright (c) 2013: Cisico Limited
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

#ifndef VGCDRM_MOCK_H
#define VGCDRM_MOCK_H

char * mock_get_custom_data(void);
void changeStatus(uint32_t newFlags, bool notify);
void resetStatus();

#endif /* #define VGCDRM_MOCK_H */
