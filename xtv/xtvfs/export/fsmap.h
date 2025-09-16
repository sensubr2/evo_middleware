/*****************************************************************************\
  Copyright (C) 2000  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================

  \Filename: fsmap.h
  \Purpose : Exported function prototypes for file system wrapper

  ===========================================================================
  VSS file:    $Workfile: XTVMAAPI.h $    $Revision: 13 $
  VSS last change:    $Author: Obeneliy $    $Date: 31/08/04 9:59a $    $Modtime: 31/08/04 9:59a $
  
\*****************************************************************************/


#ifndef _FSMAP_H_
#define _FSMAP_H_

/****************************************************************/
/*                 EXPORTED FUNCTIONS                           */
/****************************************************************/
extern int InitialiseFsMap(int file_id);
extern int ert_fs_map_init(char* pathname);
extern int FnodeToName(ot_fnode fnode, char *path);

#endif
