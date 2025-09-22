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
#include <FileTransferEngine.h>


extern HANDLE hQSemaphore;

extern char g_Buffer[MAX_TRANSFER_BUFFER];

extern unsigned int  iWrite;
extern unsigned int  iRead;
extern unsigned int  iMaxReadSize;
extern unsigned int  iMaxWriteSize;

extern BOOL TransferActive;

extern BOOL LastWrite;


/* Write data to buffer 
 * 
 *  data   [in]  - data buffer to write
 *  length [in]  - number of byte to write, must not exceed MAX_TRANSFER_BUFFER
 *
 * return: 
 *        0 - on succeed
 *        1 - fail to write
 */
int WriteData(const char* data, unsigned int length, int last)
{
    if(TransferActive == FALSE)
    {
        return 1;
    }


    if (iMaxWriteSize<length)
    {
        return 1;
    }

    // check if we have overflow - new cycle
    if ((iWrite+length)> MAX_TRANSFER_BUFFER-1)
    {
        memcpy((void*)&g_Buffer[iWrite],(void*)data,MAX_TRANSFER_BUFFER-iWrite);
        length -= MAX_TRANSFER_BUFFER-iWrite;
        data += MAX_TRANSFER_BUFFER-iWrite;
        iWrite = 0;
    }
    memcpy((void*)&g_Buffer[iWrite],(void*)&data,length);

    iMaxWriteSize-=length;
    iMaxReadSize +=length;

    if (last == 1)
    {
        LastWrite = TRUE;
    }

    // Send Signal
    ReleaseSemaphore(hQSemaphore,1,NULL);

    return 0;
}



