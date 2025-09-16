/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: the manual recording file

  ===========================================================================
  VSS file:    $Workfile: MANREC.h $    $Revision: 5 $
  VSS last change:    $Author: Mfriedma $    $Date: 9/01/04 11:26a $    $Modtime: 8/31/04 11:14a $
  
\*****************************************************************************/


#ifndef _MANREC_H_
#define _MANREC_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xpush_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MANREC_REOCCUR_SIZE 4

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PKGFUNC XSTATUS MANREC_Init (_in_ XCATHANDLE cat_handle);
/*!<
  \Description: manual recording initlization
  \Parameters: 
      \- cat_handle : catalog handle
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS MANREC_Add (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : db view
      \- signup_handle : the new entry for signup
      \- crid : the crid of signup
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS MANREC_Resolve (void);
/*!<
  \Description: to be called by timer-resolve all manual record crids
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XSTATUS MANREC_SetManrec (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								 _in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: set signup as manrec
  \Parameters: 
      \- signup_list_handle : db view
      \- signup_handle : signup handle
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS MANREC_IsManrec (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								 _in_ XSIGNUP_HANDLE signup_handle,
								 _out_ XBOOL *pIsManrec);
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : db view
      \- signup_handle : signup handle
      \- pIsManrec : is manual recroding signup
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS MANREC_RebookManRec (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								 _in_ XSIGNUP_HANDLE signup_handle,
								 _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
/*!<
  \Description: I am about to delete a recurring manual booking to make space in the todo list.
       Update the signup DB to make sure that this event will be rebooked.
  \Parameters: 
      \- signup_list_handle
      \- signup_handle
      \- cat_handle
	  \- proghandle
  \Returns: 
\*===========================================================================*/

#endif  /* _MANREC_H_ */




