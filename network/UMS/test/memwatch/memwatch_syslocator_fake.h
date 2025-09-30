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

#ifndef _memwatch_syslocator_fake_h
#define _memwatch_syslocator_fake_h

void fakeSYSTEMLOCATOR_InitWrapper(void);

int fakeSYSTEMLOCATOR_TermWrapper(void);

SYSTEM_STATUS fakeSYSTEMLOCATOR_Init(void);

SYSTEM_STATUS fakeSYSTEMLOCATOR_Term(void);

SYSTEM_STATUS fakeSYSTEMLOCATOR_Create(uint8_t *external_representationPtr,
                                       SYSTEMLOCATOR_Handle *handlePtr,
                                       const char* file, int line);

SYSTEM_STATUS fakeSYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_Protocol protocol,
                                            SYSTEMLOCATOR_Type type,
                                            SYSTEMLOCATOR_Handle *handle,
                                            const char* file, int line);

SYSTEM_STATUS fakeSYSTEMLOCATOR_Clone(SYSTEMLOCATOR_Handle handle,
                                      SYSTEMLOCATOR_Handle *clone_handle,
                                      const char* file, int line);

SYSTEM_STATUS fakeSYSTEMLOCATOR_DeSerialize(const uint8_t *const serializedBuffer,
                                            SYSTEMLOCATOR_Handle *const handle,
                                            uint32_t *const bytesReadPtr,
                                            const char* file, int line);

SYSTEM_STATUS fakeSYSTEMLOCATOR_Delete(SYSTEMLOCATOR_Handle handle);

#endif
