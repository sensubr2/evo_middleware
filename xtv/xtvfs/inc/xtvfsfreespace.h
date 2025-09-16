/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================

  Project:		XTV
  Module:		XTVFS
  File:			XtvfsFreeSpace.h
  Author:		Ofer Ben-Eliyahu

  Description:  APIs to deal with disk space that expected to be freed by the deletion task.

  ===========================================================================
  VSS file:    $Workfile: XtvfsFreeSpace.h $    $Revision: 3 $
  VSS last change:    $Author: Obeneliy $    $Date: 1/04/04 15:00 $    $Modtime: 1/04/04 12:39 $
  
\*****************************************************************************/

#ifndef H_XTVFSFREESPACE
#define H_XTVFSFREESPACE

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
void AddExpectedSpace (int ppartno,XI64 *xSize);
/*!<
  \Description: Add the stream file size or cut part size (in clusters, rounded up) to the expected 
                 additional disk free space (which will become to real disk free space after
				 the deletion task will free it).
  \Parameters:  
    \- ppartno : in, physical partition number
	\- xSize   : in, Pointer to the size of the stream file or cut part (in bytes).
  \Returns: None.
\*===========================================================================*/
void ReduceExpectedSpace (int ppartno,unsigned long clustersCount);
/*!<
  \Description: Reduce the number of expected additional disk free space by the specified 
                 value. 
  \Parameters:  
    \- ppartno       : in, physical partition number
	\- clustersCount : in, Number of clusters that were freed by the deletion task, and needs to be 
	                        reduced from the expected additional disk free space.
  \Returns: None.
\*===========================================================================*/
unsigned long GetExpectedSpace (int ppartno,unsigned long totalClusters, unsigned long freeClusters);
/*!<
  \Description: Gets the number of expected additional disk free space.
                If the sum of the expected additional disk free space and the free clusters is
				 bigger than the total clusters, print an error message and update the expected
				 additional disk free space.
				 If totalClusters == 0 - just returns the expected additional clusters
				  w/o checking the values.
  \Parameters:
        \-ppartno         : in, physical partition number
		\- totalClusters : in, Total clusters in the partition.
		                       If 0 - no values check is done.
		\- freeClusters  : in, Total number of free clusters in the partition.
  \Returns: Number of expected additional disk free space (in clusters).
\*===========================================================================*/

#endif  /* H_XTVFSFREESPACE */









