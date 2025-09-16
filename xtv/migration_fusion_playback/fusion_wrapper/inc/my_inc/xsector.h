/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTVFS XSECTOR type

  ===========================================================================
  VSS file:    $Workfile: xsector.h $    $Revision: 20 $
  VSS last change:    $Author: nditur $    $Date: 28/05/13 15:09 $    $Modtime: 28/05/13 15:07 $

\*****************************************************************************/

#ifndef XSECTOR_H
#define XSECTOR_H

/**********************************************\
DEFINITIONS
\**********************************************/
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB /* CDI, fusion & NWNP */	
	typedef unsigned long long		XSECTOR;
	/*	1/2014
	The following defines are used to set the size of the data portion of XTVFS relative to the size of the whole XTVFS partition.
	Initially data portion size was 2 % of total partition size.
	However, for drive > 1 TiB the data portion size was decreased to 0.54% of total partition size.
	When considering disk drives bigger than 2 TB, the maximum supported size is 413 TB.
	However, 0.54% of 413 TB is 2.2 TB. For simplicity, we would like to keep data portion < 2 TB.
	Thus the size of data portion will decrease to 0.27% for size of 4 TB, resulting with size similar to 2 TB drives.
	Since there are drives size of 3 TB, the value of 0.36% will be used for such drive, to make the data portion size the same like 2 TB and 4 TB.
	This will prevent decrease of data portion when disk is bigger.
	The threshold values for 3 or 4 TB drives will be 3 or 4 TB decimal, since disk drive manufacturers, specify disk size using decimal representation.
	In addition 64 GB (defined by OTHER_GiB) will be deducted since the partition size is used for calculations.
	However, in some projects there are few GBs allocated for ext2/3 partition, so partition size will be smaller from the disk size.
	In order to be on the safe side we will deduct 64 GB from the disk size thrushold since it is compared to partition size. 
	Disk size jump from 2 TB to 3 TB anyway, so 64 Gb is OK.
	To summarize, 
	2 TiB < disk size < 3 TB  data portion is 0.54 %
	3 TB < disk size < 4 TB   data portion is 0.36 %
	4 TiB < disk size         data portion is 0.27 %
	*/
    #define OTHER_GiB (1ULL << 36) 
		
	#define DISK_2TiB    (4294967296ULL) /* 2Tib */
	#define PART_3TB     ((3000000000000ULL - OTHER_GiB) >>9) /*  3TB - to be compared to partition size (in sectors). 
																										  Disk manufacturers use decimal representation for disk size. 
																										  XTVFS partition is almost disk size (except OTHER_GiB GB left for ext2) (correct for 1/2014) */
	#define DISK_4TB     ((4000000000000ULL - OTHER_GiB) >>9) /* 4TB - to be compared to partition size (in sectors). 
																										 Disk manufacturers use decimal representation for disk size. 
																										 XTVFS partition is almost disk size (except OTHER_GiB GB left for ext2) (correct for 1/2014)*/
	#define XSECTOR_FORMAT_STRING "%llu"
#else									/* HDI */
/* three below defines should be used only in code that run on big > 2TR disks 
	to avoid compiler warnings for small disks we'll use zero as their value */

	#define DISK_2TiB	 (0) 
	#define PART_3TB	 (0) 		
	#define DISK_4TB	 (0)

	typedef unsigned long			XSECTOR;
#define XSECTOR_FORMAT_STRING "%lu"
#endif /*XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB*/

#endif /* XSECTOR_H */
	
