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

#ifndef __systemstring_h_notreal
#define __systemstring_h_notreal

#include "real_systemstring.h"
#include "memwatch_sysstring_fake.h"

#define SYSTEMSTRING_Init \
    fakeSYSTEMSTRING_Init

#define SYSTEMSTRING_Term \
    fakeSYSTEMSTRING_Term

#define SYSTEMSTRING_Create(a, b, c, d, e, f)\
    fakeSYSTEMSTRING_Create(a, b, c, d, e, f, __FILE__, __LINE__)

#define SYSTEMSTRING_CreateLong(a, b, c, d, e, f)\
    fakeSYSTEMSTRING_CreateLong(a, b, c, d, e, f, __FILE__, __LINE__)

#define SYSTEMSTRING_Clone(a,b) \
    fakeSYSTEMSTRING_Clone(a, b,  __FILE__, __LINE__)

#define SYSTEMSTRING_Destroy \
    fakeSYSTEMSTRING_Destroy

#endif
