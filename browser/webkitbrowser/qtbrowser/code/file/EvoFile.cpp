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
*  File Name           :  Evofile.cpp
*  Author              :  deepjyotis
*
*  Description         :  used for QT file operations
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <pthread.h>

extern "C" {
#include "type.h"
#include "device.h"

#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
/* Middleware specific includes */
#include "apitype.h"
#include "apiofs.h"
#include "apievent.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "ofs.h"
#include "wkmemory.h"
#include "wkdebug.h"
#include "wkmutex.h"
#include "wkstrutil.h"
}

#include "EvoFile.h"
#include "EvoUtils.h"

#define WK_DBG(x) WK_FILE_DBG(x)
#define IS_VALID_HANDLE(x) (x > 0)

/****************************************************************************
*  NOTE : All the implementaion related to BFS, OFS ASync, RES has been
*       commented currently, as we dont have an use case to test as of now
*       While implementing the BFS, RES, OFS Async, these implementaions
*       have to be tested and modified if required.
*
*       Currenlty, in this file only FFS and OFS Sync are tested to
*       support file:///STB_FFS/ and file:/ schemas only
*****************************************************************************/


/*************************** Globals **********************************/


/* Java Script Files needed for STB Centric Functionalities will be added baked
   and converted to binary and will be added as FAT table. This will be refered
   by the applicatons with indentifier "NDS_EXT" like "file:/NDS_EXT/IpInfo.js".
   The file will be opened using the below FAT pointer which will be part of
   wkresourcelis.c file by auto generation while building
*/


extern const FAT wk_filesys[];

static FILE_OP_LIST f_fileOpList[FS_MODULE_MAX];
static FILE_INFO *f_fileInfoHead = NULL;

static void fileAcquiredStatusCallback(OFS_FILE_ACQUIRED_STATUS fileStatus);
static void mainThreadCallback(void* fileStatusData);

/* schema in caps in not being considered, as while checking we will convert it to lower case */
/* static UBYTE f_schemaList[MAX_SCHEMA_LIST][MAX_SCHEMA_SIZE] = {"file:/", "http://", "https://", "dsmcc:/"};*/


/************************* End of Globals *****************************/


/*************************** Forward Declarations **********************************/

static WKFILE_HANDLE FileOpenFFS(char *inFname, int size, WKFILE_MODE inMode);
static WKFILE_STATUS FileReadFFS(FILE_INFO* inFileInfo, void *outBuf, int inLen, int *readBytes);
static WKFILE_STATUS FileWriteFFS(FILE_INFO* inFileInfo, void *inBuf, int inLen, int *writtenBytes);
static int FileSeekFFS(FILE_INFO* inFileInfo, int inOffset, int inOrigin);
static WKFILE_STATUS FileDeleteFFS(char *inFname);
static WKFILE_STATUS     FileCloseFFS(FILE_INFO* inFileInfo);


/* Refers to wk_filesys contents of wkresourcelist.c file */
static WKFILE_HANDLE FileOpenRES(char *inFname, int size, WKFILE_MODE inMode);
static WKFILE_STATUS FileReadRES(FILE_INFO* inFileInfo, void *outBuf, int inLen, int *readBytes);
static WKFILE_STATUS FileWriteRES(FILE_INFO* inFileInfo, void *inBuf, int inLen, int *writtenBytes);
static int FileSeekRES(FILE_INFO* inFileInfo, int inOffset, int inOrigin);
static WKFILE_STATUS FileDeleteRES(char *inFname);
static WKFILE_STATUS FileCloseRES(FILE_INFO* inFileInfo);


#if 0
static WKFILE_HANDLE FileOpenBFS(char *inFname, int size, WKFILE_MODE inMode);
static WKFILE_STATUS FileReadBFS(FILE_INFO* inFileInfo, void *outBuf, int inLen, int *readBytes);
static WKFILE_STATUS FileWriteBFS(FILE_INFO* inFileInfo, void *inBuf, int inLen, int *writtenBytes);
static int FileSeekBFS(FILE_INFO* inFileInfo, int inOffset, int inOrigin);
static WKFILE_STATUS FileDeleteBFS(char *inFname);
static WKFILE_STATUS FileCloseBFS(FILE_INFO* inFileInfo);
#endif

static WKFILE_HANDLE FileOpenOFSSync(char *inFname, int size, WKFILE_MODE inMode);
static WKFILE_STATUS FileReadOFSSync(FILE_INFO* inFileInfo, void *outBuf, int inLen, int *readBytes);
static WKFILE_STATUS FileWriteOFSSync(FILE_INFO* inFileInfo, void *inBuf, int inLen, int *writtenBytes);
static int FileSeekOFSSync(FILE_INFO* inFileInfo, int inOffset, int inOrigin);
static WKFILE_STATUS FileDeleteOFSSync(char *inFname);
static WKFILE_STATUS FileCloseOFSSync(FILE_INFO* inFileInfo);


/* only open read and close are supported */
static WKFILE_HANDLE FileOpenOFSAsync(char *inFname, int size, WKFILE_MODE inMode);
static WKFILE_STATUS FileReadOFSAsync(FILE_INFO* inFileInfo, void *outBuf, int inLen, int *readBytes);
static WKFILE_STATUS FileCloseOFSAsync(FILE_INFO* inFileInfo);


static UBYTE*    GetFileLocationAndModule(UBYTE *fileName, FS_MODULE *module);
static int  SetCurrentOffsetOfFile(FILE_INFO* inFileInfo, int inOffset, int inOrigin);

static STATUS    GetFileOpenModeOFSSync(WKFILE_MODE inMode, UBYTE *openMode, BOOLEAN* fileCreate);

#if 0
static STATUS GetFileOpenModeBFS(WKFILE_MODE inMode, UBYTE *openMode);
#endif

static unsigned int AddFileInfoToList(FILE_INFO* fileInformation);
static void RemoveFileInfoFromList(FILE_INFO* inDataInfo);

static FILE_INFO* LocateFileInfoNode(ULONG fileId);

static OFS_SEEK_MODE getOFSSeekMode(WKFILE_SEEK seekMode);
static char* createFilePathWithScheme(const char* file, const char* scheme);

/*************************** End of Forward Declarations **********************************/

#if 0
STATUS WKFILE_Handler(unsigned long event, void *payload)
{
    STATUS status = OK;
    WK_ENTRY_DBG(("WKFILE_Handler"));
    switch(event)
    {
        case EV_OFS_OBJECT_ACQUIRED:
            WK_DBG(("WKFILE_Handler: EV_OFS_OBJECT_ACQUIRED"));
            status = OFSObjectAcquiredHandler(payload);
            break;

        case EV_OFS_OBJECT_NOT_ACQUIRED:
            WK_DBG(("WKFILE_Handler: EV_OFS_OBJECT_NOT_ACQUIRED"));
            status = OFSObjectNotAcquiredHandler(payload);
            break;

        default:
            status = STATUS_DEFER_DEFAULT;
            break;
    }
    if(OK != status)
    {
        status = STATUS_DEFER_DEFAULT;
    }
    WK_EXIT_DBG(("WKFILE_Handler"));
    return status;
}
#endif

void WKFILE_Initialize(void)
{
    WK_ENTRY_DBG();

    f_fileOpList[FS_MODULE_FFS].openFile   = &FileOpenFFS;
    f_fileOpList[FS_MODULE_FFS].readFile   = &FileReadFFS;
    f_fileOpList[FS_MODULE_FFS].writeFile  = &FileWriteFFS;
    f_fileOpList[FS_MODULE_FFS].seekFile   = &FileSeekFFS;
    f_fileOpList[FS_MODULE_FFS].deleteFile = &FileDeleteFFS;
    f_fileOpList[FS_MODULE_FFS].closeFile  = &FileCloseFFS;


    f_fileOpList[FS_MODULE_RES].openFile   = &FileOpenRES;
    f_fileOpList[FS_MODULE_RES].readFile   = &FileReadRES;
    f_fileOpList[FS_MODULE_RES].writeFile  = &FileWriteRES;
    f_fileOpList[FS_MODULE_RES].seekFile   = &FileSeekRES;
    f_fileOpList[FS_MODULE_RES].deleteFile = &FileDeleteRES;
    f_fileOpList[FS_MODULE_RES].closeFile  = &FileCloseRES;


#if 0
    f_fileOpList[FS_MODULE_BFS].openFile   = &FileOpenBFS;
    f_fileOpList[FS_MODULE_BFS].readFile   = &FileReadBFS;
    f_fileOpList[FS_MODULE_BFS].writeFile  = &FileWriteBFS;
    f_fileOpList[FS_MODULE_BFS].seekFile   = &FileSeekBFS;
    f_fileOpList[FS_MODULE_BFS].deleteFile = &FileDeleteBFS;
    f_fileOpList[FS_MODULE_BFS].closeFile  = &FileCloseBFS;
#endif

    f_fileOpList[FS_MODULE_OFS_SYNC].openFile   = &FileOpenOFSSync;
    f_fileOpList[FS_MODULE_OFS_SYNC].readFile   = &FileReadOFSSync;
    f_fileOpList[FS_MODULE_OFS_SYNC].writeFile  = &FileWriteOFSSync;
    f_fileOpList[FS_MODULE_OFS_SYNC].seekFile   = &FileSeekOFSSync;
    f_fileOpList[FS_MODULE_OFS_SYNC].deleteFile = &FileDeleteOFSSync;
    f_fileOpList[FS_MODULE_OFS_SYNC].closeFile  = &FileCloseOFSSync;

    f_fileOpList[FS_MODULE_OFS_ASYNC].openFile   = &FileOpenOFSAsync;
    f_fileOpList[FS_MODULE_OFS_ASYNC].readFile   = &FileReadOFSAsync;
    f_fileOpList[FS_MODULE_OFS_ASYNC].writeFile  = NULL;
    f_fileOpList[FS_MODULE_OFS_ASYNC].seekFile   = NULL;
    f_fileOpList[FS_MODULE_OFS_ASYNC].deleteFile = NULL;
    f_fileOpList[FS_MODULE_OFS_ASYNC].closeFile  = &FileCloseOFSAsync;

    WK_EXIT_DBG();
    return;
}

WKFILE_STATUS WKFILE_Open(WKFILE_OPEN_PARAMS *openParams, WKFILE_HANDLE *fileHandle)
{
    WKFILE_STATUS status = WKFILE_ERROR;
    FS_MODULE fsModule = FS_MODULE_OFS_SYNC;   /*by default try to get file from OFS module*/
    FILE_INFO *fileInfo = NULL;
    UBYTE* fileName;
    unsigned int ret = 0;

    WK_ENTRY_DBG();

    if (openParams->fileName != NULL) {
        WK_DBG(("inFname [%s], mode [%d]", openParams->fileName, openParams->openMode));
        fileName = GetFileLocationAndModule((UBYTE*)openParams->fileName, &fsModule);
        if (f_fileOpList[fsModule].openFile != NULL) {
            ret  = f_fileOpList[fsModule].openFile((char*)fileName, openParams->fileSize, openParams->openMode);
        }
    }

    if(ret > 0) {
        *fileHandle = (WKFILE_HANDLE) ret;
        fileInfo = (FILE_INFO*)ret;
        fileInfo->callBack = openParams->callBack;
        fileInfo->userData = openParams->data;
        status = WKFILE_OK;
    } else {
        WK_ERROR_DBG(("File open failed for file [%s]", openParams->fileName));
    }

    WK_DBG(("return value [%u]", ret));
    WK_EXIT_DBG();

    return status;
}


WKFILE_STATUS WKFILE_Read(WKFILE_HANDLE fileHandle, unsigned char *buffer, int buffLen, int *readBytes)
{
    WKFILE_STATUS status = WKFILE_ERROR;
    FILE_INFO *fileInfo = NULL;

    WK_ENTRY_DBG();
    WK_DBG(("in_desc [%d], out_buff [0x%x], inLen [%d]", fileHandle, buffer, buffLen));

    if (IS_VALID_HANDLE(fileHandle)) {
        fileInfo = (FILE_INFO *) fileHandle;
        if (fileInfo != NULL) {
            if (f_fileOpList[fileInfo->fsModule].readFile != NULL) {
                status = f_fileOpList[fileInfo->fsModule].readFile(fileInfo, buffer, buffLen, readBytes);
            }
        }
    } else {
        WK_ERROR_DBG(("Invalid file descriptor in input param"));
    }

    WK_DBG(("read bytes [%d]", *readBytes));
    WK_EXIT_DBG();

    return status;
}


WKFILE_STATUS WKFILE_Write(WKFILE_HANDLE fileHandle, unsigned char *buffer, int buffLen, int *writeBytes)
{
    FILE_INFO *fileInfo = NULL;
    WKFILE_STATUS status = WKFILE_ERROR;

    WK_ENTRY_DBG();
    WK_DBG(("in_desc [%d], inBuf [0x%x], inLen [%d]", fileHandle, buffer, buffLen));

    if (IS_VALID_HANDLE(fileHandle)) {
        fileInfo = (FILE_INFO *)fileHandle;
        if (fileInfo != NULL) {
            if (f_fileOpList[fileInfo->fsModule].writeFile != NULL) {
                status = f_fileOpList[fileInfo->fsModule].writeFile(fileInfo, buffer, buffLen, writeBytes);
            }
        }
    } else {
        WK_ERROR_DBG(("Invalid file descriptor in input param"));
    }

    WK_DBG(("return value [%d]", status));

    WK_EXIT_DBG();
    return status;
}



WKFILE_STATUS WKFILE_Close(WKFILE_HANDLE fileHandle)
{
    FILE_INFO *fileInfo = NULL;
    WKFILE_STATUS status = WKFILE_ERROR;

    WK_ENTRY_DBG();
    WK_DBG(("in_desc [%d]", fileHandle));

    if (IS_VALID_HANDLE(fileHandle)) {
        fileInfo = (FILE_INFO *)fileHandle;
        if (fileInfo != NULL) {
            if (f_fileOpList[fileInfo->fsModule].closeFile != NULL) {
                status = f_fileOpList[fileInfo->fsModule].closeFile(fileInfo);
            }
        }
    } else {
        WK_ERROR_DBG(("Invalid file descriptor in input param"));
    }

    WK_EXIT_DBG();

    return status;
}

int WKFILE_Seek(WKFILE_HANDLE fileHandle, int inOffset, int inOrigin)
{
    FILE_INFO *fileInfo = NULL;
    int ret = -1;

    WK_ENTRY_DBG();
    WK_DBG(("in_desc [%d], inOffset [%d], inOrigin [%d]", fileHandle, inOffset, inOrigin));

    if (IS_VALID_HANDLE(fileHandle)) {
        fileInfo = (FILE_INFO *)fileHandle;
        if (fileInfo != NULL) {
            if (f_fileOpList[fileInfo->fsModule].seekFile != NULL) {
                ret = f_fileOpList[fileInfo->fsModule].seekFile(fileInfo, inOffset, inOrigin);
            }
        }
    } else {
        WK_ERROR_DBG(("Invalid file descriptor in input param"));
    }

    WK_DBG(("return value [%d]", ret));

    WK_EXIT_DBG();
    return ret;
}


WKFILE_STATUS WKFILE_Delete(const char *inFname)
{
    WKFILE_STATUS status = WKFILE_ERROR;
    FS_MODULE fsModule = FS_MODULE_OFS_SYNC;   /*by default try to get file from OFS module*/
    UBYTE * fileName = NULL;

    WK_ENTRY_DBG();
    WK_DBG(("inFname [%s]", inFname));

    if (inFname != NULL) {
        fileName = GetFileLocationAndModule((UBYTE*)inFname, &fsModule);
        if (f_fileOpList[fsModule].deleteFile != NULL) {
            status = f_fileOpList[fsModule].deleteFile((char*)fileName);
        }
    } else {
        WK_ERROR_DBG(("Invalid input param"));
    }

    WK_DBG(("return value [%d]", status));

    WK_EXIT_DBG();
    return status;
}

WKFILE_STATUS WKFILE_GetSize(WKFILE_HANDLE fileHandle, unsigned int *fileSize)
{
    FILE_INFO *fileInfo = NULL;
    WKFILE_STATUS status = WKFILE_ERROR;

    WK_ENTRY_DBG();

    WK_DBG(("in_desc [%d]", fileHandle));

    if (IS_VALID_HANDLE(fileHandle)) {
        fileInfo = (FILE_INFO *)fileHandle;
        if (fileInfo != NULL) {
            *fileSize = fileInfo->fileSize;
            status = WKFILE_OK;
        }
    } else {
        WK_ERROR_DBG(("Invalid file descriptor in input param"));
    }

    WK_DBG(("return value [%d]", *fileSize));

    WK_EXIT_DBG();
    return status;
}


WKFILE_STATUS WKFILE_GetAvailableBytes(WKFILE_HANDLE fileHandle, unsigned int *availableBytes)
{
    FILE_INFO *fileInfo = NULL;
    WKFILE_STATUS status = WKFILE_ERROR;

    WK_ENTRY_DBG();
    WK_DBG(("in_desc [%d]", fileHandle));

    if (IS_VALID_HANDLE(fileHandle)) {
        fileInfo = (FILE_INFO *)fileHandle;
        if (fileInfo != NULL) {
            *availableBytes = fileInfo->fileSize - fileInfo->currentOffset;
            status = WKFILE_OK;
        }
    } else {
        WK_ERROR_DBG(("Invalid file descriptor in input param"));
    }

    WK_DBG(("o/p value [%d]", *availableBytes));

    WK_EXIT_DBG();
    return status;
}

WKFILE_DATA_STATUS  WKFILE_GetDataRef(WKFILE_HANDLE fileHandle, unsigned char **data, unsigned long *len)
{
    WKFILE_DATA_STATUS ret = WKFILE_DATA_STATUS_ERROR;
    FILE_INFO *fileInfo = NULL;

    WK_ENTRY_DBG();
    WK_DBG(("in_desc [%d], data [0x%x], len [0x%x]", fileHandle, data, len));

    if ((IS_VALID_HANDLE(fileHandle)) && (data != NULL) && (len != NULL)) {
        fileInfo = (FILE_INFO *)fileHandle;
        if (fileInfo->fsModule == FS_MODULE_OFS_ASYNC) {
            if (fileInfo->ofsObjStatus == OFS_OBJECT_ACQUIRED) {
                ret = WKFILE_DATA_STATUS_OK;
                *data = fileInfo->fileStartBuf;
                *len = fileInfo->fileSize;
            } else if (fileInfo->ofsObjStatus == OFS_OBJECT_NOT_ACQUIRED) {
                ret = WKFILE_DATA_STATUS_NOT_ACQUIRED;
            } else if (fileInfo->ofsObjStatus == OFS_OBJECT_ACQUIRE_REQUEST_INITIATED) {
                ret = WKFILE_DATA_STATUS_ACQUIRING;
            } else {
                WK_ERROR_DBG(("FILE_DATA_STATUS_ERROR"));
                ret = WKFILE_DATA_STATUS_ERROR;
            }
        } else {
            ret = WKFILE_DATA_STATUS_READ;
        }
    } else {
        WK_ERROR_DBG(("Invalid file descriptor in input param"));
        ret = WKFILE_DATA_STATUS_INVALID_FILE_DESCRIPTOR;
    }

    WK_DBG(("return value [%d]", ret));

    WK_EXIT_DBG();
    return ret;
}


void WKFILE_Finalize(void)
{

    WK_ENTRY_DBG();

    while (f_fileInfoHead != NULL) {
        f_fileOpList[f_fileInfoHead->fsModule].closeFile(f_fileInfoHead);
    }

    f_fileOpList[FS_MODULE_OFS_SYNC].openFile   = NULL;
    f_fileOpList[FS_MODULE_OFS_SYNC].readFile   = NULL;
    f_fileOpList[FS_MODULE_OFS_SYNC].writeFile  = NULL;
    f_fileOpList[FS_MODULE_OFS_SYNC].seekFile   = NULL;
    f_fileOpList[FS_MODULE_OFS_SYNC].deleteFile = NULL;
    f_fileOpList[FS_MODULE_OFS_SYNC].closeFile  = NULL;

    f_fileOpList[FS_MODULE_OFS_ASYNC].openFile   = NULL;
    f_fileOpList[FS_MODULE_OFS_ASYNC].readFile   = NULL;
    f_fileOpList[FS_MODULE_OFS_ASYNC].writeFile  = NULL;
    f_fileOpList[FS_MODULE_OFS_ASYNC].seekFile   = NULL;
    f_fileOpList[FS_MODULE_OFS_ASYNC].deleteFile = NULL;
    f_fileOpList[FS_MODULE_OFS_ASYNC].closeFile  = NULL;

    f_fileOpList[FS_MODULE_FFS].openFile   = NULL;
    f_fileOpList[FS_MODULE_FFS].readFile   = NULL;
    f_fileOpList[FS_MODULE_FFS].writeFile  = NULL;
    f_fileOpList[FS_MODULE_FFS].seekFile   = NULL;
    f_fileOpList[FS_MODULE_FFS].deleteFile = NULL;
    f_fileOpList[FS_MODULE_FFS].closeFile  = NULL;

    f_fileOpList[FS_MODULE_RES].openFile   = NULL;
    f_fileOpList[FS_MODULE_RES].readFile   = NULL;
    f_fileOpList[FS_MODULE_RES].writeFile  = NULL;
    f_fileOpList[FS_MODULE_RES].seekFile   = NULL;
    f_fileOpList[FS_MODULE_RES].deleteFile = NULL;
    f_fileOpList[FS_MODULE_RES].closeFile  = NULL;

#if 0
    f_fileOpList[FS_MODULE_BFS].openFile   = NULL;
    f_fileOpList[FS_MODULE_BFS].readFile   = NULL;
    f_fileOpList[FS_MODULE_BFS].writeFile  = NULL;
    f_fileOpList[FS_MODULE_BFS].seekFile   = NULL;
    f_fileOpList[FS_MODULE_BFS].deleteFile = NULL;
    f_fileOpList[FS_MODULE_BFS].closeFile  = NULL;
#endif

    WK_EXIT_DBG();
    return;
}

static unsigned int AddFileInfoToList(FILE_INFO* fileInformation)
{
    unsigned int ret = 0;
    FILE_INFO *currentHeadNode;

    currentHeadNode = f_fileInfoHead;
    f_fileInfoHead = (FILE_INFO*) WKMEMORY_Malloc(sizeof(FILE_INFO));

    if (f_fileInfoHead != NULL) {
        f_fileInfoHead->fileId        = fileInformation->fileId;
        f_fileInfoHead->ofsObjStatus = fileInformation->ofsObjStatus;
        f_fileInfoHead->fileSize      = fileInformation->fileSize;
        f_fileInfoHead->fileStartBuf = fileInformation->fileStartBuf;
        f_fileInfoHead->currentOffset = 0;
        f_fileInfoHead->fsModule      = fileInformation->fsModule;
        f_fileInfoHead->previous  = NULL;
        f_fileInfoHead->next      = currentHeadNode;
        if(currentHeadNode != NULL) {
            currentHeadNode->previous = f_fileInfoHead;
        }
        WK_DBG(("Added node succesfully"));
        ret = (unsigned int) f_fileInfoHead;
    } else {
        f_fileInfoHead = currentHeadNode;
        WK_ERROR_DBG(("Unable to Allocate memory"));
    }
    return ret;
}

static void RemoveFileInfoFromList(FILE_INFO* inDataInfo)
{

    if (inDataInfo == f_fileInfoHead) {
        f_fileInfoHead = inDataInfo->next;
        if (f_fileInfoHead != NULL) {
            f_fileInfoHead->previous = NULL;
        }
    } else {
        inDataInfo->previous->next = inDataInfo->next;
        if (inDataInfo->next != NULL) {
            inDataInfo->next->previous = inDataInfo->previous;
        }
    }

    WK_DBG(("Removed node succesfully"));
    WKMEMORY_Free(inDataInfo);
}

static FILE_INFO* LocateFileInfoNode(ULONG fileId)
{
    FILE_INFO* nodeFound = NULL;
    FILE_INFO* node = f_fileInfoHead;

    while(node) {
        /* check contents only if type is OFS obect info */
        if (node->fsModule == FS_MODULE_OFS_ASYNC) {
           if (node->fileId == fileId) {
               /* node found */
               WK_DBG(("Node is found"));
               nodeFound = node;
               break;
           }
        }
        node = node->next;
    }

    return nodeFound;
}

/*****************************************************************************
 * GetFileLocationAndModule()
 * This function find the file system module & absolute URL
 * param [in] fileName :  name of file.
 * param [in] FS_MODULE * :  module type
 * return :  UBYTE *  file URL.
 *****************************************************************************/
static UBYTE* GetFileLocationAndModule(UBYTE *fileName, FS_MODULE *module)
{
    int  startLoc = 0;

    /* first remove the begining '/' */
    if (fileName[startLoc] == '/') {
        startLoc++;
    }

    if (strncmp((char*)&fileName[startLoc], BFS_IDENTIFIER, BFS_IDENTIFIER_LEN) == 0) {
        *module = FS_MODULE_BFS;
        startLoc += BFS_IDENTIFIER_LEN + 1; /* +1 has added for '/'*/
    } else if (strncmp((char*)&fileName[startLoc], FFS_IDENTIFIER, FFS_IDENTIFIER_LEN) == 0) {
        *module = FS_MODULE_FFS;
        startLoc += FFS_IDENTIFIER_LEN + 1; /* +1 has added for '/'*/
    } else if (strncmp((char*)&fileName[startLoc], RES_IDENTIFIER, RES_IDENTIFIER_LEN) == 0) {
        *module = FS_MODULE_RES;
        startLoc += RES_IDENTIFIER_LEN;
    } else if ((strncmp((char*)&fileName[startLoc], DVB_LOWER_CASE_IDENTIFIER, DVB_IDENTIFIER_LEN) == 0) ||
               (strncmp((char*)&fileName[startLoc], DVB_UPPER_CASE_IDENTIFIER, DVB_IDENTIFIER_LEN) == 0)) {
        *module = FS_MODULE_OFS_ASYNC;
    } else if ((strncmp((char*)&fileName[startLoc], DSMCC_LOWER_CASE_IDENTIFIER, DSMCC_IDENTIFIER_LEN) == 0) ||
               (strncmp((char*)&fileName[startLoc], DSMCC_UPPER_CASE_IDENTIFIER, DSMCC_IDENTIFIER_LEN) == 0)) {
        *module = FS_MODULE_OFS_ASYNC;
    } else if ((strncmp((char*)&fileName[startLoc], HTTP_LOWER_CASE_IDENTIFIER, HTTP_IDENTIFIER_LEN) == 0) ||
               (strncmp((char*)&fileName[startLoc], HTTP_UPPER_CASE_IDENTIFIER, HTTP_IDENTIFIER_LEN) == 0)) {
        *module = FS_MODULE_OFS_ASYNC;
    } else if ((strncmp((char*)&fileName[startLoc], HTTPS_LOWER_CASE_IDENTIFIER, HTTPS_IDENTIFIER_LEN) == 0) ||
               (strncmp((char*)&fileName[startLoc], HTTPS_UPPER_CASE_IDENTIFIER, HTTPS_IDENTIFIER_LEN) == 0)) {
        *module = FS_MODULE_OFS_ASYNC;
    } else if ((strncmp((char*)&fileName[startLoc], FILE_IDENTIFIER, FILE_IDENTIFIER_LEN) == 0)) {
        *module = FS_MODULE_OFS_SYNC;
        startLoc += FILE_IDENTIFIER_LEN;
    }

    WK_DBG(("Returning file name as [%s], module [%d]", (fileName + startLoc), *module));
    return &fileName[startLoc];
}


/*****************************************************************************
 * FileOpenFFS()
 * Open the file using FFS
 * Please see the detail discription in slimFileOpenPeer
 *****************************************************************************/

static WKFILE_HANDLE FileOpenFFS(char *inFname, int size, WKFILE_MODE inMode)
{
    unsigned int   ret       =  0;
    BOOLEAN    create    = FALSE;
    STATUS status;
    OBJ_TAG objTag = (OBJ_TAG)-1;
    UBYTE fileOpenMode[FILE_OPEN_MODE_SIZE] = {0};

    status = GetFileOpenModeOFSSync(inMode, fileOpenMode, &create);
    if(status == OK) {
        char* filePath = createFilePathWithScheme(inFname, FFS_FILE_SCHEMA);
        if (filePath != NULL) {
            status = ENGAPIOfsObjectOpen((UBYTE*)filePath, fileOpenMode, size, &objTag);
            if (status == OK) {
                FILE_INFO fileInformation;
                OFS_OBJECT_ATTRIBUTES objectAttributes;
                status = ENGAPIOfsGetObjectAttributes((UBYTE*)filePath, &objectAttributes);
                if(status == OK) {
                    fileInformation.fileId = objTag;
                    fileInformation.fileStartBuf = NULL;
                    // FIXME: We don't use file size greater than 32-bit as of now?
                    fileInformation.fileSize = objectAttributes.object_size.data[0];
                    fileInformation.fsModule = FS_MODULE_FFS;
                    fileInformation.ofsObjStatus = OFS_OBJECT_ACQUIRED;

                    ret = AddFileInfoToList(&fileInformation);
                    if(ret == 0) {
                        ENGAPIOfsObjectClose(objTag);
                        WK_ERROR_DBG(("AddFileInfoToList has failed"));
                    }
                }
            }

            WKMEMORY_Free(filePath);
        }
    }

    if (status == ERR_OFS_OBJECT_NOT_FOUND) {
        ret = 0;
        WK_ERROR_DBG(("File Not found [%#x]", status));
    }

    return ret;
}

/*****************************************************************************
 * FileOpenOFSSync()
 * Open the file using OFS
 * Please see the detail discription in slimFileOpenPeer
 *****************************************************************************/
static WKFILE_HANDLE FileOpenOFSSync(char *inFname, int size, WKFILE_MODE inMode)
{
    STATUS status;
    UBYTE fileOpenMode[FILE_OPEN_MODE_SIZE] = {0};
    unsigned int ret  = 0;
    BOOLEAN   fileCreate      = FALSE;
    UBYTE     *fileStartBuf  = NULL;
    ULONG     fileSize        = 0;
    OBJ_TAG   fileId = 0;
    FILE_INFO fileInformation;

    status = GetFileOpenModeOFSSync(inMode, fileOpenMode, &fileCreate);
    if(status == OK) {
        char* filePath = createFilePathWithScheme(inFname, FILE_SCHEMA);
        if (filePath != NULL) {
            status = ENGAPIOfsObjectOpenSync((UBYTE*)filePath, fileOpenMode, &fileStartBuf, &fileSize, &fileId);
            WKMEMORY_Free(filePath);
        } else {
            status = ERROR;
            WK_ERROR_DBG(("Unable to split the file [%s] - WKMEMORY_Malloc Failed", inFname));
        }

        if (status == OK) {
            fileInformation.fileId = fileId;
            fileInformation.fileStartBuf = fileStartBuf;
            fileInformation.fileSize = fileSize;
            fileInformation.fsModule = FS_MODULE_OFS_SYNC;
            fileInformation.ofsObjStatus = OFS_OBJECT_ACQUIRED;
            ret = AddFileInfoToList(&fileInformation);
            if(ret == 0) {
                WK_ERROR_DBG(("AddFileInfoToList has failed"));
                ENGAPIOfsObjectClose(fileId);
            }
        } else {
            WK_ERROR_DBG(("ENGAPIOfsObjectOpen Sync failed"));
        }
    }

    return  ret;
}

static void mainThreadCallback(void* fileStatus)
{
    FILE_INFO* node;
    OFS_FILE_ACQUIRED_STATUS *fileStatusData = static_cast<OFS_FILE_ACQUIRED_STATUS*>(fileStatus);

    if (fileStatusData) {
        node = LocateFileInfoNode(fileStatusData->object_tag);

        if (node) {
            node->fileSize = fileStatusData->size;
            switch(fileStatusData->status) {
                case OFS_FILE_OBJECT_ACQUIRED:
                    node->ofsObjStatus = OFS_OBJECT_ACQUIRED;
                    if (node->callBack) {
                        node->callBack(node->userData, WKFILE_OK);
                    }

                    WK_DBG(("OFS_FILE_OBJECT_ACQUIRED: node [0x%x] node->callBack [0x%x]", node, node->callBack));
                    break;

                case OFS_FILE_OBJECT_NOT_ACQUIRED:
                    node->ofsObjStatus = OFS_OBJECT_NOT_ACQUIRED;
                    if (node->callBack) {
                        node->callBack(node->userData, WKFILE_ERROR);
                    }

                    WK_DBG(("OFS_OBJECT_NOT_ACQUIRED: node [0x%x] node->callBack [0x%x]", node, node->callBack));
                    break;

                default:
                    WK_DBG(("Flow should not come here"));
                    break;
            }
        }
        else {
            WK_ERROR_DBG(("Node not found in the list"));
        }

        WKMEMORY_Free(fileStatusData);
    }
}

static void fileAcquiredStatusCallback(OFS_FILE_ACQUIRED_STATUS fileStatus)
{
    OFS_FILE_ACQUIRED_STATUS* fileStatusData = (OFS_FILE_ACQUIRED_STATUS*) WKMEMORY_Malloc(sizeof(OFS_FILE_ACQUIRED_STATUS));

    if (fileStatusData) {
        fileStatusData->object_tag = fileStatus.object_tag;
        fileStatusData->size = fileStatus.size;
        fileStatusData->status = fileStatus.status;
        EvoUtils::callOnMainThread(mainThreadCallback,  static_cast<void*>(fileStatusData));
    }
}

/*****************************************************************************
 * FileOpenOFSAsync()
 * Open the file using OFS
 * Please see the detail discription in slimFileOpenPeer
 *****************************************************************************/
static WKFILE_HANDLE FileOpenOFSAsync(char *inFname, int size, WKFILE_MODE inMode)
{

    STATUS status = ERROR;
    FILE_INFO fileInformation;
    OBJ_TAG objTag = 0;
    unsigned int retVal = 0;
    UBYTE fileOpenMode[FILE_OPEN_MODE_SIZE] = {OFS_FILE_OPEN_MODE_READ};

    WK_DBG(("FileOpenOFSAsync: url is [%s]", inFname));

    /* Register for objct acquired/not acquired notification callback each time dvb url request comes
       because IDL also registers for it and who ever registers at the end will get the notification
    */
    ENGAPIOfsRegisterClient(fileAcquiredStatusCallback);

    status = ENGAPIOfsObjectOpen((UBYTE*)inFname, fileOpenMode, size, &objTag);
    //ENGAPIOfsObjectOpen returns STATUS_ASYNCHRONOUS for dsmcc/dvb and for other operations OK
    if (status == STATUS_ASYNCHRONOUS) {
        fileInformation.fileId = objTag;
        fileInformation.fileStartBuf = NULL;
        fileInformation.fileSize = 0;
        fileInformation.fsModule = FS_MODULE_OFS_ASYNC;
        fileInformation.ofsObjStatus = OFS_OBJECT_ACQUIRE_REQUEST_INITIATED;
        retVal = AddFileInfoToList(&fileInformation);
        if (retVal == 0) {
             WK_ERROR_DBG(("FileOpenOFSAsync: AddFileInfoToList has failed"));
        }
    } else {
        WK_ERROR_DBG(("FileOpenOFSAsync: ENGAPIOfsObjectOpen failed Status<%d>", status));
        retVal = 0;
    }
    return retVal;
}

#if 0
/*****************************************************************************
 * FileOpenBFS()
 * Open the file using BFS
 * Please see the detail discription in slimFileOpenPeer
 *****************************************************************************/
static WKFILE_HANDLE FileOpenBFS(char *inFname, int size, WKFILE_MODE inMode)
{
    STATUS status        = ERROR;
    UBYTE fileOpenMode[FILE_OPEN_MODE_SIZE] = {0};
    UBYTE *fileName     = NULL;
    int ret         = -1;
    ULONG fileId        = 0;
    ULONG fileSize      = 0;
    ULONG len            = 0;
    FILE_INFO fileInformation;

    status = GetFileOpenModeBFS(inMode, fileOpenMode);
    if(status == OK)
    {
        APIStrLen((UBYTE *)inFname, (USHORT *)&len);
        fileName = (UBYTE*) WKMEMORY_Malloc(len + BFS_FILE_SCHEMA_LEN);
        if(fileName != NULL)
        {
            memset(fileName, 0, (len + BFS_FILE_SCHEMA_LEN));
            APIStrCpy(fileName, (UBYTE*)BFS_FILE_SCHEMA);
            APIStrCat(fileName, inFname);
            status = APIOfsObjectOpen(fileName, fileOpenMode, fileSize, &fileId);
            WKMEMORY_FreePtr(&fileName);
            fileName = NULL;
        }
        else
        {
            status = ERROR;
            WK_ERROR_DBG(("FileOpenBFS: Memory alloction failed"));
        }

       if(status == OK)
       {
           fileInformation.fileId = fileId;
           fileInformation.fileStartBuf = NULL;
           fileInformation.fileSize = fileSize;
           fileInformation.fsModule = FS_MODULE_BFS;
           fileInformation.ofsObjStatus = OFS_OBJECT_ACQUIRED;

           ret = AddFileInfoToList(&fileInformation);
           if(ret == -1)
           {
               WK_ERROR_DBG(("FileOpenBFS: AddFileInfoToList failed"));
               APIOfsObjectClose(fileId);
           }
       }
       else
       {
           WK_ERROR_DBG(("FileOpenBFS: APIOfsObjectOpen failed status[%d]", status));
       }
   }
   else
   {
        WK_ERROR_DBG(("FileOpenBFS: GetFileOpenModeBFS failed status[%d]", status));
   }
   return (WKFILE_HANDLE) ret;
}
#endif


/*****************************************************************************
 * FileOpenRES()
 * Open the file using NDS_EXT
 *****************************************************************************/
static WKFILE_HANDLE FileOpenRES(char *inFname, int size, WKFILE_MODE inMode)
{
    BOOLEAN isSameName = FALSE;
    USHORT fileIndex = 0;
    unsigned int fileId = 0;
    FILE_INFO fileInformation;

    while (wk_filesys[fileIndex].file_start != NULL) {
        WKSTRUTIL_APIStrCmp(wk_filesys[fileIndex].filename, (UBYTE*)inFname, &isSameName);
        if (isSameName == TRUE) {
            fileInformation.fileId = fileIndex;
            fileInformation.fileStartBuf = (UBYTE*) wk_filesys[fileIndex].file_start;
            fileInformation.fileSize = wk_filesys[fileIndex].file_length;
            fileInformation.fsModule = FS_MODULE_RES;
            fileInformation.ofsObjStatus = OFS_OBJECT_STATUS_NOT_APPLICABLE;
            fileId = AddFileInfoToList(&fileInformation);
            break;
        }
        fileIndex++;
    }

    return fileId;
}



static WKFILE_STATUS FileReadFFS(FILE_INFO* inFileInfo, void *outBuf, int inLen, int *readBytes)
{
    STATUS status;
    WKFILE_STATUS ret = WKFILE_ERROR;
    ULONG readLength = 0;

    status = ENGAPIOfsObjectReadData((OBJ_TAG)inFileInfo->fileId, (UBYTE*)outBuf, inLen, TRUE, &readLength);
    if (status == OK) {
       *readBytes = (int)readLength;
        ret = WKFILE_OK;
    } else if (status == ERR_OFS_END_OF_FILE) {
        *readBytes = 0;
        ret = WKFILE_EOF;
    } else {
        *readBytes = -1;
        WK_ERROR_DBG(("Error in file reading status [%#x]", status));
    }

    return ret;
}


static WKFILE_STATUS FileReadOFSSync(FILE_INFO* inFileInfo, void *outBuf, int inLen, int *readBytes)
{
    int    readLength     =   -1;
    WKFILE_STATUS status = WKFILE_ERROR;

    if ((inFileInfo->fileSize - inFileInfo->currentOffset) < (unsigned long)inLen) {
        readLength = inFileInfo->fileSize - inFileInfo->currentOffset;
    } else {
      readLength = inLen;
    }

    if (readLength > 0) {
        memcpy(outBuf, inFileInfo->fileStartBuf + inFileInfo->currentOffset , readLength);
        inFileInfo->currentOffset += readLength;
        status = WKFILE_OK;
    }

    if (readLength == 0) {
        status = WKFILE_EOF;
    }
    *readBytes = readLength;

    return status;
}

static WKFILE_STATUS FileReadOFSAsync(FILE_INFO* inFileInfo, void *outBuf, int inLen, int *readBytes)
{
    STATUS status;
    WKFILE_STATUS ret = WKFILE_ERROR;
    ULONG dataSize = 0;
    ULONG currentOffset = 0;
    ULONG bytesRemaining = 0;

    /* First check the status of the object */
    switch (inFileInfo->ofsObjStatus) {

        case OFS_OBJECT_ACQUIRED:
            dataSize = inFileInfo->fileSize;
            currentOffset = inFileInfo->currentOffset;
            bytesRemaining = dataSize - currentOffset;

            if (bytesRemaining) {
                // if max bytes (inLen) is greater than or equal to bytes remaining to read
                if ((unsigned long)inLen >= bytesRemaining) {
                    inLen = bytesRemaining;
                }
                status = ENGAPIOfsObjectReadData((OBJ_TAG) inFileInfo->fileId, (UBYTE*)outBuf, inLen, FALSE, (ULONG*)readBytes);
                if (status == OK) {
                    inFileInfo->currentOffset += *readBytes;
                    ret = WKFILE_OK;
                } else {
                    *readBytes = 0;
                    WK_ERROR_DBG(("Error in file reading status [%#x]", status));
                }

            } else {
                WK_DBG(("bytes_remaining is Zero"));
                *readBytes = -1;
                ret = WKFILE_EOF;
            }
            break;

        case OFS_OBJECT_ACQUIRE_REQUEST_INITIATED:
            *readBytes = 0;
            ret = WKFILE_NOT_READY;
            break;

        case OFS_OBJECT_NOT_ACQUIRED:
        default:
            WK_ERROR_DBG(("FileReadOFSAsync: OFS_OBJECT_NOT_ACQUIRED or default"));
            break;
    }
    WK_DBG(("FileReadOFSAsync: readBytes = %d", *readBytes));
    return ret;
}

#if 0
static WKFILE_STATUS FileReadBFS(FILE_INFO* inFileInfo, void *outBuf, int inLen, int *readBytes)
{
    STATUS status        = ERROR;
    WKFILE_STATUS ret = WKFILE_ERROR;
    ULONG readLength = 0;

    if((inFileInfo != NULL) && (inFileInfo->fileId))
    {
        status = APIOfsObjectReadData(inFileInfo->fileId, (UBYTE*)outBuf, inLen, TRUE, &readLength);
        if(status == OK)
        {
            *readBytes = (int) readLength;
            ret = WKFILE_OK;
        }
        else if(status == ERR_OFS_END_OF_FILE)
        {
            *readBytes = 0;
            ret = WKFILE_EOF;
        }
        else
        {
            *readBytes = -1;
            WK_ERROR_DBG(("FileReadBFS: APIOfsObjectReadData failed status[%d]", status));
        }
    }
    else
    {
        WK_ERROR_DBG(("FileReadBFS: Invalid File "));
    }
    WK_DBG(("FileReadBFS: readLength = %d", ret));
    return ret;
}
#endif

static WKFILE_STATUS FileReadRES(FILE_INFO* inFileInfo, void *outBuf, int inLen, int *readBytes)
{
    WKFILE_STATUS status = WKFILE_ERROR;
    int readLength = -1;

    if ((inFileInfo->fileSize - inFileInfo->currentOffset) < (unsigned long)inLen) {
        readLength = inFileInfo->fileSize - inFileInfo->currentOffset;
    } else {
        readLength = inLen;
    }

    if (readLength > 0) {
        memcpy(outBuf, inFileInfo->fileStartBuf + inFileInfo->currentOffset , readLength);
        inFileInfo->currentOffset += readLength;
        status = WKFILE_OK;
    }

    if (readLength == 0) {
        status = WKFILE_EOF;
    }

    *readBytes = readLength;

    return status;
}

static WKFILE_STATUS FileWriteFFS(FILE_INFO* inFileInfo, void *inBuf, int inLen, int *writtenBytes)
{
    STATUS status;
    WKFILE_STATUS ret = WKFILE_ERROR;
    ULONG bytesWritten = 0;

    status = ENGAPIOfsObjectWriteData((OBJ_TAG)inFileInfo->fileId, (const UBYTE*)inBuf, inLen, TRUE, &bytesWritten);
    if (status == OK) {
        *writtenBytes = (int)bytesWritten;
        ret = WKFILE_OK;
    } else {
        WK_ERROR_DBG(("Error in file writing status [%#x]", status));
        *writtenBytes = 0;
    }

    return ret;
}

static WKFILE_STATUS FileWriteOFSSync(FILE_INFO* inFileInfo, void *inBuf, int inLen, int *writtenBytes)
{
    WK_ERROR_DBG(("NOT SUPPORTED"));
    /* Currently this feature is not supported by Core*/
    return WKFILE_ERROR;
}

#if 0
static WKFILE_STATUS FileWriteBFS(FILE_INFO* inFileInfo, void *inBuf, int inLen, int *writtenBytes)
{
    STATUS status         = ERROR;
    WKFILE_STATUS ret = WKFILE_ERROR;
    ULONG write_length = 0;

    *writtenBytes = -1;
    if((inFileInfo != NULL) && (inFileInfo->fileId))
    {
        status = APIOfsObjectWriteData(inFileInfo->fileId, (const UBYTE *)inBuf, inLen, TRUE, &write_length);
        if(status == OK)
        {
            *writtenBytes = (int)write_length;
            ret = WKFILE_OK;
        }
        else
        {
            WK_ERROR_DBG(("FileWriteBFS: APIOfsObjectWriteData failed status[%d]", status));
        }
    }
    else
    {
        WK_ERROR_DBG(("FileWriteBFS: Invalid File"));
    }
    WK_DBG(("FileWriteBFS: write_length = %d", ret ));
    return ret;
}
#endif


static WKFILE_STATUS FileWriteRES(FILE_INFO* inFileInfo, void *inBuf, int inLen, int *writtenBytes)
{
    return WKFILE_ERROR;
}

static int FileSeekFFS(FILE_INFO* inFileInfo, int inOffset, int inOrigin)
{
    MW_LONG64 offset;
    WKFILE_STATUS ret;
    STATUS status;

    offset.data[0] = inOffset;
    offset.data[1] = 0;
    status = ENGAPIOfsObjectSeek((OBJ_TAG)inFileInfo->fileId, getOFSSeekMode((WKFILE_SEEK)inOrigin), &offset);

    if (status == OK) {
        ret = WKFILE_OK;
    } else {
        ret = WKFILE_ERROR;
    }

    return ret;
}

static int FileSeekOFSSync(FILE_INFO* inFileInfo, int inOffset, int inOrigin)
{
    WKFILE_STATUS status = WKFILE_ERROR;

    if (0 == SetCurrentOffsetOfFile(inFileInfo, inOffset, inOrigin)) {
        status = WKFILE_OK;
    }

    return status;
}

#if 0
static int FileSeekBFS(FILE_INFO* inFileInfo, int inOffset, int inOrigin)
{
    STATUS status           = ERROR;
    int ret            = -1;
    OFS_SEEK_MODE seek_type = OFS_SEEK_SET;
    MW_LONG64 offset = {{0}};

    if((inFileInfo != NULL) && (inFileInfo->fileId))
    {
        switch(inOrigin)
        {
            case WKFILE_SEEK_SET:
                seek_type = OFS_SEEK_SET;
                break;
            case WKFILE_SEEK_CUR:
                seek_type = OFS_SEEK_CURRENT;
                break;
            case WKFILE_SEEK_END:
                seek_type = OFS_SEEK_END;
                break;
            default:
                ret = -1;
                break;
        }

        offset.data[0] = (LONG)inOffset;

        status = APIOfsObjectSeek(inFileInfo->fileId, seek_type, &offset);
        if(status == OK)
        {
            ret = inOffset;
        }
        else
        {
            WK_ERROR_DBG(("FileSeekBFS: APIOfsObjectSeek failed status[%d]", status));
        }
    }
    WK_DBG(("FileSeekBFS:ret: %d", ret));
    return ret;
}
#endif


static int FileSeekRES(FILE_INFO* inFileInfo, int inOffset, int inOrigin)
{
    int ret = -1;
    ret = SetCurrentOffsetOfFile(inFileInfo, inOffset, inOrigin);
    return ret;
}

static WKFILE_STATUS FileDeleteFFS(char *inFname)
{
    STATUS status;
    WKFILE_STATUS ret = WKFILE_ERROR;
    char* filePath;

    filePath = createFilePathWithScheme(inFname, FFS_FILE_SCHEMA);
    if (filePath) {
        WK_DBG(("Delete File [%s] ",filePath));
        status = ENGAPIOfsObjectRemove((UBYTE*)filePath);
        if (status == OK) {
           ret = WKFILE_OK;
        } else if (status == ERR_OFS_OBJECT_NOT_FOUND) {
            ret = WKFILE_FILE_NOT_FOUND;
        } else {
            ret = WKFILE_ERROR;
            WK_ERROR_DBG(("ENGAPIOfsObjectRemove failed  status[%#x]", status));
        }
        WKMEMORY_Free(filePath);
    }

    return ret;
}

static WKFILE_STATUS FileDeleteOFSSync(char *inFname)
{
    return WKFILE_ERROR;
}

#if 0
static WKFILE_STATUS FileDeleteBFS(char *inFname)
{
    STATUS status        = ERROR;
    USHORT  len           = 0;
    WKFILE_STATUS ret     = WKFILE_ERROR;
    UBYTE *fileName     = NULL;

    APIStrLen((const UBYTE *)inFname, &len);
    fileName = (UBYTE*) WKMEMORY_Malloc(len + BFS_FILE_SCHEMA_LEN);

    if(fileName != NULL)
    {
         memset(fileName, 0, (len + BFS_FILE_SCHEMA_LEN));
         APIStrCpy(fileName, (UBYTE*)BFS_FILE_SCHEMA);
         APIStrCat(fileName, inFname);
         status = APIOfsObjectRemove(fileName);
         WKMEMORY_FreePtr(&fileName);
         fileName = NULL;
         if(status == OK)
         {
            ret = WKFILE_OK;
         }
         else
         {
            WK_ERROR_DBG(("FileDeleteBFS: APIOfsObjectRemove failed status[%d], status"));
         }
    }
    else
    {
        status = ERROR;
        WK_ERROR_DBG(("FileDeleteBFS: Memory alloction failed"));
    }
    WK_DBG(("FileDeleteBFS: ret = %d", ret));
    return ret;
}
#endif


static WKFILE_STATUS FileDeleteRES(char *inFname)
{
    return WKFILE_ERROR;
}


static WKFILE_STATUS FileCloseFFS(FILE_INFO* inFileInfo)
{
    WKFILE_STATUS ret;
    STATUS status;
    status = ENGAPIOfsObjectClose((OBJ_TAG)inFileInfo->fileId);
    if (status == OK) {
        ret = WKFILE_OK;
    } else {
        ret = WKFILE_ERROR;
    }

    RemoveFileInfoFromList(inFileInfo);
    return ret;
}

static WKFILE_STATUS FileCloseOFSSync(FILE_INFO* inFileInfo)
{
    WKFILE_STATUS ret;
    STATUS status;
    status = ENGAPIOfsObjectClose((OBJ_TAG)inFileInfo->fileId);
    if (status == OK) {
        ret = WKFILE_OK;
    } else {
        ret = WKFILE_ERROR;
    }

    RemoveFileInfoFromList(inFileInfo);
    return ret;

}

static WKFILE_STATUS FileCloseOFSAsync(FILE_INFO* inFileInfo)
{
    WKFILE_STATUS ret;
    STATUS status;
    status = ENGAPIOfsObjectClose((OBJ_TAG)inFileInfo->fileId);
    if (status == OK) {
        ret = WKFILE_OK;
    } else {
        ret = WKFILE_ERROR;
    }

    RemoveFileInfoFromList(inFileInfo);
    return ret;

}

static WKFILE_STATUS FileCloseRES(FILE_INFO* inFileInfo)
{
    RemoveFileInfoFromList(inFileInfo);
    return WKFILE_OK;
}

static STATUS GetFileOpenModeOFSSync(WKFILE_MODE inMode, UBYTE *openMode, BOOLEAN* fileCreate)
{
    STATUS status = OK;

    *fileCreate = FALSE;

    switch(inMode & (WKFILE_MODE_RD | WKFILE_MODE_WR | WKFILE_MODE_RDWR)) {

        case WKFILE_MODE_RD:
            WKSTRUTIL_APIStrCpy(openMode, (UBYTE*)OFS_FILE_OPEN_MODE_READ);
            break;

        case WKFILE_MODE_WR:
            WKSTRUTIL_APIStrCpy(openMode, (UBYTE*)OFS_FILE_OPEN_MODE_WRITE);
            break;

        case WKFILE_MODE_RDWR:
            WKSTRUTIL_APIStrCpy(openMode, (UBYTE*)OFS_FILE_OPEN_MODE_READ_WRITE);
            break;

        default:
            /*invalid acces mode : error*/
            WKSTRUTIL_APIStrCpy(openMode, (UBYTE*)OFS_FILE_OPEN_MODE_NONE);
            status = ERROR;
            break;
    }

    switch ( inMode & ( WKFILE_MODE_CREATE | WKFILE_MODE_TRUNCATE | WKFILE_MODE_EXCLUSIVE ) ) {

        case WKFILE_MODE_CREATE:
            /* If TRUE, the file is created.  If a file
             * already exists with the same name error FFS_ERR_FILE_EXISTS is
             * generated..Ok but does it open the file anyway? :P
             */
            *fileCreate = TRUE;
            break;

        case WKFILE_MODE_CREATE | WKFILE_MODE_TRUNCATE:

            /* if file doesnot exists create a new one
            *  if it exists, open it and set the size to Zero!
            */
            *fileCreate = TRUE;
            break;


        case WKFILE_MODE_TRUNCATE:
            /* create   : If FALSE, the file must already exist
            *           otherwise the error FFS_ERR_FILE_NOT_FOUND is
            *           generated.
            */
            *fileCreate = FALSE;
            /* if file exists, open the file and set the size to zero */
            /*Currently this is not supported by OFS*/
            WKSTRUTIL_APIStrCpy(openMode, (UBYTE*)OFS_FILE_OPEN_MODE_NONE);
            break;

        case WKFILE_MODE_CREATE  | WKFILE_MODE_EXCLUSIVE:
        case WKFILE_MODE_CREATE | WKFILE_MODE_TRUNCATE | WKFILE_MODE_EXCLUSIVE:
            *fileCreate = FALSE;
            /*Currently this is not supported by OFS i.e. read - write */
            WKSTRUTIL_APIStrCpy(openMode, (UBYTE*)OFS_FILE_OPEN_MODE_NONE);
            break;

        default:
            *fileCreate = FALSE;
            break;
    }

    return status ;
}

#if 0
static STATUS GetFileOpenModeBFS(WKFILE_MODE inMode, UBYTE *openMode)
{
    STATUS status = OK;

    switch(inMode & (WKFILE_MODE_RD | WKFILE_MODE_WR | WKFILE_MODE_RDWR))
    {
        case WKFILE_MODE_RD:
             APIStrCpy(openMode, (UBYTE*)BFS_FILE_OPEN_MODE_READ);
             break;
        case WKFILE_MODE_WR:
             APIStrCpy(openMode, (UBYTE*)BFS_FILE_OPEN_MODE_WRITE);
             break;
        case WKFILE_MODE_RDWR:
             APIStrCpy(openMode, (UBYTE*)BFS_FILE_OPEN_MODE_READ_WRITE);
             break;
        default:
             status = ERROR; /*invalid access mode*/
             break;
    }

    switch (inMode & (BFS_FILE_CREATE_W_MODE | BFS_FILE_CREATE_RW_MODE | BFS_FILE_CREATE_W_TRUNCATE_MODE))
    {
        case BFS_FILE_CREATE_W_MODE:
             APIStrCpy(openMode, (UBYTE*)BFS_FILE_OPEN_MODE_WRITE);
             break;
        case BFS_FILE_CREATE_RW_MODE:
             APIStrCpy(openMode, (UBYTE*)BFS_FILE_OPEN_MODE_WRITE_FROM_BEGINNING);
             break;
        case BFS_FILE_CREATE_W_TRUNCATE_MODE:
             APIStrCpy(openMode, (UBYTE*)BFS_FILE_OPEN_MODE_WRITE);
             break;
        default:
             break;

    }
    WK_DBG(("GetFileOpenModeBFS: GetFileOpenModeBFS status = %d", status));
    return status ;
}
#endif


static int SetCurrentOffsetOfFile(FILE_INFO* inFileInfo, int inOffset, int inOrigin)
{
    int ret    = -1;

    switch (inOrigin) {

        case WKFILE_SEEK_SET:
        if (inOffset >= 0 && (unsigned long)inOffset <= inFileInfo->fileSize) {
            inFileInfo->currentOffset = inOffset;
                ret = 0;
            }
            break;

        case WKFILE_SEEK_CUR:
        if (inOffset >= 0) {
            if ((inOffset + inFileInfo->currentOffset) <= inFileInfo->fileSize ) {
                inFileInfo->currentOffset += inOffset;
                    ret = 0;
                }
            } else {
            if ((inOffset + inFileInfo->currentOffset) > 0) {
                inFileInfo->currentOffset += inOffset;
                    ret = 0;
                }
            }
            break;

        case WKFILE_SEEK_END:
        if (inOffset < 0) {
            if (( inOffset + inFileInfo->fileSize) > 0) {
                inFileInfo->currentOffset = inFileInfo->fileSize + inOffset;
                    ret = 0;
                }
            }
            break;

        default:
            ret = -1;
            break;
    }
    return ret;
}

static OFS_SEEK_MODE getOFSSeekMode(WKFILE_SEEK seekMode)
{
    OFS_SEEK_MODE ofsSeekMode = OFS_SEEK_SET;

    if (seekMode == WKFILE_SEEK_SET) {
        ofsSeekMode = OFS_SEEK_SET;
    } else if (seekMode == WKFILE_SEEK_CUR) {
        ofsSeekMode = OFS_SEEK_CURRENT;
    } else if (seekMode == WKFILE_SEEK_END){
        ofsSeekMode = OFS_SEEK_END;
    } else {
        WK_ERROR_DBG(("Control Shouldn't reach here!!"));
    }

    return ofsSeekMode;
}

static char* createFilePathWithScheme(const char* file, const char* scheme)
{
    /* "//" authority path "?" query "#" fragment */
    /* Ex file:///C:/test/sunspider/sunspider-results.html?{"3d-cube":[407],"3d-morph":[344],"3d-raytrace":[422]} */
    /* File name may contain page parameters "?" as input */
    /* in that case the file name has to be split before opening */

    int filePathLength = strlen(scheme) + 1;
    const char* queryStringStart = strchr(file, '?');
    char* filePath;
    if (queryStringStart) {
        /* Omit all chars after '?' */
        filePathLength += (queryStringStart - file);
    } else {
        filePathLength += strlen(file);
    }

    filePath = (char*) WKMEMORY_Malloc(filePathLength);
    if (filePath) {
        snprintf(filePath, filePathLength, "%s%s", scheme, file);
    }

    return filePath;
}
