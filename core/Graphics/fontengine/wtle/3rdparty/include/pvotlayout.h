/*****************************************************************************
 *
 *  pvotlayout.h - private interface to OpenType layout.
 *
 *  Copyright (C) 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/
#ifndef PVOTLAYOUT_H
#define PVOTLAYOUT_H
#include "otlayout.h"

TS_BEGIN_HEADER

/******************************************************************************
 *
 *  Gets OT layout GSUB script.
 *
 *  Parameters:
 *      l      - [in] pointer to TsOtLayout object
 *      script - [in/out] pointer to TsTag value, returns script of gsub table present in TsOtLayout object
 *
 *  Return value:
 *      void
 *
 *  <GROUP layout>
 */
TsVoid
TsOtLayout_getGSUBScript(TS_CONST TsOtLayout *l, TsTag *script);

TS_END_HEADER

#endif /* PVOTLAYOUT_H */


