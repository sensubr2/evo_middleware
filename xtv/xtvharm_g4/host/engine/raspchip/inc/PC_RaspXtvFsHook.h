/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  	This file is the PC_RaspXtvFsHook header for special hooked xtvfs function.

 	Created by Shlomi Waksman Dec 2003
  ===========================================================================
  VSS file:    $Workfile: PC_RaspXtvFsHook.h $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:29p $    $Modtime: 2/08/05 11:21a $

\*****************************************************************************/
#ifndef _PC_RASP_XTVFS_HOOK_H_
#define _PC_RASP_XTVFS_HOOK_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */


/*****************************************************************************\
  \Public function prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PC_RaspXtvFsHook_setFileNames(char *MPEGFilePath, char *F2PFilePath, char *EventsFilePath, char *PayloadsFilePath, char *ECMPayloadsFilePath);
/*!<
  \Description: 
  \Parameters: 
      \- MPEGFilePath : 
      \- F2PFilePath : 
      \- EventsFilePath : 
      \- PayloadsFilePath : 
	  \- ECMPayloadsFilePath
  \Returns: 
\*---------------------------------------------------------------------------*/


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif  /* _PC_RASP_XTVFS_HOOK_H_ */

