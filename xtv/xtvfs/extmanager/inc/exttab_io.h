/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $Workfile: ExtTab_IO.h $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 11/23/03 17:12 $    $Modtime: 11/19/03 16:32 $
  
\*****************************************************************************/
#ifndef _EXTTAB_IO_H_
#define _EXTTAB_IO_H_
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
int IsDiskDifferentEnd(int ppartno);
/*!<
  \Description: 
  \Parameters: 
    \-ppartno  : in, physical partition number
  \Returns: 1, if physical partition's disk is of different ediannes, otherwise 0
\*---------------------------------------------------------------------------*/
int CheckDiskDifferentEnd(int ppartno);
/*!<
  \Description: enumerate extent files, check if it's in STB endiannes
  \Parameters: 
    \-ppartno  : in, physical partition number
  \Returns: 1 - determined extent table representation endiannes on physical partition's disk, 0 - not  
\*---------------------------------------------------------------------------*/
void SetDiskDifferentEnd(int ppartno,int bdifferent);
/*!<
  \Description: Set extent table representation endiannes on physical partition's disk.
  \Parameters: 
    \-ppartno    : in, physical partition number
    \-bdifferent : in, 0 - the same as STB, 1 - different
  \Returns: 
\*---------------------------------------------------------------------------*/

#endif  /* _EXTTAB_IO_H_ */
