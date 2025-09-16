/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: XI64 <-> long long translation functions

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


#ifndef _XI64LL_H_
#define _XI64LL_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define loff_t2XI64 LL2XI64
#define XI642loff_t XI642LL
#define off_t2XI64 LL2XI64
#define XI642off_t XI642LL
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
void LL2XI64(XI64* ptarget, long long* porigin);

/*!<
  \Description: Translate from long long to XI64
  \Parameters:
    \- porigin : in
    \- ptarget : out
\*===========================================================================*/

/*===========================================================================*/
void XI642LL(long long* ptarget, XI64* porigin);
/*!<
  \Description: Translate from XI64 to long long 
  \Parameters:
    \- porigin : in
    \- ptarget : out
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

#endif  /* _XI64LL_H_ */
