/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: RestoreExt.c $    $Revision: 9 $
  VSS last change:    $Author: Szak $    $Date: 3/17/04 11:26 $    $Modtime: 3/17/04 11:25 $
  
\*****************************************************************************/



/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/
/* project include files */
#include "xtvfs.h"
#include "xtvdisk.h"
#include "internalapi.h"
#include "extent.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XTVFSSTATUS RestoreExt(char* path)
/*!<
  \Description: 
  \Parameters: 
      \- path : in, Extent file name (with path).
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	char*			dot;
	PCFD			pfd;
    PC_FILE *		pfile;
	DROBJ *			pobj;
	LPARTITION		*plpart;
	FINODE			*finode;
    CLUSTERTYPE		cluster, next, start;   
	unsigned long	lbaOffset = 0;
	unsigned long	size;				/* block size */

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: RestoreExt started, path = %s \n",path);
#endif   
	/* Find the dot separate the stream file name and the stream extension */
	dot = strrchr(path, '.'); 
	if(!dot) {
		return XTVFS_E_ARGUMENT;
	}
	/* Change the extension to Stream file extension */
	strcpy(dot + 1, "STR");
	/* Open the extent file */
	stat = ExtentFileOpen(path, WFOF_Truncate, &handle, -1);
	if(stat) {
		return stat;
	}
	/* Open the Stream file in Read-Only mode */
	stat = po_open(path, PO_RDONLY, PS_IREAD, -1, &pfd);
	if(stat) {
		return stat;
	}
	/* Get pointer to file's finode */
    pfile = pc_fd2file(pfd, 0);
	pobj  = pfile->pobj;
	plpart= pobj->plpart;
	finode= pobj->finode;
	/* Get the first cluster number of the Stream file */
    cluster = pc_finode_cluster(plpart,finode); 
	start = next = cluster;
	/* Loop to pass Stream file clusters, one by one until the last one, 
	   and add them to the extent manager */
	do{
		next = pc_clnext(plpart, cluster);
		if((next - cluster) != 1){
			size = (cluster - start +1) ;
			ExtentAdd(handle, lbaOffset, start, size, -1);
			start = next;
		}
		cluster = next;
	}while(next);
	/* Close the Extent file and the Stream file */
	stat = ExtentFileClose(handle);
	po_close(pfd);
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: RestoreExt finished, path = %s, stat= %d \n",path,stat);
#endif   
	return stat;
}

