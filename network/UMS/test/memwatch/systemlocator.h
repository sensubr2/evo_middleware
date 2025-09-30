/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef __systemlocator_h_notreal
#define __systemlocator_h_notreal

#include "real_systemlocator.h"
#include "memwatch_syslocator_fake.h"

#define SYSTEMLOCATOR_Init \
    fakeSYSTEMLOCATOR_Init

#define SYSTEMLOCATOR_Term \
    fakeSYSTEMLOCATOR_Term

#define SYSTEMLOCATOR_Create(a, b) \
    fakeSYSTEMLOCATOR_Create(a, b, __FILE__, __LINE__)

#define SYSTEMLOCATOR_CreateEmpty(a, b, c) \
    fakeSYSTEMLOCATOR_CreateEmpty(a, b, c, __FILE__, __LINE__)

#define SYSTEMLOCATOR_Clone(a, b) \
    fakeSYSTEMLOCATOR_Clone(a, b, __FILE__, __LINE__)

#define SYSTEMLOCATOR_DeSerialize(a, b, c) \
    fakeSYSTEMLOCATOR_DeSerialize(a, b, c, __FILE__, __LINE__)

#define SYSTEMLOCATOR_Delete \
    fakeSYSTEMLOCATOR_Delete

#endif
