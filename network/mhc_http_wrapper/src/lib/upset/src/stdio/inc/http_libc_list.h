/*
 * Copyright (c) NDS Limited 2005
 *
 * PROPRIETARY & CONFIDENTIAL
 * 
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
/* Written by J. Dubost */
/* April 2006 */

#ifndef _HTTP_LIBC_LIST_H
#define _HTTP_LIBC_LIST_H

#include <stdint.h>

void   HTTP_LIBC_ListRemoveItem(void * item);
int8_t HTTP_LIBC_ListInsertItem(void * item);
void * HTTP_LIBC_ListGetItem(void * item, int (*cmp)(void *, void *));
	
#endif
