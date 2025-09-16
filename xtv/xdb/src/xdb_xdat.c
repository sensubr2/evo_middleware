/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
  \Implementation Details:

\*****************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "xdb_common.h"
#include "xdat.h"
#include "xtvfsapi.h"


/******************************************************************************\
  \Definitions
\******************************************************************************/


/* Maximum length of error string */
#define XDB_DAT_MAX_ERR_STR_LEN 100

/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Variables
\******************************************************************************/

//static XDAT_STATUS	xdat_status = XDAT_STATUS_OK;		// collect summary XDAT status for all DB files

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/
XSTATUS XDB_DBCheck(char *filename);


/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*===========================================================================*/


