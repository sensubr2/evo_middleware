/*****************************************************************************
*  Copyright (c) 2006  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			: XTV Harmonizer
*  Task/Module Name		:
*  File Name			: FileTransferEngine.c
*  Author				: Omer Ben-Tal
*  Originated			: 30/06/06 
*						:
*  Description			: This file is responsible for the File Transfer managment for the received and sent 
*						: files and meeages.
*						:
******************************************************************************/

#include <Windows.h>
#include <stdio.h>
#include <FileTransferEngine.h>

#define TRANS_NULL     0x0000
#define TRANS_FIRST    0x1000
#define TRANS_MID      0x2000
#define TRANS_LAST     0x4000


/* Semaphore - Event */
HANDLE hQSemaphore[MAX_BUFFERS];

/* Buffers */
char g_Buffer[MAX_BUFFERS][MAX_TRANSFER_BUFFER];

/* Buffers pointers */
unsigned int  iWrite       [MAX_BUFFERS];
unsigned int  iRead        [MAX_BUFFERS];
unsigned int  iMaxReadSize [MAX_BUFFERS];
unsigned int  iMaxWriteSize[MAX_BUFFERS];

/* Control */
BOOL TransferActive[MAX_BUFFERS];
BOOL LastWrite[MAX_BUFFERS];
BOOL WriteError[MAX_BUFFERS];

/* Statistic */
unsigned int  iStatRelease[MAX_BUFFERS];
unsigned int  iStatReceive[MAX_BUFFERS];
unsigned int  iStatMsg[MAX_BUFFERS];
unsigned int  iStatTotalWrite[MAX_BUFFERS];
unsigned int  iStatTotalRead[MAX_BUFFERS];
unsigned int  msgCounter[MAX_BUFFERS];
char          msg[1024];




/* Start Transfer 
 * 
 * Reset buffer and prepare to receive data from client
 *  
 * BufferID   [in]  - Id of buffer, one of the "BUFFER_ID_..." above
 *
 * return: 
 *        0 - on succeed
 *        1 - fail to write
 */
int __stdcall StartTransfer(int BufferID)
{
    iWrite        [BufferID] = 0;
    iRead         [BufferID] = 0;
    iMaxReadSize  [BufferID] = 0;
    iMaxWriteSize [BufferID] = MAX_TRANSFER_BUFFER;


    //hQSemaphore[BufferID] = CreateSemaphore(NULL,0,MAX_TRANSFER_BUFFER,NULL);
	hQSemaphore[BufferID] = CreateEvent(NULL,FALSE,FALSE,NULL);
    if (hQSemaphore[BufferID] == NULL) 
    {
        return 1;
    }

    LastWrite     [BufferID] = FALSE;
    TransferActive[BufferID] = TRUE;
	WriteError    [BufferID] = FALSE;
    

	iStatRelease[BufferID] = 0;
    iStatReceive[BufferID] = 0;
	iStatMsg    [BufferID] = 0;
	iStatTotalWrite[BufferID] = 0;
    iStatTotalRead [BufferID] = 0;
	msgCounter[BufferID] = 0;
    return 0;
}




/* End Transfer 
 * 
 * BufferID   [in]  - Id of buffer, one of the "BUFFER_ID_..." above
 *
 * return: 
 *        0 - on succeed
 *        1 - fail to write
 */
int __stdcall EndTransfer(int BufferID)
{
    CloseHandle(hQSemaphore[BufferID]);
    TransferActive[BufferID] = FALSE;
    return 0;
}




/* Write data to buffer 
 * 
 * BufferID   [in]  - Id of buffer, one of the "BUFFER_ID_..." above
 * data       [in]  - data buffer to write
 * length     [in]  - number of byte to write, must not exceed MAX_TRANSFER_BUFFER
 *
 * return: 
 *        0 - on succeed
 *        1 - fail to write
 */
int __stdcall WriteData(int BufferID,const char* data, unsigned int length, int last)
{
	int tempLength = 0;

    if(TransferActive[BufferID] == FALSE)
    {	
		OutputDebugString("ERROR: WriteData Failed, Transfer is not Active\n");
		
		WriteError[BufferID] = TRUE;
        return 1;
    }


    if (iMaxWriteSize[BufferID]<length)
    {
		sprintf(msg,"ERROR: WriteData Failed, Buffer is full Max size to write: %d, msg length: %d!!!!!\n",iMaxWriteSize[BufferID],length);
		OutputDebugString(msg);

		WriteError[BufferID] = TRUE;
        return 1;
    }

	// Check message counter - for now only fo file transfer
	if (BufferID == BUFFER_ID_FILE_TRANSFER)
	{
		//sprintf(msg,"WriteData Message counter: %d \n",last);
		//OutputDebugString(msg);
		
		if ((unsigned int)(last&0xFF) != ((msgCounter[BufferID]+1)&0xFF))
		{
			sprintf(msg,"ERROR: WriteData Failed, Message counter error: %d, (last %d)!!!!\n",last,msgCounter[BufferID]);
			OutputDebugString(msg);

			WriteError[BufferID] = TRUE;
		}
		msgCounter[BufferID]=last;
	}

    // check if we have overflow - new cycle
    if ((iWrite[BufferID]+length)> MAX_TRANSFER_BUFFER-1)
    {
		// Copy until the end of the buffer
		tempLength = MAX_TRANSFER_BUFFER-iWrite[BufferID];
        memcpy((void*)&g_Buffer[BufferID][iWrite[BufferID]],(void*)data,tempLength);
		iMaxWriteSize[BufferID]-=tempLength;
		iMaxReadSize [BufferID] +=tempLength;
        length -= tempLength;    /* set new length */
        data += tempLength;      /* inc the buffer pointer */

		// set new cycle
        iWrite[BufferID] = 0;
    }
    memcpy((void*)&g_Buffer[BufferID][iWrite[BufferID]],(void*)data,length);

    iMaxWriteSize [BufferID] -= length;
    iMaxReadSize  [BufferID] += length;
	iWrite        [BufferID] += length;

    if ((last&TRANS_LAST) == TRANS_LAST)
    {
        LastWrite[BufferID] = TRUE;
    }

	iStatRelease[BufferID]++;
	iStatMsg[BufferID]++;
	//sprintf(msg,"Release(+) %u (in Q:%u), iMaxRead(%u) | iMaxWrite(%u)\n",iStatRelease[BufferID],iStatMsg[BufferID],iMaxReadSize[BufferID],iMaxWriteSize [BufferID]);
	//OutputDebugString(msg);

    // Send Signal
    //ReleaseSemaphore(hQSemaphore[BufferID],1,NULL);
	SetEvent(hQSemaphore[BufferID]);

    return 0;
}





/* Read data from buffer 
 * 
 *  THIS IS A BLOCKING FUNCTION 
 *   - The function will be suspended until there is something to read
 * 
 * BufferID  [in]  - Id of buffer, one of the "BUFFER_ID_..." above
 * data      [in]  - data buffer to write
 * MaxLength [in]  - number of byte to write, must not exceed MAX_TRANSFER_BUFFER
 * last      [out] - 1 - this is the last reading
 *
 * return:  number of bytes read
 */
int __stdcall ReadData(int BufferID,char* data,unsigned int MaxLength, int *last)
{
    DWORD dwWaitResult; 
    int   length;

    if(TransferActive[BufferID] == FALSE)
    {
		OutputDebugString("ERROR: ReadData Failed, Transfer is not Active\n");
        return -1;
    }

    if ((LastWrite[BufferID] == TRUE) && (iMaxReadSize[BufferID] == 0))
    {
        *last = 1;
		OutputDebugString("Finish to read data: LastWrite is true and read buffer is empty\n");
        return 0;
    }

	if ((WriteError[BufferID] == TRUE) && (iMaxReadSize[BufferID] == 0))
    {
        *last = 1;
		OutputDebugString("ERROR: Finish to read data: There was Error on write process\n");
        return 0;
    }

    // if there is nothing to read  - wait
    if (iMaxReadSize[BufferID] == 0)
    {
		//OutputDebugString("buffer zero - wait...\n");
		ResetEvent(hQSemaphore[BufferID]);  // Flush old signals
        dwWaitResult = WaitForSingleObject(hQSemaphore[BufferID],READ_TIMEOUT_MS);
        if (dwWaitResult == WAIT_TIMEOUT)
        {
            *last = TRANS_LAST;
			OutputDebugString("ERROR: Wait for read data is exit on time-out, abort transfer\n");
            return 0;
        }

		iStatReceive[BufferID]++;
		iStatMsg[BufferID]--;
		//sprintf(msg,"Receive(-) %u (in Q:%u), iMaxRead(%u) | iMaxWrite(%u)\n",iStatReceive[BufferID],iStatMsg[BufferID],iMaxReadSize[BufferID],iMaxWriteSize [BufferID]);
		//OutputDebugString(msg);
    }
	else
	{
		// Buffer is not empty - read with out wait
		//sprintf(msg,"Read w/o wait %u (in Q:%u), iMaxRead(%u) | iMaxWrite(%u)\n",iStatReceive[BufferID],iStatMsg[BufferID],iMaxReadSize[BufferID],iMaxWriteSize [BufferID]);
		//OutputDebugString(msg);
	}
   
    // The semaphore object was signaled (or we have something in the Queue)

    if (iMaxReadSize[BufferID]<MaxLength)
    {
        MaxLength = iMaxReadSize[BufferID];
    }

    length    = MaxLength;

    // check if we have overflow - new cycle
    if ((iRead[BufferID] + length)> MAX_TRANSFER_BUFFER-1)
    {
		// Read until end of buffer
        memcpy((void*)data,(void*)&g_Buffer[BufferID][iRead[BufferID]],MAX_TRANSFER_BUFFER-iRead[BufferID]);
        length -= MAX_TRANSFER_BUFFER-iRead[BufferID];
        data += MAX_TRANSFER_BUFFER-iRead[BufferID];

		// set new cycle
        iRead[BufferID] = 0;
    }
    memcpy((void*)data,(void*)&g_Buffer[BufferID][iRead[BufferID]],length);

    iMaxWriteSize [BufferID] += MaxLength;
    iMaxReadSize  [BufferID] -= MaxLength;
	iRead         [BufferID] += length;

    return MaxLength;
  
}



/* Read data fix length from buffer.
 * 
 * The function do not return until all require length was read.
 * 
 * 
 *  THIS IS A BLOCKING FUNCTION 
 *   - The function will be suspended until there is something to read
 *  
 * BufferID  [in]  - Id of buffer, one of the "BUFFER_ID_..." above
 * data      [in]  - data buffer to read
 * in_size   [in]  - number of byte to read
 * out_size  [out] - number of byte read
 *
 * return:   1 - Error, fail to read all require length (in_size)
 *               Probobaly because, the sender stop sending.
 *           0 - Succeed, our_size equal to in_size.
 */
int __stdcall ReadDataLength(int BufferID,char *buffer,int in_size,int *out_size)
{
    int readLength = 0;
    int readLengthTotal = 0;
    int remainToRead = 0;
    int last = 0;

    remainToRead = in_size;
    while (remainToRead>0)
    {
        // Read data - Blocking function
        readLength = ReadData(BufferID,buffer+readLengthTotal,remainToRead,&last);
        
        // update total length
        readLengthTotal += readLength;

        // check if this was the last read - Failure
        if (readLength == 0)
        {
            *out_size = readLengthTotal;
            return 1;
        }

        remainToRead -= readLength;
    }

    // Success
    *out_size = readLengthTotal;
    return 0;
}
    


