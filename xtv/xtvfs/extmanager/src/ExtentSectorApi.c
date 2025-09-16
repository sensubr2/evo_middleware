/*****************************************************************************\
  Copyright (C) 2013  : Cisco.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Extent subsystem implementation.
   API dealing with sectors  (as opposed to clusters)
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "xtvfs.h"
#include "xtvdisk.h"
#include "extmanager.h"
#include "xtvfs_xdebug.h"

#include "ExtentClusterApi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEFINE_PLPART(name) \
		LPARTITION * plpart;EXTENT_FILE* pextent_file; \
		XDEBUG_DEFINE_FUNC(#name); \
		pextent_file = GetExtentFile(ExtFileMemHandle); \
		plpart = pextent_file->pStreamLogicalPart;

XDEBUG_DEFINE_FILE("ExtentSectorApi.c",XFS)  
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
XTVFSSTATUS     ExtentAdd(unsigned int ExtFileMemHandle, unsigned long lbaOffset, XSECTOR lbaStart,
					  unsigned long	size, int context)
/*!<
  \Description: Adds extent element to table in process of writing. If it adjacent to current existing
                extent expands the current, othervise adds new element. 
	            Only append is done (asserted, that extent is added to end of file, so parameter 
				lbaOffset is not used).
  \Parameters:
    \- ExtFileMemHandle : in, Extent file memory handle (index to the Extent files pool (returned by ExtentFileOpen))
	\- lbaOffset        : in, Offset in file of start of extent element (in sectors)
	\- lbaStart         : in, LBA on disk of start of extent element.
	\- size             : in, Size of new extent element (in sectors)
	\- context          : in, Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
{
	CLUSTERTYPE cl_offset, cl_start, cl_size;
	DEFINE_PLPART(ExtentAdd); 
	cl_start  = my_sec2cluster(plpart, lbaStart);
	cl_offset = lbaOffset / plpart->secpalloc;
	cl_size	  = size / plpart->secpalloc;
	XDEBUG_LOW_REPORT_3(0u,"lba_offset = %lu, lba_start = "XSECTOR_FORMAT_STRING", size = %lu",
						lbaOffset, lbaStart, size);
	return ExtentClAdd(ExtFileMemHandle, cl_offset, cl_start, cl_size, context);
}

unsigned long   ExtentSetSize(int ExtFileMemHandle, unsigned long	size)
/*!<
  \Description: Sets the real absolute size of the stream file in the extent file. 
				Should be called by user in the end of stream file writing.
                XTVFS initiate setting real file size in extent when closing last write handle of stream file 
                and at first open of a stream file(in case the file wasn't closed properly .
				We assume that the difference is not big !!!!! (up to 2 stream clusters).
				!!! The size is absolute, i.e before any cut or divide actions !!!
  \Parameters:
    \- extentHandle : in, Extent file handle (index to the Extent files pool)
	\- size         : in, New (absolute) stream file size (in sectors)
  \Returns: Disk space used by the file (in sectors).
\*===========================================================================*/
{
	unsigned long 	sectors; 
	CLUSTERTYPE		clusters, cl_size;
	DEFINE_PLPART(ExtentSetSize); 

	cl_size	  = size / plpart->secpalloc;
	clusters = ExtentClSetSize(ExtFileMemHandle, cl_size);
	sectors = clusters * plpart->secpalloc;
	XDEBUG_LOW_REPORT_2(0u,"sectors = %lu, size = %lu",sectors, size);
	return sectors;
}

XTVFSSTATUS     ExtentGet(int ExtFileMemHandle, CLUSTERTYPE lbaOffset, CLUSTERTYPE*	psize,
			  int* pcurrentExtent, XSECTOR *plba, XSECTOR *pNextLba, int context)
/*!<
  \Description: Finds LBA and size of contiguous block corresponding to given file offset
  \Parameters:
    \- ExtFileMemHandle : in, Extent file memory handle (index to the Extent files pool)
    \- lbaOffset        : in,  Offset in file (in sectors) to search for.
	\- psize            : out, Size of contiguous block
	\- pcurrentExtent   : out, The nearest extent element number (in the current table) that its 
	                            offset is smaller or equal to the specified offset.
	\- plba             : out, LBA address of the specified offset.
	\- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
//called by xtvfs_get_file_block, xtvfs_read and StreamWrite, tests,
//GetBlocksForWrite, ReadDMAWithoutLock, StreamSeek
{
	XTVFSSTATUS 	ret;
	CLUSTERTYPE		cl_size, cluster, next_cluster, cl_offset; 
	unsigned long 	offset;
	DEFINE_PLPART(ExtentGet); 
	cl_offset = lbaOffset / plpart->secpalloc;
	offset = lbaOffset - (cl_offset * plpart->secpalloc);
	ret = ExtentClGet(ExtFileMemHandle, cl_offset, &cl_size,
					  pcurrentExtent, &cluster, &next_cluster, context);
	*psize = (cl_size * plpart->secpalloc) - offset;
	*plba = my_cl2sector(plpart, cluster) + offset ;
	*pNextLba = my_cl2sector(plpart, next_cluster) + offset ;
	XDEBUG_LOW_REPORT_5(0u,"lba_offset = %lu, size = %lu, pcurrentExtent = %d, lba = "
		XSECTOR_FORMAT_STRING", next_lba = "XSECTOR_FORMAT_STRING"",
		lbaOffset, *psize, *pcurrentExtent, *plba, *pNextLba);
	return ret;
}

XULONG          ExtentGetMinOffset(int ExtFileMemHandle)
/*!<
  \Description: Get minimum offset to a stream file.
                (0 if stream file was not cut or divide, other if was cut or divide)
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool)
  \Returns: Stream file minimum offset (in sectors).
\*===========================================================================*/
//called by GetBlocksForWrite, XTVFS_CutFromHead, XTVFS_GetMinOffsetWithoutLock,
//XTVFS_ReadEx, XTVFS_Truncate
{
	XULONG sectors, clusters;
	DEFINE_PLPART(ExtentGetMinOffset); 

	clusters = ExtentClGetMinOffset(ExtFileMemHandle);
	sectors = clusters * plpart->secpalloc;
	XDEBUG_LOW_REPORT_1(0u,"sectors = %lu",sectors);
	return sectors;
}


XTVFSSTATUS     CalculateExtentCutHead(int ExtFileMemHandle, unsigned long size, 
								   unsigned long* sizeCut, int context)
/*!<
  \Description: Calculate the Cut point from the beginning of a stream file. 
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool).
	\- size             : in,  Absolute size to cut (starting from start of recording), in sectors.
	\- pnewStartLba     : out, LBA (address on disk) of the Stream file beginning after the cut
	\- sizeCut          : out, Relative size to cut (starting from the current beginning of the Stream file)
	\- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/
{
	XTVFSSTATUS ret;
	CLUSTERTYPE cl_size, cl_size_cut;
	DEFINE_PLPART(CalculateExtentCutHead); 

	cl_size = size / plpart->secpalloc;
	ret = CalculateExtentClCutHead(ExtFileMemHandle, cl_size, &cl_size_cut, context);
	*sizeCut = cl_size_cut * plpart->secpalloc;
	XDEBUG_LOW_REPORT_2(0u,"size_cut = %lu, size = %lu",*sizeCut, size);

	return ret;
}

XSECTOR ExtentFileDevide(int ExtFileMemHandle, unsigned long size, char* fileName, int context)
/*!<
  \Description: Divides the extent file, copies beginning to new file.
                Also calculates the lba address of the last cluster of the divided part in 
				the stream file.
  \Parameters:
    \- ExtFileMemHandler : in,  Extent file memory handle (index to extent files pool).
	\- size              : in,  Relative size to be divided (in sectors) (starting from current beginning of the file)
	\- fileName          : in,  New Stream file name
	\- context           : in,  Context handle
  \Return the lba of last Stream block of the new extent file
\*===========================================================================*/
{
	CLUSTERTYPE cl_size, cluster;
	XSECTOR 		lba;
	DEFINE_PLPART(ExtentFileDevide); 

	cl_size 	  = size / plpart->secpalloc;
	cluster = ExtentClFileDevide(ExtFileMemHandle, cl_size, fileName, context);
	lba = my_cl2sector(plpart, cluster) + plpart->secpalloc - 1;
	XDEBUG_LOW_REPORT_2(0u,"lba = "XSECTOR_FORMAT_STRING", size = %lu",lba, size);
	return lba;
}


XTVFSSTATUS GetFileSizeByExtHandle(int ExtFileMemHandle,unsigned long *extent_file_size)
/*!<
  \Description: Get the real size of the stream file(Not absolute) corresponding to given extent memory handle.
  \Parameters:  
  \- ExtFileMemHandle :  in , handle of extent memory handle.
  \- extent_file_size :  out, real size according to extent(not absolute).
  \Returns: XTVFS_SUCCEED, or other if failed. 
\*============================================================================*/
{
	XTVFSSTATUS ret;
	CLUSTERTYPE extent_cl_file_size;
	DEFINE_PLPART(GetClFileSizeByExtHandle); 
	ret = GetClFileSizeByExtHandle(ExtFileMemHandle, &extent_cl_file_size);
	*extent_file_size = extent_cl_file_size * plpart->secpalloc;
	XDEBUG_LOW_REPORT_1(0u,"extent_file_size = %lu", *extent_file_size);
	return ret;
}



