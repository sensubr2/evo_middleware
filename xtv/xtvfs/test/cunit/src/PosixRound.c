/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: GCTest.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include <stdio.h>
#include "limits.h"

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define SECTOR_SIZE_LOG	(9)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
unsigned long PosixBytes2Clusters(unsigned long secpalloc, const XI64* bytes, int b_up)
/*!<
  \Description: Convert count of bytes to count of clusters
  \Parameters: 
      \- bytes :	in: count of bytes
      \- b_up :		in: if 1 = roll up, if 0 - roll down
  \Returns: count of clusters
\*---------------------------------------------------------------------------*/
{
	unsigned long clusters;
	long			high;
	XI64		sectors;

	XI64ShiftR(&sectors, bytes, SECTOR_SIZE_LOG);
	XI64GetLong(&sectors, &high, &clusters);

	/* Currently, this function is only used for conversion of number of bytes in FILE to clusters
	 * (not partition size etc)
	 * file size in sectors (i.e. file_size*3008) can exceed 2^32, but usually it won't.
	 * If this assert occurs, need to change clusters to XSECTOR, in order to support >64 bits
	 */
	CU_ASSERT(high == 0);

	if(b_up){
		clusters += secpalloc - 1;
	}
	clusters = clusters / secpalloc;
	return clusters;
}

/*---------------------------------------------------------------------------*/
void PosixClusters2Bytes(unsigned long secpalloc, unsigned long clusters, XI64* bytes)
/*!<
  \Description: Convert count of clusters to count of bytes
  \Parameters: 
      \- clusters : in:	count of clusters
      \- bytes :	out: count of bytes
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	/* If this assert occurs, need to use intermediate XSECTOR variable (xsector = clusters * secpalloc),
	   in order to support > 64 bits
	*/
	CU_ASSERT(((XSECTOR)(clusters) * secpalloc) < ULONG_MAX);

	XI64SetLong(bytes, 0, clusters * secpalloc);
	XI64ShiftL(bytes, bytes, SECTOR_SIZE_LOG);
}

/*---------------------------------------------------------------------------*/
void PosixRound(unsigned long secpalloc, XI64* presult, const XI64* pargument, int b_up)
/*!<
  \Description: round count of bytes to multiple of cluster size
  \Parameters: 
      \- pdr :		in: DDRIVE* of virtual partition
      \- presult :	in: count of bytes
      \- pargument :out: rouded count of bytes 
      \- b_up :		in: if 1 = roll up, if 0 - roll down
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	unsigned long clusters;

	clusters = PosixBytes2Clusters(secpalloc, pargument, b_up);
	PosixClusters2Bytes(secpalloc, clusters, presult);
}

void PosixRoundHole(
			   unsigned long secpalloc, 
			   const XI64*	offset,
			   const XI64*	numbytes,
			   XI64*		roundedOffset,
			   XI64*		roundedNumbytes,
			   XI64*		roundedEnd,
			   int			offsetRoundDirection,
			   int			endRoundDirection
			   )
{
	XI64Add(roundedEnd, offset, numbytes);
	PosixRound(secpalloc, roundedOffset, offset, offsetRoundDirection);	
	PosixRound(secpalloc, roundedEnd, roundedEnd, endRoundDirection);
	XI64Sub(roundedNumbytes, roundedEnd, roundedOffset);
	if(XI64Negative(roundedNumbytes)){
		XI64SetLong(roundedNumbytes, 0, 0);
		*roundedEnd = *roundedOffset;
	}
}

