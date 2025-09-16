/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $Workfile: OfsSync.h $    $Revision: 2 $
  VSS last change:    $Author: Szak $    $Date: 12/01/03 9:00 $    $Modtime: 12/01/03 8:35 $
  
\*****************************************************************************/
#ifndef _OFSSYNC_H_
#define _OFSSYNC_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int OtvFsCheck(void);
int FsOtvCheck(void);
void OtvFsDump(void);
int OfsSync( void );


#endif  /* _OFSSYNC_H_ */
