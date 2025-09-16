/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: xpush filter functions

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_None (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row);
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : signup list handle
      \- row : row in db
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_Prioritizer (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row);
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : signup list handle
      \- row : row in db
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_Manrec (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row);
/*!<
  \Description: filter manual reocuring programs
  \Parameters: 
      \- signup_list_handle : signup list handle
      \- row : row in db
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_Push (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row);
/*!<
  \Description: filter push recurring programs
  \Parameters: 
      \- signup_list_handle : signup list handle
      \- row : row in db
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_NonExplicitDel (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row);
/*!<
\Description: filter includes only non explicitly deleted signups
\Parameters: 
	\- signup_list_handle : signup list handle
	\- row : row in db
\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_NonDel (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row);
/*!<
\Description: filter includes only non deleted signups
\Parameters: 
	\- signup_list_handle : signup list handle
	\- row : row in db
\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_FilterActiveSignups (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row);
/*!<
\Description: filter includes only non deleted signups
\Parameters: 
\- signup_list_handle : signup list handle
\- row : row in db
\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XBOOL XPUSHFILTER_FilterDynamic (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row);
/*!<
\Description: filter push recurring programs
\Parameters: 
\- signup_list_handle : signup list handle
\- row : row in db
\Returns: 
\*===========================================================================*/
