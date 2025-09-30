/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  NetFront File
*  File Name           :  nffile.h
*  Author              :  deepjyotis
*
*  Description         :  used for netfront file operations
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef NFFILE_H_
#define NFFILE_H_

#define FILE_OPEN_ERROR           (-1)
#define FILE_OPEN_ERROR_NOT_FOUND (-2)
#define FFS_IDENTIFIER          ("STB_FFS")
#define FFS_IDENTIFIER_LEN      (7)

#define RES_IDENTIFIER          ("NDS_EXT")
#define RES_IDENTIFIER_LEN      (7)

#define BFS_IDENTIFIER          ("STB_BFS")
#define BFS_IDENTIFIER_LEN      (7)

#define DSMCC_LOWER_CASE_IDENTIFIER ("dsmcc:/")
#define DSMCC_UPPER_CASE_IDENTIFIER ("DSMCC:/")
#define DSMCC_IDENTIFIER_LEN    (7)

#define DVB_LOWER_CASE_IDENTIFIER ("dvb://")
#define DVB_UPPER_CASE_IDENTIFIER ("DVB://")
#define DVB_IDENTIFIER_LEN      (6)

#define HTTP_LOWER_CASE_IDENTIFIER ("http://")
#define HTTP_UPPER_CASE_IDENTIFIER ("HTTP://")
#define HTTP_IDENTIFIER_LEN     (7)

#define HTTPS_LOWER_CASE_IDENTIFIER ("https://")
#define HTTPS_UPPER_CASE_IDENTIFIER ("HTTPS://")
#define HTTPS_IDENTIFIER_LEN    (8)

#define FILE_IDENTIFIER         ("file:/")
#define FILE_IDENTIFIER_LEN     (6)

#define FILE_IDENTIFIER_EXT     ("file:///")
#define FILE_IDENTIFIER_EXT_LEN (8)


#define MAX_SCHEMA_SIZE (15)
#define MAX_SCHEMA_LIST (4)

/* File mode for OFS sync API */
#define OFS_FILE_OPEN_MODE_READ  ("r")

/* Currently this feature is not supported by Core */
/* This mode is used for returning the error to netfront support read write but
 * current OFS API doesn't support it.
 */
#define OFS_FILE_OPEN_MODE_WRITE ("w")
#define OFS_FILE_OPEN_MODE_NONE  ("")

/*File modes for BFS open API*/
#define FILE_OPEN_MODE_SIZE                     (3)
#define BFS_FILE_OPEN_MODE_READ                 ("r")
#define BFS_FILE_OPEN_MODE_WRITE                ("w")
#define BFS_FILE_OPEN_MODE_READ_WRITE           ("r+")
#define BFS_FILE_OPEN_MODE_WRITE_FROM_BEGINNING ("w+")
#define BFS_FILE_CREATE_W_MODE                  (SLIM_STREAM_CREATE | SLIM_STREAM_WRITE)
#define BFS_FILE_CREATE_RW_MODE                 (SLIM_STREAM_CREATE | SLIM_STREAM_READWRITE)
#define BFS_FILE_CREATE_W_TRUNCATE_MODE         (SLIM_STREAM_CREATE | SLIM_STREAM_WRITE | SLIM_STREAM_TRUNCATE)


/* BFS file schema */
#define BFS_FILE_SCHEMA_LEN      (10)
#define BFS_FILE_SCHEMA          ("bfs://b://")

#ifdef _WIN32
#define FILE_SCHEMA              ("file:///")
#define FILE_SCHEMA_LEN          (9)   /* 8 is size of file:/// + 1 for string termination character*/
#else
#define FILE_SCHEMA              ("file:/")
#define FILE_SCHEMA_LEN          (7)   /* 6 is size of file:/ + 1 for string termination character*/
#endif


typedef enum _FS_MODULE
{
    FS_MODULE_FFS,
    FS_MODULE_RES,
    FS_MODULE_BFS,
    FS_MODULE_OFS_SYNC,
    FS_MODULE_OFS_ASYNC,
    FS_MODULE_MAX
} FS_MODULE;


typedef enum _OFS_OBJECT_ACQUIRE_STATUS {
    OFS_OBJECT_STATUS_NOT_APPLICABLE = -2,
    OFS_OBJECT_NOT_ACQUIRED = -1,
    OFS_OBJECT_ACQUIRE_REQUEST_INITIATED,
    OFS_OBJECT_ACQUIRED
}OFS_OBJECT_ACQUIRE_STATUS;


typedef enum _FILE_DATA_STATUS
{
    FILE_DATA_STATUS_OK,
    FILE_DATA_STATUS_READ,
    FILE_DATA_STATUS_DATA_NOT_AVAILABLE,
    FILE_DATA_STATUS_ACQUIRING,
    FILE_DATA_STATUS_ACQUIRED,
    FILE_DATA_STATUS_NOT_ACQUIRED,
    FILE_DATA_STATUS_INVALID_FILE_DESCRIPTOR,
    FILE_DATA_STATUS_ERROR
}FILE_DATA_STATUS;

typedef STATUS (*NFFile_Callback)(void*, BOOLEAN);

typedef struct _FILE_INFO
{
    ULONG  file_id;         /* file discriptor or object tag (OBJ_TAG is typedef-ed as ULONG) */
    ULONG  current_offset;  /* current offset of file for reading the file */
    UBYTE *file_start_buf;
    ULONG  file_size;
    OFS_OBJECT_ACQUIRE_STATUS ofs_obj_status;
    FS_MODULE fs_module;
    NFFile_Callback callback;
    void *meta_data;
    struct _FILE_INFO *previous;
    struct _FILE_INFO *next;
}FILE_INFO;


typedef slim_int (*FPTRFileOpen)(slim_char* , slim_int );
typedef slim_int (*FPTRFileRead)(FILE_INFO* , void *, slim_int );
typedef slim_int (*FPTRFileWrite)(FILE_INFO* , void *, slim_int );
typedef slim_int (*FPTRFileSeek)(FILE_INFO*, slim_int, slim_int);
typedef slim_int (*FPTRFileDelete)(slim_char *);
typedef void     (*FPTRFileClose)(FILE_INFO*);

typedef struct _FILE_OP_LIST
{
    FPTRFileOpen open;      /* file open operation*/
    FPTRFileRead read;      /* file read operation*/
    FPTRFileWrite write;    /* file write operation*/
    FPTRFileSeek seek;      /*file seek opration*/
    FPTRFileDelete delete;  /*file delete operation*/
    FPTRFileClose close;    /* file close operation*/
} FILE_OP_LIST;



/*****************************************************************************
* Function Name :   NFFILE_Initialize
* Description   :   To initialize the NFFILE module.
* Parameters    :   void
* Changes       :
* Returns       :   void
*****************************************************************************/
void NFFILE_Initialize(void);

/*****************************************************************************
* Function Name :   NFFILE_Finalize
* Description   :   To finalize the NFFILE module.
* Parameters    :   void
* Changes       :
* Returns       :   void
*****************************************************************************/
void NFFILE_Finalize(void);

/*****************************************************************************
* Function Name :   NFFILE_Open
* Description   :   Interface for file open.
* Parameters    :   _in_ slim_char *in_fname - file name
*                   _in_ slim_int   in_flag  - open mode
*                   _in_ NFFile_Callback callback - Callback for ASYNC open calls
*                   _in_ void* meta_data - meta data information if any.
* Changes       :
* Returns       :   slim_int - file identifier.
*****************************************************************************/
slim_int NFFILE_Open(slim_char *in_fname,  slim_int in_flag, NFFile_Callback callback, void* meta_data);

/*****************************************************************************
* Function Name :   NFFILE_Read
* Description   :   Interface for file read.
* Parameters    :   _in_ slim_int in_desc - file identifier.
*                   _out_ void *out_buf - Read Buffer
*                   _in_ slim_int in_len - Buffer length
* Changes       :
* Returns       :  slim_int - no of bytes read.
*****************************************************************************/
slim_int NFFILE_Read(slim_int in_desc,  void *out_buf,  slim_int in_len);

/*****************************************************************************
* Function Name :   NFFILE_Write
* Description   :   Interface for file write.
* Parameters    :   _in_ slim_int in_desc - file identifier.
*                   _out_ void *out_buf - Write Buffer
*                   _in_ slim_int in_len - Buffer length
* Changes       :
* Returns       :  slim_int - no of bytes written.
*****************************************************************************/
slim_int NFFILE_Write(slim_int in_desc,  void *in_buf,  slim_int in_len);

/*****************************************************************************
* Function Name :   NFFILE_Close
* Description   :   Interface for file close.
* Parameters    :   _in_ slim_int in_desc - file identifier
* Changes       :
* Returns       :   void
*****************************************************************************/
void NFFILE_Close(slim_int in_desc);

/*****************************************************************************
* Function Name :   NFFILE_Seek
* Description   :   Interface for file seek.
* Parameters    :   _in_ slim_int in_desc - file identifier.
*                   _in_ slim_int in_offset - offset to seek
*                   _in_ slim_int in_origin - seek position
* Changes       :
* Returns       :  slim_int - return status.
*****************************************************************************/
slim_int NFFILE_Seek(slim_int in_desc,  slim_int in_offset,  slim_int in_origin);

/*****************************************************************************
* Function Name :   NFFILE_Delete
* Description   :   Interface for file delete.
* Parameters    :   _in_ slim_char in_fname - file name
* Changes       :
* Returns       :   slim_int - return status
*****************************************************************************/
slim_int NFFILE_Delete(slim_char *in_fname);

/*****************************************************************************
* Function Name :   NFFILE_GetSize
* Description   :   Interface for getting file size.
* Parameters    :   _in_ slim_int in_desc - file identifier.
* Changes       :
* Returns       :  slim_int - file size
*****************************************************************************/
slim_int NFFILE_GetSize(slim_int in_desc);

/*****************************************************************************
* Function Name :   NFFILE_GetDataRef
* Description   :   Interface for getting data reference.
* Parameters    :   _in_ slim_int in_desc - file identifier.
*                   _out_ UBYTE** data - data
*                   _out_ ULONG len - data length
* Changes       :
* Returns       :  FILE_DATA_STATUS - return status.
*****************************************************************************/
FILE_DATA_STATUS  NFFILE_GetDataRef(slim_int in_desc, UBYTE **data, ULONG *len);

/*****************************************************************************
* Function Name :   NFFILE_Handler
* Description   :   Interface for file related handling events.
* Parameters    :   _in_ ULONG event - event name
*                   _in_ void *payload - event payload
* Changes       :
* Returns       :  STATUS - return status
*****************************************************************************/
STATUS NFFILE_Handler(ULONG event, void *payload);

/*****************************************************************************
* Function Name :   NFFILE_CreateAbsoluteSrcURL
* Description   :   Interface to create the absolute URL based on relative.
* Parameters    :   _in_  UBYTE *src - source url
*                   _in_  UBYTE *url_str - pane URL 
*					 _out_ UBYTE *dst - out put url
* Changes       :
* Returns       :  void - return 
*****************************************************************************/
STATUS NFFILE_CreateAbsoluteSrcURL(UBYTE *dst,  USHORT dst_size, UBYTE *src, UBYTE *url_str);

/*****************************************************************************
* Function Name :   NFFILE_IsAbsoluteSrcURL
* Description   :   Interface to know if url is absolute or relative.
* Parameters    :   
*                   _in_  UBYTE *url_str - source url
*                   
* Changes       :
* Returns       :  BOOLEAN - return 
*****************************************************************************/
BOOLEAN NFFILE_IsAbsoluteSrcURL(UBYTE *url_str);

#endif // NFFILE_H_
