// XExpSerialCom.cpp: implementation of the XExpSerialCom class.
//
//////////////////////////////////////////////////////////////////////

//#include "stdafx.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h> 
#include <malloc.h>
#include <engine.h>
#include <porting.h>
#include <PC2IRD.h>
#include <FileTransferEngine.h>
#include <XExpSerialCom.h>


#define XTVFS_FILE_TYPE_NONE         0
#define XTVFS_FILE_TYPE_DATA_WRITE   1
#define XTVFS_FILE_TYPE_DATA_READ    2
#define XTVFS_FILE_TYPE_STREAM_READ  3
#define XTVFS_FILE_TYPE_STREAM_WRITE 4


static int gIRDResponse;

// temp defines
#define IRD_OK      0
#define IRD_ERROR   1


#define TRANS_NULL     0x0000
#define TRANS_FIRST    0x1000
#define TRANS_MID      0x2000
#define TRANS_LAST     0x4000


#define APP_ID_FILETRANSFER     4

#define TF_OPEN_CONNECTION      501
#define TF_CLOSE_CONNECTION     502
#define TF_OPEN_READ            503
#define TF_CREATE_WRITE         504
#define TF_CLOSE_READ           505
#define TF_CLOSE_WRITE          506
#define TF_FILE_WRITE           507
#define TF_FILE_READ_START      508
#define TF_GET_FIRST            509
#define TF_GET_NEXT             510
#define TF_GET_DONE             511
#define TF_GET_INFO             512
#define TF_RMDIR                513
#define TF_DELETE               514
#define TF_RENAME               515
#define TF_MKDIR                516

#define TF_ACK                  550
#define TF_DIR_INFO             551
#define TF_FILE_INFO            552
#define TF_FILE_SEND            553




#define FT_DOT                  1
#define FT_DOTDOT               2
#define FT_FILE                 3
#define FT_FOLDER               4

#define FOLDER_ITEM_SIZE        24
#define MAX_ITEMS_IN_PATH       200

//NDS_OS_MAIN_FUNCTION			SerialFileTransferringTask;
//unsigned long					SerialFileTransferring_handle;


int SendLongMessageToIRD(XULONG length,XULONG add1,XUCHAR *data,char synchronize);
unsigned long ctol (char *arg, int length);
void          ltoc (unsigned long in, unsigned char *out);





//char   gCopyBuffer[10240];
//unsigned int gCopyBuffer_read;
//unsigned int gCopyBuffer_write;




//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

XExpSerialCom::XExpSerialCom()
{
    m_isOpenConnection      = false; 
    m_FileReadOpen          = false;
    m_FileWriteOpen         = true;

	m_WorkingDirObject.numOfItems    = 0;
	m_WorkingDirObject.nextItem      = 0;
	m_WorkingDirObject.parentPath[0] = 0;
}

XExpSerialCom::~XExpSerialCom()
{

}


// Initialization functions
int XExpSerialCom::FSOpenConnection(void* param)
{
	
	int BUFSIZE=100;
	int i=0;
    int iCount = 0;
	int DriveNum = 1;
    int res;
	int deviceNumber;
    XUCHAR  msg[MSG_LEN];
	XULONG  dwRet;
	char Buffer[100];
    memset(msg,0,MSG_LEN);

	ltoc((unsigned long) param,&msg[0]); 

	if (m_isOpenConnection == false)
	{
        /* Send message to IRD */
        res = SendMessageToIRD(APP_ID_FILETRANSFER,4,TF_OPEN_CONNECTION,0,msg,1,3000);
        /* Get result */    
        if ((msg[0] != IRD_OK) || (res ==1))
		{
			m_isOpenConnection=false;
			return XEXP_ERROR;
		}
		else
		{
			m_isOpenConnection=true;
		}

		dwRet = GetCurrentDirectory(BUFSIZE, Buffer);
		strcat(Buffer,"\\config.ini");
		deviceNumber=GetPrivateProfileInt("Devices Config", "Drive_Number",/*default*/ 1,Buffer);
		if(deviceNumber>1)
		{

		// set Drive logical name
		sprintf(&m_logicalDrivesName[0][0],"A:\\");
			sprintf(&m_logicalDrivesName[1][0],"B:\\");        
			// set number of logical drives
			m_logicalDrivesCount = 2;//Tomer it was 1 before
		}
		else
		{
			// set Drive logical name
			sprintf(&m_logicalDrivesName[0][0],"A:\\");
			m_logicalDrivesCount = 1;//Tomer it was 1 before
		}
        
	}
	return XEXP_OK;
}

int XExpSerialCom::FSClose()
{
    XUCHAR  msg[MSG_LEN];
    int res;

    memset(msg,0,MSG_LEN);

    // Check if HDD is open
    if (!m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

    /* Send message to IRD */
    res = SendMessageToIRD(APP_ID_FILETRANSFER,0,TF_CLOSE_CONNECTION,0,msg,1);
    if ((msg[0] == IRD_OK) || res == 1)
	{
		m_isOpenConnection = false;
	}
  
	return XEXP_OK;
}


// Tree exploration functions
int XExpSerialCom::GetFirst(const char* Path,xFileInfo* fileInfo)
{
	int res;
    int last = 0;
    int i;
    XUCHAR msg[XTVFS_MAX_PATH]= {0};
    char   buffer[FOLDER_ITEM_SIZE];
    int    out_size;
   	
    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

    // Check if the path is not too long
    if (strlen(Path)>=XTVFS_MAX_PATH)
    {
        return XEXP_ERROR;
    }

    // loose the 'const'
	memcpy(msg,Path,strlen(Path)+1);
	
	/* Set Null-Terminator */
	msg[strlen(Path)] = 0;


    DirObject *WorkingDirObject        = (DirObject*)malloc(sizeof(DirObject)); 
	
	WorkingDirObject->nextItem   = 0;
	WorkingDirObject->numOfItems = 0;
	

    // Reset buffer
    StartTransfer(BUFFER_ID_DIR_INFO);

    /* Send message to IRD */
    res = SendLongMessageToIRD(strlen((char*)msg)+1,TF_GET_FIRST,msg,0);
    /* Get result */
    //if ((msg[0] != IRD_OK) || (res == 1))
	//{
	//	return XEXP_ERROR;
	//}

/*   Folder item
 *   ---------------------------------------------------------------
 *   |0 (13 bytes) 12|13 (4 bytes) 16|17 (4 bytes)  20|21 (1 -byte)|
 *   ---------------------------------------------------------------
 *   | FILENAME 8.3  |File Size High | File Size Low  | File Type  |
 *   ---------------------------------------------------------------
 */
    i=0;
    while (i<MAX_ITEMS_IN_PATH)
    {
        // Read from Communication Buffer, filename length
        if (ReadDataLength(BUFFER_ID_DIR_INFO,buffer,FOLDER_ITEM_SIZE,&out_size) != 0)
        {
            // nothing else to read
            break;
        }
        
        // Set FileName
        memcpy (WorkingDirObject->fileInfo[i].szFileName,&buffer[0],15);
        WorkingDirObject->fileInfo[i].szFileName[12] = 0;

        // Set File-size High
        WorkingDirObject->fileInfo[i].fsHigh = ctol(&buffer[15],4);

        // Set File-size Low
        WorkingDirObject->fileInfo[i].fsLow = ctol(&buffer[19],4);

        int type = 0;
        // Set File Type
        switch(buffer[23])
        {
        case FT_FOLDER:
            WorkingDirObject->fileInfo[i].xfType = XF_TYPE_FOLDER;
        	break;
        case FT_FILE:
            WorkingDirObject->fileInfo[i].xfType = XF_TYPE_FILE;
        	break;
        case FT_DOT:
            WorkingDirObject->fileInfo[i].xfType = XF_TYPE_NONE;
            break;
        case FT_DOTDOT:
            WorkingDirObject->fileInfo[i].xfType = XF_TYPE_DOTS;
            break;
        default:
            break;
        }
        
        // Set File status 
        WorkingDirObject->fileInfo[i].xfStatus = XF_STATUS_CLOSE;

        WorkingDirObject->numOfItems++;

        i++;
    }

    // Reset Buffer
    EndTransfer(BUFFER_ID_DIR_INFO);

    // Set Parent Dir
    _snprintf(WorkingDirObject->parentPath,(strlen(Path)-3),Path); // remove the *.*
    WorkingDirObject->parentPath[strlen(Path)-3] = 0; // add null terminator

    // set next item - first item
    WorkingDirObject->nextItem = 0;

	// if there is no items in the folder - error
	if (WorkingDirObject->numOfItems == 0)
	{
		// Set out parameters
		fileInfo->pContext = 0;
		fileInfo->pData    = 0;

		if (WorkingDirObject != 0)
			free (WorkingDirObject);

		return XEXP_ERROR;
	}

    // Set out parameters
    fileInfo->pContext = (void*)WorkingDirObject;
    fileInfo->pData    = (void*)WorkingDirObject->parentPath;

	// Set working object
    memcpy(&m_WorkingDirObject,WorkingDirObject,sizeof(DirObject));

	
    return XEXP_OK;
}

/*
Return:
  Nonzero if there are more files;
  Zero if this is the last file, (and the previous call to GetNextFile return Nonzero) 
*/
int XExpSerialCom::GetNextFile(xFileInfo* fileInfo)
{
	int ret = 0;
	char *filename;

    DirObject *WorkingDirObject = (DirObject *) fileInfo->pContext;
	char      *WorkingPath      = (char*)fileInfo->pData;


    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

	if (WorkingDirObject == NULL)
	{
		return XEXP_ERROR;
	}

	// refresh the cash - (if it not up to date)
	if (&m_WorkingDirObject != WorkingDirObject)
	{
		// Set working object
		memcpy(&m_WorkingDirObject,WorkingDirObject,sizeof(DirObject));
	}

    filename = WorkingDirObject->fileInfo[WorkingDirObject->nextItem].szFileName;

	// Set the file name
	strncpy(fileInfo->szFileName,filename,15);

    // Set type
	fileInfo->xfType = WorkingDirObject->fileInfo[WorkingDirObject->nextItem].xfType;

	// Set file status
	fileInfo->xfStatus = XF_STATUS_CLOSE;
    
    // Get the next file (or Error it was the last one
    WorkingDirObject->nextItem++;

    // Check if this is the last file
    if (WorkingDirObject->numOfItems>WorkingDirObject->nextItem)
		ret = 1; // Continue
	else
		ret = 0; // Stop - this was the last file

    return ret;
}


int XExpSerialCom::GetDone(xFileInfo* fileInfo)
{
	//m_WorkingDirObject = NULL;
    
    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

    /* free resources */

    // free context
    if (fileInfo->pContext != 0)
        free (fileInfo->pContext);

	return XEXP_OK;
}

// File status
int XExpSerialCom::GetFileInfo(const char* Path, xFileInfo* pFileInfo)
{
	char searchPath[XTVFS_MAX_PATH];
    char filename[X_EXP_MAX_FILE_NAME];
    int i=0;

    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

	// remove the filename from the path
    for (i=strlen(Path)-1;i>=0;i--)
    {
        if (*(Path+i) == '\\')
        {
			i++;
            break;
        }         
    }

    if (i==0)
    {
        // path not found
        return XEXP_ERROR;
    }

    // get only the path
	strncpy(searchPath,Path,i);

    // add null terminator
    searchPath[i]=0;

    // get only the file name
    strncpy(filename,Path+i,strlen(Path)-i);

	// add null terminator
    filename[strlen(Path)-i]=0;



    if (strcmp(searchPath,m_WorkingDirObject.parentPath))
    {
        return XEXP_ERROR;
    }
    
    // search for file name
    for (i=0;i<m_WorkingDirObject.numOfItems;i++)
    {
        if (!strcmp(filename,m_WorkingDirObject.fileInfo[i].szFileName))
            break;
    }

    if (i==m_WorkingDirObject.numOfItems)
    {
        // file not found
        return XEXP_ERROR;
    }

    
	// Set the file name
	strncpy(pFileInfo->szFileName,m_WorkingDirObject.fileInfo[i].szFileName,15);

    // Set type
	pFileInfo->xfType = m_WorkingDirObject.fileInfo[i].xfType;

	// Set file status
	pFileInfo->xfStatus = XF_STATUS_CLOSE;

    
    pFileInfo->fsHigh = m_WorkingDirObject.fileInfo[i].fsHigh;
        
    pFileInfo->fsLow  = m_WorkingDirObject.fileInfo[i].fsLow;
				
	return XEXP_OK;
}

/*******************************************************************************/
// file manipulation
/*******************************************************************************/

/* Open file for writing (stream or data)
   Always create new file, delete old file

   Return file handle, or zero if fail
*/
int XExpSerialCom::Create(const char* Path, int type, void** handle)
{
    int msgLength = 0;
    XUCHAR  msg[XTVFS_MAX_PATH];
    int res;


    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

    // Check if the path is not too long
    if (strlen(Path)>=XTVFS_MAX_PATH)
    {
        return XEXP_ERROR;
    }

    // loose the 'const'
    memcpy(msg,Path,strlen(Path)+1);
	
	/* Set Null-Terminator */
	msg[strlen(Path)] = 0;


    /* Send message to IRD */
    res = SendLongMessageToIRD(strlen((char*)msg)+1,TF_CREATE_WRITE,msg,1);
    // Check return value
    if ((msg[0] != IRD_OK) || (res == 1))
    {
        return XEXP_ERROR;
    }

    m_FileWriteOpen = 1;
    *handle = (void*)1;

	return XEXP_OK;
}


/* Open Existing file for reading */
int XExpSerialCom::Open(const char* Path, int type, void** handle)
{
    int msgLength = 0;
    int res;
    XUCHAR  msg[XTVFS_MAX_PATH];
	unsigned long tmpHandle;

    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

   
    // Check if the path is not too long
    if (strlen(Path)>=XTVFS_MAX_PATH)
    {
        return XEXP_ERROR;
    }

    // loose the 'const'
    memcpy(msg,Path,strlen(Path)+1);

	// set null-terminator
	msg[strlen(Path)] = 0;

	// Reset Copy Buffer
	if (StartTransfer(BUFFER_ID_FILE_TRANSFER) != 0)
        return XEXP_ERROR;

    /* Send message to IRD */
    res = SendLongMessageToIRD(strlen((char*)msg)+1,TF_OPEN_READ,msg,1);
    // Check return value
    if ((msg[0] != IRD_OK) || (res == 1))
    {
        EndTransfer(BUFFER_ID_FILE_TRANSFER);
        return XEXP_ERROR;
    }

	// Get File Handle
	tmpHandle = ctol((char*)&msg[1],4);


	// prepare message
	ltoc(tmpHandle,&msg[0]);
	msg[4] = 0;

	// Send message - start transfer
	res = SendLongMessageToIRD(5,TF_FILE_READ_START,msg,0);
	
    m_FileReadOpen = true;

	*handle = (void*)1;

    return XEXP_OK;
}


int XExpSerialCom::Close(const void* handle)
{
    XUCHAR  data[MSG_LEN];
    int res;

    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

    if(m_FileReadOpen == true)
    {
        /* Send message to IRD */
        res = SendMessageToIRD(APP_ID_FILETRANSFER,0,TF_CLOSE_READ,0,data,1);
        
        // Reset Buffer
        EndTransfer(BUFFER_ID_FILE_TRANSFER);

        // Check return value
        if ((data[0] != 1) || (res == 1 ))
        {
            return XEXP_ERROR;
        }

        m_FileReadOpen = false;
    }

    if (m_FileWriteOpen == true)
    {
        /* Send message to IRD */
        res = SendMessageToIRD(APP_ID_FILETRANSFER,0,TF_CLOSE_WRITE,0,data,1);
        // Check return value
        if ((data[0] != 1) || (res == 1))
        {
            return XEXP_ERROR;
        }

        m_FileWriteOpen = false;
    }
    
	return XEXP_OK;
}

int XExpSerialCom::Read(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size)
{
    int last;
    //    int ReadSize = 0;
    //    int TotalReadSize = 0;
 

    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

    if (m_FileReadOpen == false)
    {
        return XEXP_ERROR;
    }
    

//     while (in_size != 0)
//     {
//         ReadSize = ReadData(buffer+TotalReadSize,in_size, &last);
//         if (ReadSize == 0)
//             break;
//         TotalReadSize += ReadSize;
//         in_size -= ReadSize;
//     }
//    *out_size = TotalReadSize;

    *out_size = ReadData(BUFFER_ID_FILE_TRANSFER,buffer,in_size, &last);

	if (*out_size == -1)
		return XEXP_ERROR;

    return XEXP_OK;
}


int XExpSerialCom::Write(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size)
{
    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

    if (m_FileWriteOpen == false)
    {
        return XEXP_ERROR;
    }

    // Send Message to IRD
    SendLongMessageToIRD(in_size,TF_FILE_WRITE,(XUCHAR*)buffer,0);

	*out_size = in_size;

    return XEXP_OK;
}


// Delete File
int XExpSerialCom::Delete(const char* Path)
{
    XUCHAR  msg[XTVFS_MAX_PATH];
    int     res;
    int     strLen = 0;

    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

    // Check if the path is not too long
    if (strlen(Path)>=XTVFS_MAX_PATH)
    {
        return XEXP_ERROR;
    }

    // loose the 'const'
    memcpy(msg,Path,strlen(Path)+1);

	/* Set Null-Terminator */
	msg[strlen(Path)] = 0;

            
    res = SendLongMessageToIRD(strlen((char*)msg)+1,TF_DELETE,msg,1);
    // Check return value
    if ((msg[0] != IRD_OK) || (res == 1))
    {
        return XEXP_ERROR;
    }

    return XEXP_OK;
}

// rename File
int XExpSerialCom::Rename(const char* oldPath,char* newPath)
{
    int res;
    char  msg[XTVFS_MAX_PATH+XTVFS_MAX_PATH+2];
    int   msgLen = 0;

    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

    // Check if the path is not too long
    if (strlen(oldPath)>=XTVFS_MAX_PATH)
    {
        return XEXP_ERROR;
    }

    // Check if the path is not too long
    if (strlen(newPath)>=XTVFS_MAX_PATH)
    {
        return XEXP_ERROR;
    }

    // Set old path
    memcpy(msg,oldPath,strlen(oldPath));
    msgLen = strlen(msg);    

    msg[msgLen] = 0;// Set separator character
    msgLen++;
    
    // Set new path
    memcpy(msg,newPath,strlen(newPath));
    msgLen += strlen(&msg[msgLen]);
    
	msg[msgLen] = 0;
	msgLen++;


    res = SendLongMessageToIRD(msgLen,TF_RENAME,(XUCHAR*)msg,1);
    // Check return value
    if ((msg[0] != IRD_OK) || res == 1)
    {
        return XEXP_ERROR;
    }

    return XEXP_OK;
}


// Make Directory
int XExpSerialCom::MkDir (const char* Path)
{
    char  msg[XTVFS_MAX_PATH];
    int strLen = 0;
    int res;

    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

     // Check if the path is not too long
    if (strlen(Path)>=XTVFS_MAX_PATH)
    {
        return XEXP_ERROR;
    }

    // loose the 'const'
    // loose the 'const'
    memcpy(msg,Path,strlen(Path)+1);
 
	strLen = strlen(msg);
	
	/* Set Null-Terminator */
	msg[strLen] = 0;

   

    // remove last '\' (if exist?)
    if (msg[strLen-1] == '\\')
    {
        strLen--;
        msg[strLen] = 0;
    }

    res = SendLongMessageToIRD(strLen+1,TF_MKDIR,(XUCHAR*)msg,1);
    // Check return value
    if ((msg[0] != IRD_OK) || (res == 1))
    {
        return XEXP_ERROR;
    }

    return XEXP_OK;
}


// Remove Directory
int XExpSerialCom::RmDir (const char* Path)
{	
    char    xPath[XTVFS_MAX_PATH];
    int res;
    int     strLen = 0;
     
    // Check if HDD is open
    if (m_isOpenConnection == false)
	{
        return XEXP_ERROR;
    }

    _snprintf(xPath,XTVFS_MAX_PATH,Path);
    strLen = strlen(xPath)+1;
   
    // Send Long Message to IRD
    res = SendLongMessageToIRD(strLen,TF_RMDIR,(XUCHAR*)xPath,1);
    // Check return value
    if ((xPath[0] != IRD_OK) || (res == 1))
    {
        return XEXP_ERROR;
    }

    return XEXP_OK;
}


/* PRIVATE WORKING FUNCTIONS */

int XExpSerialCom::WaitForComplete(void)
{
    return XEXP_OK;
}


void SerialFileTransferringTask(void *dummy)
{
	
}

int SendLongMessageToIRD(XULONG length,XULONG add1,XUCHAR *data,char synchronize)
{
    XUCHAR  msg[MSG_LEN];
    int     msgLen;
    int     sendRemain;
    XULONG  add2;
    char     sync = 0;
    
    int     dataPtr = 0;

    add2 = TRANS_FIRST;
    sendRemain = length;

    while (sendRemain != 0)
    {
        // Check if this is our last transmit
        if (sendRemain<MSG_LEN)
        {
            msgLen = sendRemain;
            add2 |= TRANS_LAST;
            //sendRemain = 0;
            sync = synchronize;
        }
        else
        {
            msgLen = MSG_LEN;
            add2 |= TRANS_MID;
            //sendRemain -=msgLen;
        }

        memcpy(msg,(data+length-sendRemain),msgLen);

        /* Send message to IRD */
        SendMessageToIRD(APP_ID_FILETRANSFER,msgLen,add1,add2,msg,sync);

        add2 = TRANS_NULL;

		sendRemain -=msgLen;
    }

	if (synchronize == 1)
	{
		// copy the result to user buffer
		memcpy(data,msg,MSG_LEN);
	}

    return 0;
}

/*===========================================================================*/
unsigned long ctol(char *arg, int length)
{
    unsigned long ret_value = 0;
    unsigned short i;

    for  ( i = 0; i < length; i++ )
		ret_value = (ret_value * 256) + (arg[i] & 0x000000ff);

    return ret_value;
}


void ltoc(unsigned long in, unsigned char *out)
{
    unsigned char ret[4];

    if (out == NULL)
        return;

    ret[3] = (unsigned char) (in & 0x000000FF);
    ret[2] = (unsigned char) ((in) >> 8);
    ret[1] = (unsigned char) ((in) >> 16);
    ret[0] = (unsigned char) ((in) >> 24);
	memcpy (out, ret, 4);

	return;
}