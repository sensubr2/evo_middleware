/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details:  partition table calculations

  ===========================================================================
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#else 
#include <linux/string.h>
#endif
/* project include files */
#include "xtvdisk.h"
#include "xtvfsutil.h"
#include "xtvfs_xdebug.h"
XDEBUG_DEFINE_FILE("partition_calc.c",XFS)
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAXIMAL_OLD_FORMAT_DISK_SIZE 450*1024*1024*1024
/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;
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

/*---------------------------------------------------------------------------*/
#ifdef ENABLE_LP64_SUPPORT
void PartitionCalculate(dword	start, XULONG s_cyl, int s_head, int sec, dword partitionSize,
						int secPtrack, int headsCount, int isInvisible, PTABLE_ENTRY *part_ent)
#else
/*---------------------------------------------------------------------------*/
void PartitionCalculate(XULONG	start, XULONG s_cyl, int s_head, int sec, XULONG partitionSize,
						int secPtrack, int headsCount, int isInvisible, PTABLE_ENTRY *part_ent)
#endif
/*!<
  \Description: Calculates partition table 
  \Parameters: 
      \- start			: In: Partition offset from the beginning of the disk
      \- s_cyl			: In: Start cylinder
      \- s_head			: In: Start head
      \- sec			: In:	Start sector	
      \- partitionSize	: In: partition Size
      \- secPtrack		: In: Sectors per track
      \- headsCount		: In: heads Count
      \- isInvisible	: in:  1, if the partition should be invisible when mounted under Windows
      \- part_ent		: Out : The partition table entry. 
\*---------------------------------------------------------------------------*/
{
	XULONG   tmp, cyl,end;
	word utemp, utemp2;
	int		head; 
	/* Set the start partition variables*/

	if (start > (unsigned long) (1023 * ((unsigned long) headsCount) * ((unsigned long)secPtrack)) ) {
		s_cyl = 1023 ; 
		s_head = 254 ; 
		sec = 63 ; 
	}

	part_ent->s_head = (byte)s_head;
	utemp = (word)((s_cyl & 0xff) << 8);   /* Low 8 bit to hi bite */
	utemp2 = (word)((s_cyl >> 2) & 0xc0);  /* Hi 2 bits to bits 6 + 7 */
	utemp |= utemp2;
	utemp |= sec;
	fr_WORD((byte *)&(part_ent->s_cyl), utemp);

	fr_DWORD((byte*)&part_ent->r_sec, start);

	/* Set the end partition variables*/

	end = sec + partitionSize - 1;

	if (end >= (unsigned long) (1023 * ((unsigned long) headsCount) * ((unsigned long)secPtrack))) {
		head = 254 ; 
		cyl = 1023 ; 
		sec = 63 ; 
	} else {
		/* calculate partitition end */
	tmp = end/secPtrack;			/* tracks count */
	sec = (word)(1 + end - tmp * secPtrack);
	end = tmp + s_head;
	tmp = end/headsCount;			/* cyls count */
	head = (byte)(end - tmp * headsCount);
	cyl = s_cyl + tmp;
	}

	utemp = (word)((cyl & 0xff) << 8);   /* Low 8 bit to hi bite */
	utemp2 = (word)((cyl >> 2) & 0xc0);  /* Hi 2 bits to bits 6 + 7 */
	utemp |= utemp2;
	utemp |= sec;

	fr_WORD((byte *)&(part_ent->e_cyl), utemp);
	part_ent->e_head = (byte)head;

	/* Set the rest of the variables */
	fr_DWORD((byte*)&part_ent->p_size,partitionSize);

	checkUpdatePartitionType(part_ent, isInvisible);
	
	part_ent->boot	= 0;
}



