#include "stdafx.h"

namespace std {
	istream &operator>>(istream &is,XTVFSSTATUS &s) {
		int i;
		is>>i;
		s=(XTVFSSTATUS)i;
		return is;
	}

	ostream& operator<<(ostream&s, const XI64& xi);
	istream& operator>>(istream& s, XI64& xi);
}
// XTVFSSTATUS XTVFS_Enumerate(   // Enumerates directory and allows a callback routine to process each file
//            _in_ char*            root_search,    //Directory to enumerate
//            _in_ int              match_flags,    //ORed criteria flags for matching files: XTVFS_MATCH_DIR, XTVFS_MATCH_FILES, ... 
//            _in_ char*            match_pattern,  //Standard wildcard pattern for matching
//            _in_ int              maxdepth,       //Maximum depth of the traversal. Set to 1 to scan only one level.
//            _in_ XTVENUMCB        pxtvenumcb      //The user callback function
//            );

BMOCK_FUNCTION(XTVFSSTATUS, XTVFS_Enumerate, 5, 
			   (IN(char*, root_search), 
			   IN(int, match_flags), 
			   IN(char*, match_pattern), 
			   IN(int, maxdepth),
			   IN_PTR(XTVENUMCB, pxtvenumcb)));

// XTVFSSTATUS XTVFS_Open(                  // Open file 
//            _in_ char*			filename,		//The name of the recorded file to open */
//            _in_ xtvfsMode		mode,			//mode of the file to open 
//            _in_ XI64*			pfilesize,		//for future use
//            _out_ xtvfsFile*		handle			//file handle of the opened file 
//            );

BMOCK_FUNCTION(XTVFSSTATUS, XTVFS_Open, 4, 
			   (IN(char*, filename), 
			   IN(xtvfsMode, mode), 
			   IN_PTR(XI64*, pfilesize), 
			   OUT(xtvfsFile*, handle)));

// XTVFSSTATUS XTVFS_Close(               // close the file 
//            _in_ xtvfsFile		handle         //The file handle
//            );

BMOCK_FUNCTION(XTVFSSTATUS, XTVFS_Close, 1,
			   (IN(xtvfsFile, handle)));


//int         XTVFS_Read(						/* Reads a designated number of bytes from a file. Returns actual number of readen bytes */
//					   xtvfsFile	handle,			/* in, The file handle */
//					   char*		buffer,			/* out, array that obtains the data from the file */
//					   int			numbytes		/* in, total number of bytes to read */
//					   );
BMOCK_FUNCTION(int, XTVFS_Read, 3,
			   (IN(xtvfsFile, handle),
			   RAW_MEM(OUT, char*, buffer, numbytes),			
			   IN(int, numbytes)));



//int         XTVFS_Write(					/* Writes a designated number of bytes to file. Returns actual number of written bytes */
//						xtvfsFile	handle,			/* in, The file handle */
//						char*		buffer,			/* in, data to be written into the file */
//						int			numBytes,		/* in, number of bytes to be written into the file */
//						XTVFS_Trans trans_handle	/* for future use. Set it to -1 */
//						);
BMOCK_FUNCTION(int, XTVFS_Write, 4,
			   (IN(xtvfsFile, handle),
			   RAW_MEM(IN, char*, buffer, numBytes),
			   IN(int, numBytes),
			   IN(XTVFS_Trans, trans_handle)));


//XTVFSSTATUS XTVFS_Seek(						/* move to a specific offset in the file */
//					   xtvfsFile		handle,		/* in, The file handle */
//					   XI64*			offset,		/* in, position (relative to origin) to move to */
//					   XFS_SEEK_MODE	origin,		/* in, origin from which to search for the offset */
//					   XI64*			newOffset	/* out, new offset relative to file start that was reached */
//					   );
BMOCK_FUNCTION(XTVFSSTATUS, XTVFS_Seek, 4, 
			   (IN(xtvfsFile, handle),
			   IN(XI64*, offset),
			   IN(XFS_SEEK_MODE, origin),
			   OUT(XI64*, newOffset)));

//XTVFSSTATUS XTVFS_GetSize(					/* inqire file size */
//						  xtvfsFile	handle,			/* in, The file handle */
//						  XI64*		psize			/* out, the file size */
//						  );
BMOCK_FUNCTION(XTVFSSTATUS, XTVFS_GetSize, 2,
			   (IN(xtvfsFile, handle),
			   OUT(XI64*, psize)));


//XTVFSSTATUS XTVFS_SetSize(					/* Changes the size of a file */
//						  xtvfsFile	handle,			/* in, The file handle */
//						  XI64*		psize			/* in, the new file size */
//						  );
BMOCK_FUNCTION(XTVFSSTATUS, XTVFS_SetSize, 2,
			   (IN(xtvfsFile,handle),
			   IN(XI64*, psize)));

//XTVFSSTATUS XTVFS_GetFreeContiguousBlocks(			/* Allocates free contiguous blocks for a file */
//										  xtvfsFile		handle,				/* in, The file handle */
//										  XI64*			pnumbytes,			/* in, number of bytes to be allocated */
//										  LBA*			lba,				/* out, LBA of allocated region */
//										  XTVFSDMACB		pdmacompletecb		/* for future use, set it to -1 */
//										  );
BMOCK_FUNCTION(XTVFSSTATUS, XTVFS_GetFreeContiguousBlocks, 4,
			   (IN(xtvfsFile, handle),
			   IN(XI64*, pnumbytes),
			   OUT(LBA*, lba),
			   IN_PTR(XTVFSDMACB, pdmacompletecb)));


//XTVFSSTATUS XTVFS_GetContiguousAllocatedBlocks(		/* inqire LBA of contiguous region of the file */
//											   xtvfsFile		handle,				/* in, The file handle */
//											   XI64*			offset,				/* in, region offset from the beginning of the file */
//											   XI64*			pnumbytes,			/* in/out, the number of required/available bytes */
//											   LBA*			lba,				/* out, LBA of requested region */
//											   XTVFSDMACB		pdmacompletecb		/* for future use, set it to -1 */
//											   );
BMOCK_FUNCTION(XTVFSSTATUS, XTVFS_GetContiguousAllocatedBlocks, 5,
			   (IN(xtvfsFile, handle),
			   IN(XI64*, offset),
			   IN_OUT(XI64*, pnumbytes),
			   OUT(LBA*, lba),
			   IN_PTR(XTVFSDMACB, pdmacompletecb)));

/********************** XHDD Low level API ******************/

static const int SECTOR_SIZE = 512;

//XSTATUS XHddLowRead(int driveno, XULONG lba, void *buffer, XUSHORT count);
BMOCK_FUNCTION(XSTATUS, XHddLowRead, 4,
			   (IN(int, driveno), 
			   IN(XULONG, lba), 
			   RAW_MEM(OUT, void*, buffer, count * SECTOR_SIZE),
			   IN(XUSHORT,count)));	


//XSTATUS XHddLowWrite(int driveno, XULONG lba, void *buffer, XUSHORT count);
BMOCK_FUNCTION(XSTATUS, XHddLowWrite, 4, 
			   (IN(int, driveno),
			   IN(XULONG, lba),
			   RAW_MEM(IN, void*, buffer, count * SECTOR_SIZE),
			   IN(XUSHORT, count)));

