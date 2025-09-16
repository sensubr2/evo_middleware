/*******************************************************************************
 *
 * iXTV.h -- iXTV definitions include file
 *
 * This file contains general definitions for iXTV.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 20-11-01 19:15 $
 *					 $Revision: 2 $
 *
 ******************************************************************************/

#ifndef _INC_IXTV_H
#define _INC_IXTV_H

#include "xtvtypes.h"	/* standard XTV type definitions */


/******************** TYPE DEFINITIONS ****************************************/

/*
  Define a type for a "contentId", which is specified by MPEG as a 7-bit value.
 */
typedef XCHAR IXTV_CONTENT_ID;

/*
  Define a type for an "NPT_Reference", which is specified by MPEG as a 33-bit
  signed integer.
 */
typedef XI64 IXTV_NPT_REF;

/*
  Define a type for an "STC_Reference", which is specified by MPEG as a 33-bit
  unsigned integer.
 */
typedef XI64 IXTV_STC_REF;

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

#endif  /* _INC_IXTV_H */
