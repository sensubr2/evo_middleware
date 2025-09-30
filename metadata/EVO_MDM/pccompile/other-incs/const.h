/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

===========================================================================
  VSS file:    $Workfile: const.h $    $Revision: 7 $
  VSS last change:    $Author: Dkharito $    $Date: 12/22/03 9:34p $    $Modtime: 12/22/03 9:30p $
  
\*****************************************************************************/

#ifndef _CONST_H_
#define _CONST_H_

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
const XDATA* XDATA_MakeConst (_in_ XDATA* pXdata_param);
/*!<
  \Description: 
  \Parameters: 
      \- xdata_param : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
const XCDATA* XCDATA_MakeConst (_in_ XCDATA* pXcdata_param);
/*!<
  \Description: 
  \Parameters: 
      \- xcdata_param : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
const XLOCATOR* XLOCATOR_MakeConst (_in_ XLOCATOR* pXlocator_param);
/*!<
  \Description: 
  \Parameters: 
      \- pXlocator_param : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
const XLOCATOR_EVENT* XLOCATOR_EVENT_MakeConst (_in_ XLOCATOR_EVENT* pXlocator_param);
/*!<
  \Description: 
  \Parameters: 
      \- pXlocator_param : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
const char* XCHAR_MakeConst (_in_ XCHAR* pXchar_param);
/*!<
  \Description: 
  \Parameters: 
      \- pXchar_param : 
  \Returns: 
\*===========================================================================*/

#endif /* _CONST_H_ */
