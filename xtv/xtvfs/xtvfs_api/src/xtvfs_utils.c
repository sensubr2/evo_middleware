/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: XTVFS API implementation.

  	Project:		XTV
	Module:			XTVFS
    File:       xtvfs_utils.c
    Author:     ALamdan, Semion Zak, Ofer Ben-Eliyahu
 
  Description:  XTVFS Utils API.

  ===========================================================================
  VSS file:    $Workfile: xtvfs_utils.c $    $Revision: 1 $
  VSS last change:    $Author: Obeneliy $    $Date: 21/10/03 14:25 $    $Modtime: 21/10/03 11:29 $
  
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
#include "xtvdisk.h"
#include "xtvfsutil.h" 
#include "xtvfs_xdebug.h"
#include "inout.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_utils.c",XFS)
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
void XtvFsUnInit(void);
int valid_sfn(char *filename);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetContextError(int context)
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(XTVFS_GetContextError); 
	XDEBUG_APIENTER_1(0u,"context=%d", context); 
	/* If XTVFS is not initialized yet, exit with error */
	XERR_CHECK_RAISE(XtvFsInitialised(), status, XTVFS_E_INIT); 
    /* Return the context last error */
	status = (XTVFSSTATUS)XTVFS_ERR(GetContextUser(context)->rtfs_errno); 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x", status); 
	return status ; 
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_GetLastError(void)
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(XTVFS_GetLastError); 
	XDEBUG_APIENTER_0(0u,""); 
	/* If XTVFS is not initialized yet, exit with error */
	if(!XtvFsInitialised()) {
		set_errno(XTVFS_E_INIT);
		XERR_RAISE(status,XTVFS_E_INIT);
	}
    /* Return the last error */
	status = (XTVFSSTATUS)XTVFS_ERR(get_system_user()->rtfs_errno);
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x", status); 
	return status ; 
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_OpenContext(int *context)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_OpenContext); 
	XDEBUG_APIENTER_1(0u,"context=%p", context); 
	*context = GetNewContext();
	status = XTVFS_SUCCEED; 
	XDEBUG_APIEXIT_2(0u,"*context=%d, status=0x%x",*context, status);
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_CloseContext(int context)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_CloseContext); 
	XDEBUG_APIENTER_1(0u,"context=%d", context); 
	FreeContext(context);
	status = XTVFS_SUCCEED; 
	XDEBUG_APIEXIT_1(0u,"status=0x%x", status);
	return status;
}

/*===========================================================================*/
int valid_sfn(char *filename)
/*!<
  \Description: Checks the validation of a file name (short name).
   1. Extract only the file name (without the path).
   2. Check validity (8.3 structure, legal characters only etc).
  \Parameters:  
      \- filename : in, Short file name (with extension). 
  \Returns: 1 if ok, 0 if error
\*---------------------------------------------------------------------------*/
{
	char* pname = strrchr(filename, '\\');
	if(pname) {
		pname++;
		if(*pname == 0) {
			return 1;
		}
	} else {
		pname=filename;
	}
	/* Check the validity of the name */
	return pc_valid_sfn(pname);
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_GetParClusterSize(XULONG* pDataClusterSize, XULONG* pStreamClusterSize)
/*!<
  \Description: returns partitions' cluster size
  \Parameters:  
  \- pDataClusterSize   : out, data partition cluster size
  \- pStreamClusterSize : out, stream partition cluster size
  \Returns: XTVFS_SUCCEED if ok, else if error
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetParClusterSize) /* automatically added */ 
	LPARTITION      *plpart;
	/*Temporarily, until the issue of the prototype will be decided*/
    int             ppartno = 0;

	/* If XTVFS is not initialized yet, exit with error */
	if(!XtvFsInitialised()) {
		set_errno(XTVFS_E_INIT);
		return XTVFS_E_INIT;
	}

	/* Check function parameters */
	if ( !pDataClusterSize || !pStreamClusterSize ) {
		XDEBUG_ERROR_2(0u,"OB@NDS : XTVFS_GetParClusterSize : wrong parameters, pDataClusterSize = %lu or pStreamClusterSize = %lu !!!!!",
					 (XULONG)pDataClusterSize, (XULONG)pStreamClusterSize);
		return XTVFS_E_ARGUMENT;
	}

	/* Data partition */
	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
	if (!plpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::XTVFS_GetParClusterSize : ppartno( = %d), no logical data partition  !!!!!",ppartno);
		return XTVFS_ERROR; 
	}
	*pDataClusterSize = plpart->bytespcluster;

	/* Stream partition */
	plpart = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	if ( ! plpart ) {
		XDEBUG_ERROR_1(0u,"OB@NDS : XTVFS_GetParClusterSize : ppartno( = %d), no logical stream partition  !!!!!",ppartno);
		return XTVFS_ERROR; 
	}
	*pStreamClusterSize = plpart->bytespcluster;
  
	return XTVFS_SUCCEED;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_RequiredAlignment(XULONG* pReqAlign, XULONG* pSectorSize)
/*!<
  \Description: Call XTVFS_DiskRequiredAlignment with disk 0.
                This function is left for backward compatibility.
  \Parameters:  
  \- pReqAlign   : out, required alignment - bit mask.
  \- pSectorSize : out, sector size.
  \Returns: XTVFS_SUCCEED if ok.
  \*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(XTVFS_RequiredAlignment);
	XDEBUG_APIENTER_2(0u,"pReqAlign=%p,pSectorSize=%p", pReqAlign, pSectorSize); 

	/*Backward cmpitabilty.Ask for disk 0 info */
	status = XTVFS_DiskRequiredAlignment(0,pReqAlign,pSectorSize);
	XDEBUG_APIEXIT_2(0u,"*pReqAlign=%lu, *pSectorSize=%lu", *pReqAlign, *pSectorSize); 
	return status; 
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_GetPpartRequiredAlignment(char *PpartPath,XULONG* pReqAlign, XULONG* pSectorSize)
/*!<
  \Description: returns bit mask of required alignment for file
  for 512 byte align the mask will be 0x1ff
  if (mask & buffer_address) != 0x0000000 then the buffer is not aligned properly
  to align an addres: a_buff = ((XULONG)buff + mask) & ~mask

  if pReqAlign and/or pSectorSize are NULL, this argument is ignored.
  NOTE: When initializing the system, we need an aligned buffer to read 
  the 1st block from the disk (the block that contains the driver data)
  therefore, the defualt value BUFFER_ALIGNMENT will be used at least once!
  \Parameters:  
  \- PpartPath   : in,  physical partition name
  \- pReqAlign   : out, required alignment - bit mask.
  \- pSectorSize : out, sector size.
  \Returns: XTVFS_SUCCEED if ok.
  \*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS	 status = XTVFS_ERROR; 
	LPARTITION   *plpart;
	XULONG		 temp_reqAlign; 
    int          ppartno;
	int          diskno;
	XDEBUG_DEFINE_FUNC(XTVFS_GetPpartRequiredAlignment); 
	XDEBUG_APIENTER_3(0u,"PpartPath=%s,pReqAlign=%p,pSectorSize=%p",PpartPath,pReqAlign,pSectorSize); 

	/* Check function parameters */
	XERR_CHECK_RAISE(((NULL != pReqAlign)||(NULL != pSectorSize)),status ,XTVFS_E_ARGUMENT);
	if (!pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT)){
		XERR_RAISE(status, XTVFS_E_ARGUMENT);
	}
	/*Get disk number of given ppart*/
    diskno = PPARTNO_TO_DISKNO(ppartno);
	/* Calculate bit mask */
	if ( pReqAlign ) {
		temp_reqAlign = XTVFS_GetRequiredAlignment(diskno) ; 
		XERR_CHECK_RAISE(0 != temp_reqAlign, status, XTVFS_ERROR); 
		*pReqAlign = temp_reqAlign - 1; 
	}

	if ( pSectorSize ) {
		/* Get logical Data partition */
		plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
		XERR_CHECK_RAISE((NULL != plpart), status, XTVFS_ERROR);	
		*pSectorSize = GET_LPART_BYTESPSECTOR(plpart);
	}
	status = XTVFS_SUCCEED ;
XDEBUG_EXIT_POINT
    if (pReqAlign != NULL && pSectorSize != NULL)
    {
	    XDEBUG_APIEXIT_3(0u,"status=0x%x,*pReqAlign=%lu,*pSectorSize=%lu",status,*pReqAlign,*pSectorSize);
    } else if (pSectorSize != NULL)
    {
	    XDEBUG_APIEXIT_2(0u,"status=0x%x,*pSectorSize=%lu",status,*pSectorSize);
    }
    else if (pReqAlign != NULL)
    {
	    XDEBUG_APIEXIT_2(0u,"status=0x%x,*pReqAlign=%lu",status,*pReqAlign);
    }
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_DiskRequiredAlignment(int diskno,XULONG* pReqAlign, XULONG* pSectorSize)
/*!<
  \Description: returns bit mask of required alignment for file
  for 512 byte align the mask will be 0x1ff
  if (mask & buffer_address) != 0x0000000 then the buffer is not aligned properly
  to align an addres: a_buff = ((XULONG)buff + mask) & ~mask

  if pReqAlign and/or pSectorSize are NULL, this argument is ignored.
  NOTE: When initializing the system, we need an aligned buffer to read 
  the 1st block from the disk (the block that contains the driver data)
  therefore, the defualt value BUFFER_ALIGNMENT will be used at least once!
  \Parameters:  
  \- diskno      : in, disk number
  \- pReqAlign   : out, required alignment - bit mask.
  \- pSectorSize : out, sector size.
  \Returns: XTVFS_SUCCEED if ok.
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTVFS_DiskRequiredAlignment) /* automatically added */ 
	XDRIVE *pdisk = 0;

	/* Check function parameters */
	if ( !pReqAlign && !pSectorSize ) {
		XDEBUG_ERROR_2(0u,"XTVFS::XTVFS_DiskRequiredAlignment , wrong parameters, pReqAlign = %lu and pSectorSize = %lu !!!!!",
					 (XULONG)pReqAlign, (XULONG)pSectorSize);
		return XTVFS_E_ARGUMENT;
	}
	/* Calculate bit mask */
	if ( pReqAlign ) {
		if ( !XTVFS_GetRequiredAlignment(diskno) ) {
			XDEBUG_ERROR_1(0u,"XTVFS::XTVFS_DiskRequiredAlignment ,diskno = %d, XTVFS_GetRequiredAlignment() is not available !!!!!",diskno);
			return XTVFS_ERROR; 
		}
		*pReqAlign = XTVFS_GetRequiredAlignment(diskno) - 1; 
	}

	if (pSectorSize ) {
		/* Get pointer to disk structure */
		pdisk = pc_dskno2disk(diskno,TRUE);
		if (!pdisk ) {
			XDEBUG_ERROR_1(0u,"XTVFS::XTVFS_DiskRequiredAlignment Wrong disk number, diskno = %d  !!!!!",diskno);
			return XTVFS_ERROR; 
		}

		*pSectorSize = pdisk->bytspsector;
	}
    
	return XTVFS_SUCCEED;

}

/*---------------------------------------------------------------------------*/
int IsFileExtent(DROBJ* pobj)
/*!<
  \Description: checks file name extension for extent file
  \Parameters: 
      \- pobj : in : file to check
  \Returns: 1, if file is extent file
  0 - otherwice
\*---------------------------------------------------------------------------*/
{
	char* ext = pobj->finode->fext;
	return !(strncmp(ext, "EXT",3) && strncmp(ext, "EXN",3) && strncmp(ext, "EXC",3));
}

/*---------------------------------------------------------------------------*/
int IsFileHidden(DROBJ* pobj)
/*!<
  \Description: checks if the file is hidden  
  \Parameters: 
      \- pobj : in : file to check
  \Returns: 1, if file is hidden
  0 - otherwice
\*---------------------------------------------------------------------------*/
{
	return !!(pobj->finode->fattribute & AHIDDEN);
}

/*---------------------------------------------------------------------------*/
unsigned long Bytes2Clusters(LPARTITION* plpart, const XI64* bytes, int b_up)
/*!<
  \Description: Convert count of bytes to count of clusters
  \Parameters: 
      \- plpart :	in: LPARTITION* of virtual partition
      \- bytes  :	in: count of bytes
      \- b_up   :	in: if 1 = roll up, if 0 - roll down
  \Returns: count of clusters
\*---------------------------------------------------------------------------*/
{
	XI64			upbytes;
	XSECTOR			sectors;
	unsigned long 	clusters;

	if(b_up){
		XI64SetLong(&upbytes, 0, 1);
		XI64Sub(&upbytes, &plpart->xbytespcluster, &upbytes);
		XI64Add(&upbytes, &upbytes, bytes);
	} else {
		upbytes = *bytes;
	}
	/*divide by num of bytes (512)*/
	XI64ShiftR(&upbytes, &upbytes, SECTOR_SIZE_LOG);

	/*the intermediate result can be > 32 bits, therefore sectors is of xsector type */
	XI64GetXsector(&upbytes, &sectors);

	/*  divide by plpart->secpalloc */
	clusters = Sectors2NumberOfClusters(sectors, plpart->secpalloc);
	return clusters;
}

/*---------------------------------------------------------------------------*/
void Clusters2Bytes(LPARTITION* plpart, unsigned long clusters, XI64* bytes)
/*!<
  \Description: Convert count of clusters to count of bytes
  \Parameters: 
      \- plpart :	in: LPARTITION* of virtual partition
      \- clusters : in:	count of clusters
      \- bytes :	out: count of bytes
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XI64SetLong(bytes, 0, clusters * plpart->secpalloc);
	XI64ShiftL(bytes, bytes, SECTOR_SIZE_LOG);
}

/*---------------------------------------------------------------------------*/
void RoundBytesToClusterSize(LPARTITION* plpart, XI64* presult, const XI64* pargument, int b_up)
/*!<
  \Description: round count of bytes to multiple of cluster size
  \Parameters: 
      \- plpart   :	in: LPARTITION* of virtual partition
      \- presult  :	out: count of bytes
      \- pargument: in: rounded count of bytes
      \- b_up     :	in: if 1 = roll up, if 0 - roll down
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	unsigned long clusters;

	clusters = Bytes2Clusters(plpart, pargument, b_up);
	Clusters2Bytes(plpart, clusters, presult);
}
/*---------------------------------------------------------------------------*/
void XI64SetXsector(XI64* ptarget, XSECTOR val)
/*!<
  \Description: Convert an XSECTOR-type variable to an XI64-type variable
  \Parameters:
      \- ptarget  :	out: ptarget of type XI64
      \- xsector  :	in: xsector
  \Returns:
\*---------------------------------------------------------------------------*/
{
#ifndef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB 	/* HDI */

	/*32 bits*/
	XI64SetLong(ptarget, 0, val);

#else									/* CDI, fusion & NWNP */
	XLONG high;
	XULONG low;

	/*64 bits*/
	low  = (XULONG)(val>>32);	/* to silence clockwork */
	high = (XLONG)low;
	low  = (XULONG)val;
	XI64SetLong(ptarget, high, low);
#endif /*XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB*/
}

/*---------------------------------------------------------------------------*/
void	XI64GetXsector(const XI64* ptarget, XSECTOR* pval)
/*!<
  \Description: Convert an XI64-type variable to an XSECTOR-type variable
  \Parameters:
      \- ptarget  :	in: ptarget of type XI64
      \- xsector  :	out: xsector
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XLONG high;

#ifndef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB 	/* HDI */

	/*32 bits*/
	XI64GetLong(ptarget, &high, pval);

#else									/* CDI, fusion & NWNP */
	XULONG low;

	/*64 bits*/
	XI64GetLong(ptarget, &high, &low);
	*pval = ((XSECTOR)(high)) << 32;
	*pval |= low;
#endif /*XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB*/

}

#undef FNAME_
#define FNAME_ "GetAllocatedBlocksByHandle"
#undef FTIME_
#define FTIME_  GetAllocatedBlocksByHandle_Time_
/*---------------------------------------------------------------------------*/
unsigned long GetAllocatedBlocksByHandle(int handle)
/*!<
  \Description: calculates file allocated size in sectors
  \Parameters: 
      \- handle : in : file handle
  \Returns: file allocated size in sectors
\*---------------------------------------------------------------------------*/
{
	PC_FILE *		pfile;
	unsigned long   FTIME_;
	int             ppartno = -1;
	unsigned long 	result;
	XTVFSSTATUS     status = XTVFS_SUCCEED; /* needed for In */

	/*Get PC_FILE and check handle validity and related ppartno validity*/
	CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"GetAllocatedBlocksByHandle")
	
	In(ppartno)
	result = GetAllocatedBlocks(pfile);
	Out(ppartno,FNAME_, FTIME_);

	return result;
}

/*---------------------------------------------------------------------------*/
unsigned long GetAllocatedBlocks(PC_FILE *pfile)
/*!<
  \Description: calculates file allocated size in sectors.
                includes an un-atomic operation. assuming the caller do lock 
  \Parameters: 
      \- pfile :in : pointer to PC_FILE
  \Returns: file allocated size in sectors
\*---------------------------------------------------------------------------*/
{
	XI64			alloced_size;
	unsigned long	blocks;
	long			high;
	XDEBUG_DEFINE_FUNC(GetAllocatedBlocks); 
    /* note: the assignment operation isn't atomic (alloced_size is of type XI64)*/
	alloced_size = pfile->pobj->finode->alloced_size;
	XI64ShiftR(&alloced_size, &alloced_size, 9);
	XI64GetLong(&alloced_size, &high, &blocks);
	XDEBUG_HIGH_REPORT_2(0u," alloced_size: %s, blocks =  %lu", XI64ToChar(&alloced_size), blocks);
	XDEBUG_HIGH_REPORT_1(0u," size: %s ", XI64ToChar(&pfile->pobj->finode->fsize));
	return blocks;
}

