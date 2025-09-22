#ifndef HFL_FILEMGR_H
#define HFL_FILEMGR_H

/*This file is adaptation layer needed by HFL_DataMgrScriptLoader.c::HFL_DataMgrScriptLoader_LoadTablesToDataMgr_FromFile
* To port it to legacy platforms, need to connect it to XTV_FS and malloc.
 */


/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ISO headers. */
#include <stdbool.h>

/* Framework headers. */
#include <HFL_Common.h>
#include "xtvfsapi.h"
#include "xtvtypes.h"


typedef xtvfsMode HFL_FileOpenFlagsT;
 #define HFL_FILEOPEN_RDONLY (XFS_MODE_RD_ONLY|XFS_MODE_DFS)
 
typedef xtvfsFile HFL_FileT;

typedef int HFL_FileParamBytesT;
typedef int HFL_FileResultBytesT;

typedef XLONG HFL_FileOffsetBytesT;

typedef XFS_SEEK_MODE HFL_FileWhenceT;
 #define HFL_FILEWHENCE_END  (XFS_SEEK_MODE_END)
 #define HFL_FILEWHENCE_SET  (XFS_SEEK_MODE_SET)

/**
 * Open a file. Platform specific implementation.
 *
 * @param[in]  kstrPath  Fully qualified path of file to open. Must not be NULL.
 * @param[in]  Flags     A combination of flags (HFL_FILEOPEN_) specifying desired open mode.
 * @param[out] pfdResult Open file descriptor. Always written to - even on error.
 *
 * @return eHFLR_Success if open successful, else eHFLR_Error.
 */
HFL_ResultT HFL_File_Open(const char* kstrPath, HFL_FileOpenFlagsT Flags, HFL_FileT* pfdResult);

/**
 * Close a previously opened file. Platform specific implementation.
 *
 * @param[in] fd File descriptor (previously returned from HFL_File_Open) to close.
 *
 * @return eHFLR_Success if close successful, else eHFLR_Error.
 */
HFL_ResultT HFL_File_Close(HFL_FileT fd);

/**
 * Read from an open file. Platform specific implementation.
 *
 * @param[in]  fd            File descriptor of file open for reading.
 * @param[out] pvBuffer      Destination buffer to read to. Must point to at least cnBytesToRead bytes of memory.
 * @param[in]  cnBytesToRead Number of bytes to read.
 * @param[out] pcnBytesRead  Number of bytes read and copied into buffer.
 *
 * @return eHFLR_Success if read was successful, else eHFLR_Error.
 */
HFL_ResultT HFL_File_Read(HFL_FileT fd, void* pvBuffer, HFL_FileParamBytesT cnBytesToRead,
                          HFL_FileResultBytesT* pcnBytesRead);



/**
 * Seek in an open file. Platform specific implementation.
 *
 * @param[in]  fd         File descriptor of open file.
 * @param[in]  Offset     Offset in file to seek to.
 * @param[in]  eWhence    Start of search. Must be one of the HFL_FILEWHENCE_ values.
 * @param[out] pNewOffset Resulting new offset in file.
 *
 * @return eHFLR_Success if read was successful, else eHFLR_Error.
 */
HFL_ResultT HFL_File_Seek(HFL_FileT fd, HFL_FileOffsetBytesT Offset, HFL_FileWhenceT eWhence,
                          HFL_FileOffsetBytesT* pNewOffset);




#endif /* #ifndef HFL_FILE_WRAPPERS_H. */

/*
 * EOF.
 */
