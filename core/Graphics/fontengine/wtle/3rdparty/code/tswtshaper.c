/*****************************************************************************
 *
 *  tswtshaper.c  - .dll build seed file -- forced undefined references.
 *
 *  Copyright (C) 2010, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#include "tsshaperapi.h"

/*
   this is used just to cause certain undefined references which will
   pull objects from archive libraries into dynamically linked library
*/
void
TsDontEverCallThisFunction(void)
{
    TsFixed_mul(0,0);
    TsTag_toString(0, NULL);
    TsShaper_new(NULL);
    TsShaperFont_new(NULL, NULL, NULL);
    TsThaiDict_new(NULL, NULL);
    TsUniEnc_decodeUTF8(NULL, 0, NULL);
    TsOtLayoutManager_new(NULL);
    TsOtCache_new(NULL);
}
