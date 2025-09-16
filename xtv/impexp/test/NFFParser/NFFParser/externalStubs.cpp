#include "stdafx.h"

#include "index_converter_common.h"

#include "xtvfsapi.h"
#include "xporting.h"

#include <windows.h>
#include <ctime>

#include <iostream>
#include <fstream>
#include <string>
using namespace std;

char* xtvfsStubfileBuffer;
int xtvfsStubfileBufferOffset = 0;
ifstream::pos_type size;


XTVFSSTATUS XTVFS_OpenContext(					/* Open a new context */
				int*			context			/* out, context handle */
				) {
					*context = 3;
					return XTVFS_SUCCEED;

				}

XTVFSSTATUS XTVFS_CloseContext(					/* Free context */
				int				context			/* in, context handle */
				) {
					return XTVFS_SUCCEED;
				}

XTVFSSTATUS XTVFS_OpenEx(						/* Open file in context */
				char*		filename,			/* in, The name of the recorded file to open */
				xtvfsMode	mode,				/* in, mode of the file to open */
				XI64*		pfilesize,			/* for future use */
				xtvfsFile*	handle,				/* out, file identifier of the opened file */
				int			context				/* in, context  handle, in which file to be opened */
				) {
				
*handle = 4;

ifstream file (filename, ios::in|ios::binary|ios::ate);
  if (file.is_open())
  {
	
    size = file.tellg();
    xtvfsStubfileBuffer = new char [size];
	xtvfsStubfileBufferOffset = 0;
    file.seekg (0, ios::beg);
    file.read (xtvfsStubfileBuffer, size);
    file.close();

    cout << "the complete file content is in memory";
	cout << "after open file time:" << clock() << '\n';

		return XTVFS_SUCCEED;
    //delete[] memblock;
  }
  else {
	  cout << "Unable to open file";
	  return XTVFS_ERROR;
  }
 }

XTVFSSTATUS XTVFS_ReadEx(					/* Reads a designated number of bytes from a file. Returns error state */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* out, array that obtains the data from the file */
				int			numbytes,		/* in, number of bytes to be written into the file */
				int*		pbytesRead		/* out, actual number of readen bytes */
				) 
{

	int i = 0;

	for (i=0; i<numbytes; i++) {
		*pbytesRead = i;
		buffer[i] = xtvfsStubfileBuffer[xtvfsStubfileBufferOffset];
		xtvfsStubfileBufferOffset++;
		if (xtvfsStubfileBufferOffset > size.seekpos()) {
            break;
		}
	}

	(*pbytesRead)++;

	return XTVFS_SUCCEED;

}

XTVFSSTATUS XTVFS_Close(					/* close the file */
				xtvfsFile	handle			/* in, The file handle */
				) {
return XTVFS_SUCCEED;
				}

XTVFSSTATUS XTVFS_Seek(						/* move to a specific offset in the file */
				xtvfsFile		handle,		/* in, The file handle */
				XI64*			offset,		/* in, position (relative to origin) to move to */
				XFS_SEEK_MODE	origin,		/* in, origin from which to search for the offset */
				XI64*			newOffset	/* out, new offset relative to file start that was reached */
				) 
{

	xtvfsStubfileBufferOffset = 0;
	XI64SetLong(newOffset,0,0);

	return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_DeleteEx(						/* Delete file in context */
				char*		fileName,			/* in, The name of the recorded file to open */
				int			context				/* in, context  handle, in which file to be opened */
				) 
{
	return XTVFS_SUCCEED;
}

XSTATUS XMW_CreateVirtualPMT (_in_ XCDATA *pOriginal_pmt, _in_out_ XDATA *pVirtual_pmt)
{
	int length = pOriginal_pmt->length;
	memcpy(pVirtual_pmt->data, pOriginal_pmt->data, length);
	pVirtual_pmt->length = length;
	*(pVirtual_pmt->data) = 'v';

	return X_OK;
}


 PRVFUNC DWORD WINAPI IcThreadProc( LPVOID lpParam ) 
{
	IndexConverterMain(0);
	return 5;
}

int X_NDS_OS_CreateProcess (char                  *process_abbrivation,
                             X_NDS_OS_MAIN_FUNCTION  *task_main_function,
                             int                   priority_index,
                             unsigned long                 stack_size,
                             unsigned long                 queue_size,
                             int                   queue_item_size,
                             unsigned long                 *process_handle)
{
	
	
	DWORD dwThreadId;
	HANDLE	threadHandle  = CreateThread( 
            NULL,              // default security attributes
            0,                 // use default stack size  
            IcThreadProc,        // thread function 
            0,             // argument to thread function 
            0,                 // use default creation flags 
            &dwThreadId);   // returns the thread identifier 
	
	*process_handle = 7;
	return X_NDS_OS_STATUS_OK;
}

INDEX_CONVERTER_MESSAGE IcLastMessage;
XBOOL IcMessageIsAvail = XFALSE;

int X_NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len) {
	
	while (IcMessageIsAvail == XFALSE) {
		Sleep(1);	
	}
			
	if (IcMessageIsAvail == XTRUE) {
		*((INDEX_CONVERTER_MESSAGE*)item) = IcLastMessage;
		IcMessageIsAvail = XFALSE;
	}
	
	return X_NDS_OS_STATUS_OK;
}

int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
{

	while (IcMessageIsAvail == XTRUE);

	IcLastMessage = *((INDEX_CONVERTER_MESSAGE*)item);
	IcMessageIsAvail = XTRUE;

	return X_NDS_OS_STATUS_OK;
}

int X_NDS_OS_CreateSemaphore(void **sem_handle,
                            int  init_val)
{
	*sem_handle = (void*)1234;
	return X_NDS_OS_STATUS_OK;
}

int X_NDS_OS_ReleaseSemaphore (void *sem_handle) {
	return X_NDS_OS_STATUS_OK;
}

int X_NDS_OS_RequestSemaphore (void *sem_handle) {
	return X_NDS_OS_STATUS_OK;
}

unsigned long  X_NDS_OS_Time_Tick_Per_Sec (void) {
	return 1000;
}

void   X_NDS_OS_Time_Delay (unsigned long delay) {
	Sleep(delay);
}