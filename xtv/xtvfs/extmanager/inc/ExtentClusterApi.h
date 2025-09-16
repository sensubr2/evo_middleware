XTVFSSTATUS     ExtentClAdd(unsigned int ExtFileMemHandle, CLUSTERTYPE clOffset, CLUSTERTYPE	clStart,
					  CLUSTERTYPE	clSize, int context);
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

CLUSTERTYPE   ExtentClSetSize(int extentHandle, CLUSTERTYPE	clSize);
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
  \Returns: Disk space used by the file (in sectors).
\*===========================================================================*/

XTVFSSTATUS     ExtentClGet(int ExtFileMemHandle, CLUSTERTYPE clOffset, CLUSTERTYPE*	pclSize,
			  int* pcurrentExtent, CLUSTERTYPE *pclNumber, CLUSTERTYPE *pNextClNumber, int context);
/*!<
  \Description: Finds LBA and size of contiguous block corresponding to given file offset
  \Parameters:
    \- ExtFileMemHandle : in, Extent file memory handle (index to the Extent files pool)
    \- clOffset        : in,  Offset in file (in sectors) to search for.
	\- psize            : out, Size of contiguous block
	\- pcurrentExtent   : out, The nearest extent element number (in the current table) that its 
	                            offset is smaller or equal to the specified offset.
	\- pclNumber        : out, The cluster number on disk of the specified offset.
	\- pNextClNumber ?
	\- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
//called by xtvfs_get_file_block, xtvfs_read and StreamWrite, tests, 
//GetBlocksForWrite, ReadDMAWithoutLock, StreamSeek

CLUSTERTYPE          ExtentClGetMinOffset(int ExtFileMemHandle);
/*!<
  \Description: Get minimum offset to a stream file.
                (0 if stream file was not cut or divide, other if was cut or divide)
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool)
  \Returns: Stream file minimum offset (in clasters).
\*===========================================================================*/
//called by GetBlocksForWrite, XTVFS_CutFromHead, XTVFS_GetMinOffsetWithoutLock, 
//XTVFS_ReadEx, XTVFS_Truncate

CLUSTERTYPE          ExtentClGetMaxOffset(int ExtFileMemHandle);
/*!<
  \Description: Get maximum offset to a stream file.
                (0 if stream file was not cut or divide, other if was cut or divide)
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool)
  \Returns: Stream file maximum offset (in clasters).
\*===========================================================================*/

XTVFSSTATUS     CalculateExtentClCutHead(int ExtFileMemHandle, CLUSTERTYPE clSize, 
								   CLUSTERTYPE* clSizeCut, int context);
/*!<
  \Description: Calculate the Cut point from the beginning of a stream file. 
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool).
	\- clSize             : in,  Absolute size to cut (starting from start of recording), in clasters.
	\- pnewStartLba     : out, LBA (address on disk) of the Stream file beginning after the cut
	\- clSizeCut          : out, Relative size to cut (starting from the current beginning of the Stream file)
	\- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/

XTVFSSTATUS GetClFileSizeByExtHandle(int ExtFileMemHandle,CLUSTERTYPE *extentClFileSize);
/*!<
  \Description: Get the real size of the stream file(Not absolute) corresponding to given extent memory handle.
  \Parameters:  
  \- ExtFileMemHandle :  in , handle of extent memory handle.
  \- extentClFileSize :  out, real size (in clasters) according to extent(not absolute).
  \Returns: XTVFS_SUCCEED, or other if failed. 
\*===========================================================================*/

CLUSTERTYPE   ExtentClFileDevide(int ExtFileMemHandle, CLUSTERTYPE clSize, char* fileName, int context);
/*!<
  \Description: Divides the extent file, copies beginning to new file.
                Also calculates the lba address of the last cluster of the divided part in 
				the stream file.
  \Parameters:
    \- ExtFileMemHandler : in,  Extent file memory handle (index to extent files pool).
	\- clSize            : in,  Relative size to be divided (in clasters) (starting from current beginning of the file)
	\- fileName          : in,  New Stream file name
	\- context           : in,  Context handle
  \Return the lba of last Stream block of the new extent file
\*===========================================================================*/

CLUSTERTYPE FileSizeClGet(EXTENT_WINDOW *pwindow);
CLUSTERTYPE my_sec2cluster(LPARTITION * plpart,BLOCKT blockno);
BLOCKT my_cl2sector(LPARTITION * plpart,CLUSTERTYPE  clno);



