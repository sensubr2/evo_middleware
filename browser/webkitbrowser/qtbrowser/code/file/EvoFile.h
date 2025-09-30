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
*  Project Name        :  Evo Browser
*  Task/Module Name    :  Evo File
*  File Name           :  EvoFile.h
*  Author              :  deepjyotis
*
*  Description         :  used for qt file operations
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _EVOFILE_H_
#define _EVOFILE_H_


/* DEFINES */

#define COOKIE_SAVE_FILE_NAME ("/STB_FFS/cookies.dat")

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
#define OFS_FILE_OPEN_MODE_READ_WRITE ("w+")
#define OFS_FILE_OPEN_MODE_NONE  ("")

/*File modes for BFS open API*/
#define FILE_OPEN_MODE_SIZE                     (3)
#define BFS_FILE_OPEN_MODE_READ                 ("r")
#define BFS_FILE_OPEN_MODE_WRITE                ("w")
#define BFS_FILE_OPEN_MODE_READ_WRITE           ("r+")
#define BFS_FILE_OPEN_MODE_WRITE_FROM_BEGINNING ("w+")
#define BFS_FILE_CREATE_W_MODE                  (WKFILE_MODE_CREATE | WKFILE_MODE_WR)
#define BFS_FILE_CREATE_RW_MODE                 (WKFILE_MODE_CREATE | WKFILE_MODE_RDWR)
#define BFS_FILE_CREATE_W_TRUNCATE_MODE         (WKFILE_MODE_CREATE | WKFILE_MODE_WR | WKFILE_MODE_TRUNCATE)


#define FFS_FILE_SCHEMA_LEN      (7)
#define FFS_FILE_SCHEMA          ("ffs://")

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

#define FILE_OPEN_ERROR           (-1)
#define FILE_OPEN_ERROR_NOT_FOUND (-2)

/* END OF DEFINES */

/* TYPEDEFS */

typedef enum _WKFILE_STATUS {
    WKFILE_OK,
    WKFILE_ERROR,
    WKFILE_FILE_NOT_FOUND,
    WKFILE_NOT_READY,
    WKFILE_EOF
} WKFILE_STATUS;


typedef unsigned int   WKFILE_HANDLE;
typedef void (*WKFILE_Callback)(void*, WKFILE_STATUS);

typedef enum _WKFILE_SEEK {
    WKFILE_SEEK_SET,
    WKFILE_SEEK_CUR,
    WKFILE_SEEK_END
}WKFILE_SEEK;

typedef enum _WKFILE_MODE {
    WKFILE_MODE_RD = 0x01,
    WKFILE_MODE_WR = 0x02,
    WKFILE_MODE_RDWR = 0x04,
    WKFILE_MODE_CREATE = 0x08,
    WKFILE_MODE_TRUNCATE = 0x10,
    WKFILE_MODE_EXCLUSIVE = 0x20
} WKFILE_MODE;

typedef enum _WKFILE_DATA_STATUS
{
    WKFILE_DATA_STATUS_OK,
    WKFILE_DATA_STATUS_READ,
    WKFILE_DATA_STATUS_DATA_NOT_AVAILABLE,
    WKFILE_DATA_STATUS_ACQUIRING,
    WKFILE_DATA_STATUS_ACQUIRED,
    WKFILE_DATA_STATUS_NOT_ACQUIRED,
    WKFILE_DATA_STATUS_INVALID_FILE_DESCRIPTOR,
    WKFILE_DATA_STATUS_ERROR
}WKFILE_DATA_STATUS;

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


typedef struct _FILE_INFO
{
    unsigned long  fileId;         /* file discriptor or object tag (OBJ_TAG is typedef-ed as ULONG) */
    unsigned long  currentOffset;  /* current offset of file for reading the file */
    unsigned char *fileStartBuf;
    unsigned long  fileSize;
    OFS_OBJECT_ACQUIRE_STATUS ofsObjStatus;
    FS_MODULE fsModule;
    WKFILE_Callback callBack;
    void *userData;
    struct _FILE_INFO *previous;
    struct _FILE_INFO *next;
}FILE_INFO;


typedef WKFILE_HANDLE (*FPTRFileOpen)(char* , int, WKFILE_MODE);
typedef WKFILE_STATUS (*FPTRFileRead)(FILE_INFO* , void *, int, int*);
typedef WKFILE_STATUS (*FPTRFileWrite)(FILE_INFO* , void *, int, int*);
typedef int (*FPTRFileSeek)(FILE_INFO*, int, int);
typedef WKFILE_STATUS (*FPTRFileDelete)(char *);
typedef WKFILE_STATUS     (*FPTRFileClose)(FILE_INFO*);

typedef struct _FILE_OP_LIST
{
    FPTRFileOpen openFile;      /* file open operation*/
    FPTRFileRead readFile;      /* file read operation*/
    FPTRFileWrite writeFile;    /* file write operation*/
    FPTRFileSeek seekFile;      /*file seek opration*/
    FPTRFileDelete deleteFile;  /*file delete operation*/
    FPTRFileClose closeFile;    /* file close operation*/
} FILE_OP_LIST;

typedef struct _WKFILE_OPEN_PARAMS
{
    const char *fileName;
    WKFILE_MODE openMode;
    int fileSize;
    WKFILE_Callback callBack;
    void* data;
}WKFILE_OPEN_PARAMS;



/* END OF TYPEDEFS */

void WKFILE_Initialize(void);
void WKFILE_Finalize(void);
WKFILE_STATUS WKFILE_Open(WKFILE_OPEN_PARAMS *openParams, WKFILE_HANDLE *fileHandle);
WKFILE_STATUS WKFILE_Read(WKFILE_HANDLE fileHandle, unsigned char *buffer, int buffLen, int *readBytes);
WKFILE_STATUS WKFILE_Write(WKFILE_HANDLE fileHandle, unsigned char *buffer, int buffLen, int *writeBytes);
WKFILE_STATUS WKFILE_Close(WKFILE_HANDLE fileHandle);
WKFILE_STATUS WKFILE_GetSize(WKFILE_HANDLE fileHandle, unsigned int *fileSize);
WKFILE_STATUS WKFILE_GetAvailableBytes(WKFILE_HANDLE fileHandle, unsigned int *availableBytes);
int WKFILE_Seek(WKFILE_HANDLE fileHandle,  int inOffset,  int inOrigin);
WKFILE_STATUS WKFILE_Delete(const char *inFname);
WKFILE_DATA_STATUS  WKFILE_GetDataRef(WKFILE_HANDLE fileHandle, unsigned char **data, unsigned long *len);

/*****************************************************************************
* Function Name :   WKFILE_Handler
* Description   :   Interface for file related handling events.
* Parameters    :   _in_ ULONG event - event name
*                   _in_ void *payload - event payload
* Changes       :
* Returns       :  STATUS - return status
*****************************************************************************/
WKFILE_STATUS WKFILE_Handler(unsigned long event, void *payload);


#endif // _EVOFILE_H_
