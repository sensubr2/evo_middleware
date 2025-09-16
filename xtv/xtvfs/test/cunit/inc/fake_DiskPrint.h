/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Handles printing of debug messages to disk.
  Currently handles printing to memory also, since it uses the same memory buffers.

  ===========================================================================
  VSS file:    $Workfile: DiskPrint.h $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 1/05/04 12:35 $    $Modtime: 12/23/03 10:36 $
  
\*****************************************************************************/

#ifndef _DISKPRINT_H_
#define _DISKPRINT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XDEBUG_STATUS DISKPRINT_Init(void);
/*!<
  \Description: init module
  \Parameters: 
      \- void : 
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS DISKPRINT_Shut(void);
/*!<
  \Description: shut module
  \Parameters: 
      \- void : 
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS DISKPRINT_SetOutputDisk(char * diskName);
/*!<
  \Description: set the debug messages output disk (or NONE if no disk output is required)
  \Parameters: 
      \- diskName : disk name 
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS DISKPRINT_OutputMsg(char * msg);
/*!<
  \Description: print a message to the current output disk, or to memory buffer
  \Parameters: 
      \- msg : message text
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS DISKPRINT_DumpMemory(void);
/*!<
  \Description: Dump the current messages in memory buffer to the current output streams - e.g. after a box crash
  \Parameters: 
      \- void : 
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/


#ifdef __cplusplus
}
#endif

#endif /*_DISKPRINT_H_*/
