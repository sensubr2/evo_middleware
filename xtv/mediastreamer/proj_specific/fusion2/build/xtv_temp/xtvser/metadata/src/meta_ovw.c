/******************************************************************************
 *
 * meta_ovw.c -- Old Verifier Wrapper for Metadata Indexer
 *
 * This file contains Verifier functions that are required by the Metadata
 * Indexer, but are not provided by older versions of the Verifier.  The
 * functions are defined in Ca_meta.h.
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 16-06-04 9:56 $
 *					 $Revision: 1 $
 *
 ******************************************************************************/


#include <stddef.h>
#include "ndstypes.h"
#include "ca_meta.h"


/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * METACA_ControlFunction -- perform Control Function
 *
 * This function is called by the Metadata to perform some CA-related control
 * function.  The function is specified by a parameter, with additional
 * parameters in a block with a standardized format.
 *
 * This function is not yet implemented.
 *
 * INPUTS
 *		context_handle		Verifier Context on which to perform the function
 *		request_type		function to be performed
 *		request_params		-> function parameter block
 *
 * OUTPUTS
 *		returns			CAMETA_OK if the function has been performed,
 *						failure status if not
 *
 ******************************************************************************/

int METACA_ControlFunction	(NDS_ULONG							context_handle,
							 NDS_ULONG							request_type,
							 const CAMETA_REQUEST_PARAMS	   *request_params)
{

	return(CAMETA_UNRECOG_REQ_TYPE);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************** TEST FUNCTIONS ******************************************/
