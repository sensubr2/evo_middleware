/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Header file for a file disk to MS file converter

  ===========================================================================
  VSS file:    $Workfile: FileDiskToMS.h $    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 18/11/2008 17:43 $   
  
\*****************************************************************************/

#ifndef _FILE_DISK_TO_MS_H_
#define _FILE_DISK_TO_MS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvfsapi.h"

#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS ConvertXTVFSFileToMS(char * xtvfsFileName, char * msFileName);
/*
  \Description: This method will read an xtvfs file and write it into an 
				ms windows file. 
  \Parameters: 
		\- xtvfsFilename : The name of the XTVFS file. 
		\- msFileName    :  The name of the MS windows file. 
  \Returns:  XTVFS_SUCCEED if succeeded.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS ConvertMSToXTVFSFile(char * msFileName, char * xtvfsFileName);
/*
  \Description: This method will read an ms windows file and write it into an 
				xtvfs file (simulated disk). 
				\Parameters: 
				\- msFileName    :  The name of the MS windows file. 
		\- xtvfsFilename : The name of the XTVFS file. 
  \Returns:  XTVFS_SUCCEED if succeeded.
\*---------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /*_FILE_DISK_TO_MS_H_*/

