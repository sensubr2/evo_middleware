/*****************************************************************************
 *
 *  tsempty_dc.c - Stub device context
 *
 *  Copyright (C) 2004, 2006 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential
 *
 ****************************************************************************/

/* Nothing but a placeholder for those systems that don't have another DC.
 * This stub file allows the makefile to show by example how to handle 
 * device context files. This file isn't otherwise needed.
 *
 * The stub below suppresses the warning: ISO C forbids an empty source file.
 */

#include "tsdc.h"

TsDC *
TsStubDC_new()
{
    return(NULL);
}
