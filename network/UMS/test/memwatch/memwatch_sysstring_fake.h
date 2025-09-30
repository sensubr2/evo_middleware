/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.


*************************************************************************/
#ifndef _memwatch_sysstring_fake_h
#define _memwatch_sysstring_fake_h

void fakeSYSTEMSTRING_InitWrapper(void);
int fakeSYSTEMSTRING_TermWrapper(void);

SYSTEM_STATUS fakeSYSTEMSTRING_Init(void);

SYSTEM_STATUS fakeSYSTEMSTRING_Term(void);

SYSTEM_STATUS fakeSYSTEMSTRING_Create(const uint8_t *encodedString,
        uint8_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle, const char* file, int line);

SYSTEM_STATUS fakeSYSTEMSTRING_CreateLong(const uint8_t *encodedString,
        uint16_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle, const char* file, int line);

SYSTEM_STATUS fakeSYSTEMSTRING_Clone(SYSTEMSTRING_Handle handle,
        SYSTEMSTRING_Handle *clonedString, const char* file, int line);

SYSTEM_STATUS fakeSYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle);

#endif
