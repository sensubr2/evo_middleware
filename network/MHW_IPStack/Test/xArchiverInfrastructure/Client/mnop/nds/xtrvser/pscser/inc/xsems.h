/*****************************************************************************\
  Copyright (C) 2003  : NDS  Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: xsems-handling sems and messages

    CODE STANDARDS - for developer to do:
    1. Fill in function headers
    2. Translate comments to understandable English

  ===========================================================================
  VSS file:    $Workfile: XSEMS.h $    $Revision: 12 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:34p $

\*****************************************************************************/

#ifndef _XSEMS_H_
#define _XSEMS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_SEMS_SIZE 50 /* the maximum amount of entires we can put in SEMS */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Init (void);
/*!<
  \Description: Initilize XSEMS
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Run (void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Term (void);
/*!<
  \Description: Terminate XSEMS
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Add (
            _in_ XCATHANDLE     cat_handle ,
            _in_ XPROGHANDLE prog_handle );
/*!<
  \Description: Add event to SEMS (if event exists, delete and re-enter)
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Delete (
            _in_ XCATHANDLE     cat_handle ,
            _in_ XPROGHANDLE prog_handle );
/*!<
  \Description: Delete Event from SEMS
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Update (void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_ReceiveMessage (
            _in_  XMSG  *msg ,
            _out_ XBOOL *pIsUsed);
/*!<
  \Description: Receive SEMS message
  \Parameters:
      \- msg :
      \- pIsUsed :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_DeleteDissappearIfCatalogFull (void);
/*!<
  \Description: Delete dissappear if catalog is full
  \Parameters:
  \Returns:
\*===========================================================================*/

#endif /* #ifndef _XSEMS_H_ */
