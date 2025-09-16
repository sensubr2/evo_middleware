/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: ctlg_xdat.h $    $Revision: 1 $
  VSS last change:    $Author:ydamari $    $Date: 14/08/07 10:55p $    $Modtime: 29/1/07 10:55p $

\*****************************************************************************/


#ifndef _CTLG_XDAT_
#define _CTLG_XDAT_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "xdat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS XCATALOG_EventsStatus(void);
/* TODO: comments */
PUBFUNC XSTATUS XCATALOG_LegalProgramID(_out_ XDAT_STATUS * xdat_stat, _out_ XULONG *data);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks that the program ID is legal
       @param[out] xdat_stat     status of test .
       @param[out] data              private data
       @return #XSTATUS_OK             Upon successful completion.
       @return Other #XSTATUS value if an error occurred.
 */
PUBFUNC XSTATUS XCATALOG_DuplicateEntryCheck(_out_ XDAT_STATUS * xdat_stat, _out_ XULONG *data);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Check that there are no duplicate entries in the database file
       @param[out] xdat_stat     status of test .
       @param[out] data              private data
       @return #XSTATUS_OK             Upon successful completion.
       @return Other #XSTATUS value if an error occurred.
 */
PUBFUNC XSTATUS XCATALOG_ConsistentValues(_out_ XDAT_STATUS * xdat_stat, _out_ XULONG *data);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Check that the actual value in the specified field does not conflict with values in any other field in the same record 
       @param[out] xdat_stat     status of test .
       @param[out] data              private data
       @return #XSTATUS_OK             Upon successful completion.
       @return Other #XSTATUS value if an error occurred.
 */
//PUBFUNC XSTATUS XCATALOG_CorrespondingEntry(_out_ XDAT_STATUS * xdat_stat, _out_ XULONG *data);


#endif /* _CTLG_XDAT_ */
