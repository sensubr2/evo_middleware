/*****************************************************************************\
  Copyright (C) 2013  : Cisco.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Extent subsystem implementation.
   API dealing with clusters (as opposed to sectors)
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

#include "extent.h"
#include "ExtentClusterApi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEFINE_PLPART(name) \
	LPARTITION * plpart;EXTENT_FILE* pextent_file; \
	XDEBUG_DEFINE_FUNC(#name); \
	pextent_file = GetExtentFile(ExtFileMemHandle); \
	plpart = pextent_file->pStreamLogicalPart;

XDEBUG_DEFINE_FILE("ExtentClusterApi.c",XFS)  
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
CLUSTERTYPE my_sec2cluster(LPARTITION * plpart, BLOCKT blockno)
{
	return(blockno == (BLOCKT)(-1)) ? (CLUSTERTYPE)(-1) : pc_lba2cl(plpart, blockno);		
}

BLOCKT my_cl2sector(LPARTITION * plpart, CLUSTERTYPE  clno)
{
	return(clno == (CLUSTERTYPE)(-1)) ? (BLOCKT)(-1) : pc_cl2lba(plpart, clno);		
}

XTVFSSTATUS     ExtentClAdd(unsigned int ExtFileMemHandle, CLUSTERTYPE clOffset, CLUSTERTYPE	clStart,
					  CLUSTERTYPE	clSize, int context)
/*!<
  \Description: Adds extent element to table in process of writing. If it adjacent to current existing
                extent expands the current, othervise adds new element. 
	            Only append is done (asserted, that extent is added to end of file, so parameter 
				lbaOffset is not used).
  \Parameters:
    \- ExtFileMemHandle : in, Extent file memory handle (index to the Extent files pool (returned by ExtentFileOpen))
	\- clOffset        : in, Offset in file of start of extent element (in clusters)
	\- clStart         : in, cluster number of start of extent element.
	\- clSize          : in, Size of new extent element (in clusters)
	\- context          : in, Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
{
	EXTENT_FILE* pextent_file; 
	XTVFSSTATUS		ret = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(ExtentClAdd); 

	XERR_CHECK_RAISE(IsExtInitialized(), ret, XTVFS_E_INIT);
	XERR_CHECK_RAISE(!WrongExtFileMemHandle(ExtFileMemHandle), ret, XTVFS_E_ARGUMENT);
	pextent_file = GetExtentFile(ExtFileMemHandle); 
	XERR_GO(pextent_file);
	XERR_GO(pextent_file->pExtentWindow);
	XERR_GO(pextent_file->pExtentWindow != (EXTENT_WINDOW*)ENTRY_ALLOCATED);
	ExtIn();
	ret =  ExtentAddWithoutLoc(ExtFileMemHandle, clOffset, clStart, clSize, context);
	ExtOut();

XDEBUG_EXIT_POINT
	SetContextErr (context, ret);
	return ret;
}


CLUSTERTYPE   ExtentClSetSize(int ExtFileMemHandle, CLUSTERTYPE	clSize)
/*!<
  \Description: Sets the real absolute size of the stream file in the extent file. 
				Should be called by user in the end of stream file writing.
                XTVFS initiate setting real file size in extent when closing last write handle of stream file 
                and at first open of a stream file(in case the file wasn't closed properly .
				We assume that the difference is not big !!!!! (up to 2 stream clusters).
				!!! The size is absolute, i.e before any cut or divide actions !!!
  \Parameters:
    \- extentHandle : in, Extent file handle (index to the Extent files pool)
	\- clSize         : in, New (absolute) stream file size (in clusters)
  \Returns: Disk space used by the file (in clusters).
\*===========================================================================*/
{
	EXTENT_FILE* 	pextent_file;
	EXTENT_WINDOW*	pextent_window;
	CLUSTERTYPE		real_size = (unsigned long)(-1), file_offset = 0;
	XTVFSSTATUS     ret = XTVFS_SUCCEED;
	int 			is_ext_sem_taken = 0;
	unsigned int	delta;
	XDEBUG_DEFINE_FUNC(ExtentClSetSize); 

	XERR_GO(IsExtInitialized());
	XERR_GO(!WrongExtFileMemHandle(ExtFileMemHandle));

	ExtIn();
	is_ext_sem_taken = 1;
	pextent_file = GetExtentFile(ExtFileMemHandle); 
	XERR_GO(pextent_file);
	pextent_window	= pextent_file->pExtentWindow;
	/*Assuming change could be only in the last extent in the current table (which is assumed
	  to be the last table) */
	XERR_GO(pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset >= clSize);
	delta = pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset - clSize;
	/* Update the last extent offset to the size of the file */
	pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset = clSize;
	/* Update the last extent address to the Disk end address of the file */
	pextent_window->ExtentTable[pextent_window->ExtentLast].cl_start -= delta;
	/* Calculate real size of the file */
	if(pextent_file->pCuttingEdge) {
		/* Underflow size check: */
		file_offset =  FileOffsetGet(pextent_file);
		XERR_GO(clSize >= file_offset);
	}
	/* Update the file size in the extent window */
	FileSizeSet(pextent_window, clSize);
	/* Update the file size in the extent window of all the linked files (if any) */
	LinkedFilesSizeSet (pextent_file, clSize);
	/* Save extent file to disk */
	ret = ExtentWriteTableToDisk(ExtFileMemHandle);
	XERR_GO(XTVFS_SUCCEED == ret );
	real_size = clSize - file_offset;

XDEBUG_EXIT_POINT
	if(is_ext_sem_taken){
		ExtOut();
	}
	XDEBUG_LOW_REPORT_2(0u,"real_size = %lu, clSize = %lu", real_size, clSize );
	return real_size;
}
XTVFSSTATUS     ExtentClGet(int ExtFileMemHandle, CLUSTERTYPE clOffset, CLUSTERTYPE*	pclSize,
			  int* pcurrentExtent, CLUSTERTYPE *pclNumber, CLUSTERTYPE *pNextClNumber, int context)
/*!<
  \Description: Finds LBA and size of contiguous block corresponding to given file offset
  \Parameters:
    \- ExtFileMemHandle : in, Extent file memory handle (index to the Extent files pool)
    \- clOffset        : in,  Offset in file (in sectors) to search for.
	\- pclSize            : out, Size of contiguous block
	\- pcurrentExtent   : out, The nearest extent element number (in the current table) that its 
	                            offset is smaller or equal to the specified offset.
	\- pclNumber        : out, The cluster number on disk of the specified offset.
	\- pNextClNumber ?
	\- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
//called by xtvfs_get_file_block, xtvfs_read and StreamWrite, tests, 
//GetBlocksForWrite, ReadDMAWithoutLock, StreamSeek
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	XDEBUG_DEFINE_FUNC(ExtentClGet); 
	*pclNumber = 0;
	XERR_GO(IsExtInitialized());
	XERR_GO(!WrongExtFileMemHandle(ExtFileMemHandle));

	ExtIn();
	ret = ExtentGetWithoutLock(ExtFileMemHandle,clOffset,pclSize,pcurrentExtent,pclNumber,pNextClNumber,context);
	ExtOut();
XDEBUG_EXIT_POINT
	SetContextErr(context,ret);
	return ret;
}

CLUSTERTYPE          ExtentClGetMinOffset(int ExtFileMemHandle)
/*!<
  \Description: Get minimum offset to a stream file.
                (0 if stream file was not cut or divide, other if was cut or divide)
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool)
  \Returns: Stream file minimum offset (in clasters).
\*===========================================================================*/
//called by GetBlocksForWrite, XTVFS_CutFromHead, XTVFS_GetMinOffsetWithoutLock, 
//XTVFS_ReadEx, XTVFS_Truncate
{
	EXTENT_FILE*	pextent_file;
	CLUSTERTYPE			size = 0;
	XDEBUG_DEFINE_FUNC(ExtentClGetMinOffset); 
	
	XERR_GO(IsExtInitialized());
	XERR_GO(!WrongExtFileMemHandle(ExtFileMemHandle));
	/* Get pointer to extent file entry in extent files pool */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	XERR_GO(pextent_file);
	XERR_GO(pextent_file->pCuttingEdge);
	/* return the offset to the start of the file, written in the Blade structure */
	ExtIn();
	size = FileOffsetGet(pextent_file);
	ExtOut();
	
XDEBUG_EXIT_POINT
	return size;
}

CLUSTERTYPE          ExtentClGetMaxOffset(int ExtFileMemHandle)
/*!<
  \Description: Get maximum offset to a stream file.
                (0 if stream file was not cut or divide, other if was cut or divide)
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool)
  \Returns: Stream file maximum offset (in clusters).
\*===========================================================================*/
{
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window = 0;
	CLUSTERTYPE			size = (CLUSTERTYPE)(-1);
	XDEBUG_DEFINE_FUNC(ExtentClGetMaxOffset); 

	XERR_GO(IsExtInitialized());
	XERR_GO(!WrongExtFileMemHandle(ExtFileMemHandle));
	/* Get pointer to extent file entry in extent files pool */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	XERR_GO(pextent_file);
	/* Get pointer to extent window entry in extent windows pool */
	pextent_window = pextent_file->pExtentWindow;
	size = FileSizeGet(pextent_window);
XDEBUG_EXIT_POINT
	return size;
}

XTVFSSTATUS     CalculateExtentClCutHead(int ExtFileMemHandle, CLUSTERTYPE clSize, 
								   CLUSTERTYPE* clSizeCut, int context)
/*!<
  \Description: Calculate the Cut point from the beginning of a stream file. 
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool).
	\- clSize             : in,  Absolute size to cut (starting from start of recording), in clasters.
	\- clSizeCut          : out, Relative size to cut (starting from the current beginning of the Stream file)
	\- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error.
	\Detailed Description: 
	  1. Validate function arguments.
	  2. sizecut = size - file_minimum_offset.
\*===========================================================================*/
{
	EXTENT_FILE*	pextent_file;
	XTVFSSTATUS 	ret = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(CalculateExtentClCutHead); 

	XERR_GO(IsExtInitialized());
	XERR_GO(!WrongExtFileMemHandle(ExtFileMemHandle));
	/* Get pointer to extent file entry in extent files pool */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	XERR_GO(pextent_file);
	/* If minimum offset to the file is bigger than the size (absolute offset from the beginning 
	   of the recording), exit with error */
	XERR_CHECK_RAISE(FileOffsetGet(pextent_file) <= clSize, ret, XTVFS_E_ARGUMENT);

	/* If clSize is bigger than the file size, exit with error */
	XERR_CHECK_RAISE(clSize < FileSizeGet(pextent_file->pExtentWindow), ret, XTVFS_E_EOF);
	/* Calculate relative size to cut (starting from the current beginning of the Stream file) */
	*clSizeCut = clSize - FileOffsetGet(pextent_file);
	ret = XTVFS_SUCCEED;
	
XDEBUG_EXIT_POINT
	SetContextErr(context,ret);
	return ret;

}

CLUSTERTYPE   ExtentClFileDevide(int ExtFileMemHandle, CLUSTERTYPE clSize, char* fileName, int context)
/*!<
  \Description: Divides the extent file, copies beginning to new file.
                Also calculates the lba address of the last cluster of the divided part in 
				the stream file.
  \Parameters:
    \- ExtFileMemHandler : in,  Extent file memory handle (index to extent files pool).
	\- clSize            : in,  Relative size to be divided (in clasters) (starting from current beginning of the file)
	\- fileName          : in,  New Stream file name
	\- context           : in,  Context handle
  \Return the last cluster number of the new stream file
  
\Detailed Description: 
	The ExtentFileDevide is used to divide an extent file :
	1. Validate function arguments.
	2. Open the new extent file for writing.
	3. Request the extent semaphore.
	3. Copy all the extent elements from the begining of the original file (from the first
		real element (known from the Blade) till the divide point.
	4. Update the original file Blade.
	5. If we copied more than one full table, we cut the original extent file, so the real
		begining of the file is always in table 0 (and the Blade ExtentNumber field is always
		related to table 0).
	6. Update windows of linked files.
	7. Release the extent semaphore.
	8. Save extent table of the original file to disk.
	9. Close the new extent file.
	10. Return the lba of last Stream block of the new extent file.
\*===========================================================================*/
{
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window = 0;
	CLUSTERTYPE	end_cluster = 0 ;
	XTVFSSTATUS 	ret = XTVFS_SUCCEED;
	xtvfsFile		newExtFileMemHandle;
	unsigned long	CutTablesNumber;
	int				b_sem_taken_file_opened = 0;
	XDEBUG_DEFINE_FUNC(ExtentClFileDevide); 

	XERR_GO(IsExtInitialized());
	XERR_GO(!WrongExtFileMemHandle(ExtFileMemHandle));
	XERR_CHECK_RAISE(clSize, ret, XTVFS_E_ARGUMENT);
	/* Get pointer to extent file entry */
	pextent_file = GetExtentFile(ExtFileMemHandle); 
	XERR_GO(pextent_file);
	XERR_GO(pextent_file->pCuttingEdge);
	/* Get pointer to extent window entry */
	pextent_window = pextent_file->pExtentWindow;
	XERR_GO(pextent_window);
	XERR_GO(pextent_window != (EXTENT_WINDOW*)ENTRY_ALLOCATED);
	/* If size to divide is bigger than the file size, exit with error */
	XERR_CHECK_RAISE((FileSizeGet(pextent_window)-FileOffsetGet(pextent_file))> clSize,
						ret, XTVFS_E_ARGUMENT);
	/* If in last table, validate file size in the last extent element */
	if(pextent_window->TableNumber == (pextent_window->TablesCount - 1)) {
		assert(pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset == FileSizeGet(pextent_window));
	}
	/* Open the new extent file (to copy to it the relevant tables) */
	ret = ExtentFileOpen(fileName, WFOF_Truncate, &newExtFileMemHandle, context);
	XERR_GO((ret == XTVFS_SUCCEED) && newExtFileMemHandle);
	ExtIn();
	b_sem_taken_file_opened = 1;
	/* Copy the relevant extent tables to the new file, update blade of original file, and find
	   the table which needs to be the first table after the divide (and update its first element) */
	end_cluster = ExtentCopyTables(ExtFileMemHandle, clSize, newExtFileMemHandle, context);
	XERR_GO(end_cluster);
	/* Now need to check if the current table of the original file is bigger than 0. If so,
	   we need to delete the previous tables from the file
	   ReCalculate pextent_window, as it could change
	*/
	pextent_window = pextent_file->pExtentWindow;
	XERR_GO(pextent_window);
	XERR_GO(pextent_window != (EXTENT_WINDOW*)ENTRY_ALLOCATED);
	/* Not related validation : validate FileSize if possible */
	if(pextent_window->TableNumber == (pextent_window->TablesCount - 1)) {
		assert(pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset == FileSizeGet(pextent_window));
	}
	/* Check if we in the first table */
	if( (pextent_window->TableNumber >0) && (pextent_window->TableNumber < pextent_window->TablesCount) ) {
		/* No, we need to delete tables from extent file */
		CutTablesNumber = pextent_window->TableNumber;
		ret = ExtentFileCutTables(ExtFileMemHandle,CutTablesNumber);
		XERR_GO(XTVFS_SUCCEED == ret);
	}
	/*Save the original extent file to disk */
	ret = ExtentWriteTableToDisk(ExtFileMemHandle);

XDEBUG_EXIT_POINT
	if(b_sem_taken_file_opened){
		ExtOut();
		/*Close the new extent file (saved to disk also)*/
		ExtentFileClose(newExtFileMemHandle);
	}
	SetContextErr(context,ret);
	return end_cluster;

}

XTVFSSTATUS GetClFileSizeByExtHandle(int ExtFileMemHandle,CLUSTERTYPE *extentClFileSize)
/*!<
  \Description: Get the real size of the stream file(Not absolute) corresponding to given extent memory handle.
  \Parameters:  
  \- ExtFileMemHandle :  in , handle of extent memory handle.
  \- extentClFileSize :  out, real size (in clasters) according to extent(not absolute).
  \Returns: XTVFS_SUCCEED, or other if failed. 
\*============================================================================*/
{
	XTVFSSTATUS   stat = XTVFS_ERROR;
	CLUSTERTYPE min_offset = 0;
	XDEBUG_DEFINE_FUNC(GetClFileSizeByExtHandle); 

	/* Get pointer to the extent file entry in the pool */
	*extentClFileSize = ExtentClGetMaxOffset(ExtFileMemHandle);
	XERR_GO(*extentClFileSize != (CLUSTERTYPE)(-1));
	/* Get minimum offset from extent file */
	min_offset = ExtentClGetMinOffset(ExtFileMemHandle);
	/* Calculate the actual relative size of the stream file from extent */
	*extentClFileSize -= min_offset;
	stat = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	set_errno(stat);
	return stat;
}




