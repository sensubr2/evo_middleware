/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: xpush sort functions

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
PKGFUNC int XPUSHSORT_Priority (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row1, XUSHORT row2);
/*!<
  \Description: sort by signup by priority
  \Parameters: 
      \- signup_list_handle : signup list handle
      \- row1 : row in db
      \- row2 : row in db
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC int XPUSHSORT_ExpirationTime (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row1, XUSHORT row2);
/*!<
  \Description: sort by expiration date
  \Parameters: 
      \- signup_list_handle : signup list handle
      \- row1 : row in db
      \- row2 : row in db
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC int XPUSHSORT_Name(XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row1, XUSHORT row2);
/*!<
  \Description: sort by short name
  \Parameters: 
      \- signup_list_handle : signup list handle
      \- row1 : row in db
      \- row2 : row in db
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
/* [SY@NDS, 29/06/05] Added for SkyLA */
PKGFUNC int XPUSHSORT_BookingTime  (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row1, XUSHORT row2);
/*!<
\Description: sort by booking time
\Parameters: 
\- signup_list_handle : signup list handle
\- row1 : row in db
\- row2 : row in db
\Returns: 
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC int XPUSHSORT_BookingTime_Reverse  (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row1, XUSHORT row2);
/*!<
\Description: sort by booking time in reverse (Decending Order : Recently Booked series@Top)
\Parameters: 
\- signup_list_handle : signup list handle
\- row1 : row in db
\- row2 : row in db
\Returns: 
\*===========================================================================*/

