/*****************************************************************************
 *
 *  tsrsrc.h - Defines interface to TsResource structure.
 *
 *  Copyright (C) 2003-2005, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSRSRC_H
#define TSRSRC_H

#include "tsproj.h"
#include "tsmem.h"

TS_BEGIN_HEADER


/*****************************************************************************
 *
 *  An enumeration of resource types.
 *
 *  Version:
 *      Version 3.1: eliminated TS_RESOURCETYPE_PATH_PLUS.
 *      Instead TS_RESOURCETYPE_PATH is used more generally.
 *
 *  <GROUP resource>
 */
typedef enum TsResourceType
{
    TS_RESOURCETYPE_MEMORY,         /* memory-mapped file */
    TS_RESOURCETYPE_PATH            /* file with a file path */
} TsResourceType;


/*****************************************************************************
 *
 *  A private structure that describes a memory unit (location and length in bytes)
 *
 */
struct TsMemLoc_
{
    void *address;              /* address */
    TsSize length;              /* length in bytes */
};


/*****************************************************************************
 *
 *  A private structure that specifies a file stored in a file system:
 *  path, subfile, and file manager info.
 *
 */
struct TsFileSpec_
{
    TsChar *path;               /* path of file */
    TsSize offset;              /* offset to beginning of subfile */
    TsSize length;              /* subfile length in bytes */
    void *fileMgr;              /* ptr to fileMgr */
};


/*****************************************************************************
 * Defines callback information for CFR component location handling.
 *
 *  Description:
 *      data - generic client data that is passed back with each callback function.
 *
 *      getFontResourceFromName - User supplied callback function that can be used to 
 *      locate component fonts either in memory or via a file path. Component font location 
 *      information is returned either in the user supplied <B>fileBuffer</B>
 *      argument for file access or in the <B>address</B> argument for memory access.
 *
 *          <TABLE>
 *          data                [in] generic client data that is passed back to client
 *          CFEPath             [in] path to CFE file (for relative path)
 *          ComponentFontName   [in] component font name 
 *          fileLocationHint    [in] component file location hint
 *          fileBuffer         [out] buffer to receive file name
 *          bufferLength       [out] size of buffer to receive file name
 *          address             [out] pointer to font data in memory
 *          offset              [out] offset in above memory pointer where font data starts
 *          length              [out] size of memory font data
 *          Return              TS_OK if success; TS_ERR otherwise
 *          </TABLE>
 *
 *      releaseFontResourceFromName - User supplied callback function that can be used to release the user data
 *
 *          <TABLE>
 *          data                [in] generic client data that is passed back to client
 *          Return              TS_OK if success; TS_ERR otherwise
 *          </TABLE>
 *
 *  <GROUP resource>
 */
typedef struct TsFontResourceFromNameCallbacks_
{
    void *data; /*generic client data */
    TsResult (*getFontResourceFromName)(
                                    void *data,                         /* generic client data that is passed back to client */
                                    TS_CONST TsChar* CFRPath,              /* path to CFE file (for relative path) */
                                    TS_CONST TsChar* ComponentFontName,    /* component font name */
                                    TS_CONST TsChar* fileLocationHint,     /* component file location hint */
                                    TsChar *fileBuffer,                 /* buffer to receive file name */
                                    TsUInt32_t bufferLength,            /* size of buffer to receive file name */
                                    void **address,                     /* returned pointer to font data in memory */
                                    TsUInt32_t *offset,                 /* offset in above memory pointer where font data starts */
                                    TsUInt32_t *length                  /* size of memory font data */
        ); /* getFontResourceFromName callback */
    TsResult (*releaseFontResourceFromName)(void *data); /* releaseFontResourceFromName callback */
}TsFontResourceFromNameCallbacks;


/*****************************************************************************
 *
 *  A private structure that describes a resource stored in a file or memory.
 *
 */
struct TsResource_
{
    TsMemMgr *memMgr;
    TsResourceType type;
    union
    {
        struct TsMemLoc_ mem;       /* memory location and length */
        struct TsFileSpec_ spec;    /* extended file info */
    } file;
    TsFontResourceFromNameCallbacks fontResourceFromNameCallbacks;    /* callbacks for handling location of CFR component*/
};



/*****************************************************************************
 *
 *  An object that describes a resource stored in a file or memory.
 *
 *  Description:
 *      This object should be declared locally and initialized using
 *      one of the TsResource_init functions.
 *
 *      The object may allocate memory to copy the file path.
 *      When finished, use TsResource_done to cleanup any allocated data.
 *
 *  <GROUP resource>
 */
typedef struct TsResource_ TsResource;


/*****************************************************************************
 *
 *  Initializes a TsResource structure as a file path.
 *
 *  Description:
 *      The path argument is a string indicating the full path to a file
 *      stored on a file system. This function will copy that string.
 *
 *      You must call TsResource_done() when finished in order to
 *      properly clean up this structure.
 *
 *      Do not call this function with any TsResource that has already
 *      been initialized unless you first call TsResource_done.
 *
 *  Parameters:
 *      resource    - [in/out] pointer to resource structure
 *      path        - [in] pointer to full file path
 *
 *  Return value:
 *      TsResult
 *
 *  <GROUP resource>
 */
TS_EXPORT(TsResult)
TsResource_initPath(TsResource *resource, TS_CONST TsChar *path);


/*****************************************************************************
 *
 *  Initializes a TsResource structure as a path plus extended information
 *  for supporting subfiles, an external file manager and/or use of a
 *  memory manager.
 *
 *  Description:
 *      The path argument is a string indicating the full path to a file
 *      stored on a file system. This function will copy that string.
 *
 *      You must call TsResource_done() when finished in order to
 *      properly clean up this structure.
 *
 *      Do not call this function with any TsResource that has already
 *      been initialized unless you first call TsResource_done.
 *
 *      When the file contains more than one resource, you may specify
 *      offset and length to indicate the byte location and length of the
 *      subfile of interest. Setting both of these to 0 indicates normal
 *      operation, i.e. the entire file is used.
 *
 *      The fileMgr argument is passed through to the file i/o macros defined
 *      in tsport.h. If you have file i/o functions that need an external file
 *      manager then modify those macros when doing the port. Set this
 *      argument to default if your file i/o functions do not need a file
 *      manager argument.
 *
 *  Parameters:
 *      resource    - [in/out] pointer to resource structure
 *      memMgr      - [in] pointer to a memory manager object or NULL
 *      path        - [in] pointer to full file path
 *      offset      - [in] offset in bytes within file to start of subfile
 *      length      - [in] length in bytes of subfile
 *      fileMgr     - [in] optional void pointer to file manager
 *
 *  Return value:
 *      TsResult
 *
 *  <GROUP resource>
 */
TS_EXPORT(TsResult)
TsResource_initPathPlus(TsResource *resource, TsMemMgr *memMgr, TS_CONST TsChar *path, TsSize offset,
                       TsSize length, void *fileMgr);


/*****************************************************************************
 *
 *  Intialize a TsResource structure as a memory location.
 *
 *  Parameters:
 *      resource    - [in/out] pointer to resource structure
 *      address     - [in] address of memory-mapped file
 *      length      - [in] length of memory-mapped file in bytes.
 *
 *  Return value:
 *      TsResult
 *
 *  <GROUP resource>
 */
TS_EXPORT(TsResult)
TsResource_initMem(TsResource *resource, void *address, TsSize length);


/*****************************************************************************
 *
 *  Deinitializes the TsResource.
 *
 *  Description:
 *      Frees any memory that has been allocated.
 *      This function should be called when finished with the TsResource.
 *
 *  Parameters:
 *      resource    - [in/out] pointer to resource structure
 *
 *  Return value:
 *      none
 *
 *  <GROUP resource>
 */
TS_EXPORT(void)
TsResource_done(TsResource *resource);


/*****************************************************************************
 *
 *  Compares two TsResource objects for equality.
 *
 *  Parameters:
 *      r1          - [in] pointer to first of two resource structures
 *      r2          - [in] pointer to second of two resource structures
 *
 *  Return value:
 *      TsBool     TRUE if two resources are considered equal, FALSE otherwise
 *
 *  <GROUP resource>
 */
TS_EXPORT(TsBool)
TsResource_isEqual(TS_CONST TsResource *r1, TS_CONST TsResource *r2);


/*****************************************************************************
 *
 *  Copy a TsResource structure
 *
 *  Description:
 *      This function copies the structure including underlying string data.
 *
 *      You must call TsResource_done() when finished with 'dest'
 *      in order to properly clean up this structure.
 *
 *      Do not call this function with any 'dest' resource that has already
 *      been initialized unless you first call TsResource_done with 'dest'.
 *
 *  Parameters:
 *      dest        - [out] pointer to destination resource structure
 *      source      - [in] pointer to source resource structure
 *
 *  Return value:
 *      TsResult
 *
 *  <GROUP resource>
 */
TS_EXPORT(TsResult)
TsResource_copy(TsResource *dest, TS_CONST TsResource *source);


/*****************************************************************************
 *
 *  Set callback information for CFR component handling.
 *
 *  Description:
 *      Calling this function with a valid callback structure enables
 *      CFR component handling. The callback structure contains a "data"
 *      element and several client-defined callback functions.
 *
 *      This call is only required for CFR component handling.
 *      The given callback will be called while loading CFR components.
 *
 *  Parameters:
 *      resource    - [in] TsResource object for which the callback information to be set 
 *      callbacks   - [in] structure that defines the callback information
 *
 *  Return value:
 *      TsResult
 *
 *  <GROUP resource>
 */
TS_EXPORT(TsResult)
TsResource_setFontResourceFromNameCallbacks(TsResource *resource, TS_CONST TsFontResourceFromNameCallbacks *callbacks);


/*****************************************************************************
 *
 *  Get callback information for CFR component handling.
 *
 *  Description:
 *      Returns the CFR component handling callback information.
 *
 *  Parameters:
 *      resource    - [in] TsResource object for which the callback information is needed.
 *      callbacks   - [out] structure that defines the callback information
 *
 *  Return value:
 *      TsResult
 *
 *  <GROUP resource>
 */
TS_EXPORT(TsResult)
TsResource_getFontResourceFromNameCallbacks(TS_CONST TsResource *resource, TsFontResourceFromNameCallbacks *callbacks);

TS_END_HEADER

#endif /* TSRSRC_H */
