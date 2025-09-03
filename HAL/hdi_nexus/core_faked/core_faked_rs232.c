/****************************************************************************
 *     Copyright (c) 2007-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: core_faked_rs232.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/M3_NDS_HDI4/4 $
 * $brcm_Date: 6/16/09 9:42a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/core_faked/core_faked_rs232.c $
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/4   6/16/09 9:42a agadre
 * CSP237016: Fix boundary condition issues with the serial driver.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/3   6/11/09 1:32p agadre
 * CSP229359: Changes made to match the serial driver.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/2   4/15/09 1:55p agadre
 * CSP224255: The bkni_multi.h include was removed from bdbg.h. Add it in
 * for HDI files that need it.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/1   4/10/09 10:06a agadre
 * CSP208604: Change needed for the correct transfer of serial data.
 * 
 * 97454_NDS_HDI4_Integration/yonglu_97454_NDS_HDI4/7   1/7/08 5:12p yonglu
 * CSP142245: update uBytesOutstanding with the buffer releasedl
 * 
 * 97454_NDS_HDI4_Integration/yonglu_97454_NDS_HDI4/6   12/18/07 9:43a yonglu
 * CSP142245: clean up compiling warnings
 * 
 * 97454_NDS_HDI4_Integration/yonglu_97454_NDS_HDI4/5   12/9/07 4:13p yonglu
 * CSP142245: only send event once the whole 280 bytes are received.
 * 
 * 97454_NDS_HDI4_Integration/yonglu_97454_NDS_HDI4/1   12/6/07 7:49p yonglu
 * CSP142245:
 * 
 * cnovak_97454_NDS_HDI4/3   12/5/07 2:49p cnovak
 * CSP115844: Implement basic core support for RS232 buffer handling.
 * 
 ***************************************************************************/

#include <ucos.h>

#include "bstd.h"
#include "bkni.h"
#include "bkni_multi.h"

#include "hditype.h"
#include "hdirs232.h"

BDBG_MODULE(core_faked_rs232);

/****************************************************************************
	Constants and Defines
****************************************************************************/
#define NDS_MIN_BYTE_REQUEST    16
#define NDS_MAX_BYTE_REQUEST    64


#define BUFFER_SIZE            (280 * 100)

/****************************************************************************
****************************************************************************/
static BOOLEAN bInitialized = FALSE;
static ULONG   uBytesOutstanding = 0;
static ULONG   uBytesRequested = 0;
static UBYTE   aBuffer[BUFFER_SIZE];
static ULONG   ReadPtr;
static ULONG   WritePtr; 
static ULONG   EndPtr;
static BKNI_EventHandle hRxEvent;
static BKNI_MutexHandle hCountMutex;

/****************************************************************************
****************************************************************************/
//static ULONG   uBytesInBuffer = 0;
/****************************************************************************
****************************************************************************/
HDI_STATUS 
COREInitializeRS232Buffer(void)
{
	BERR_Code rc = OK;
//	ULONG uBytesTillEnd;

	//BDBG_ERR(("Request %d Bytes", length));

	if (bInitialized == FALSE) {

		bInitialized = TRUE;

		/* Set our internal read/write pointers */
		ReadPtr  = 	0 ;
		WritePtr = 	0;
		EndPtr   = 	BUFFER_SIZE - 1;

		uBytesOutstanding = BUFFER_SIZE;

		rc = BKNI_CreateEvent(&hRxEvent);
		if (rc != BERR_SUCCESS) {
			BDBG_ERR(("Failed to create event"));
			return NOT_OK;
		}

		rc = BKNI_CreateMutex(&hCountMutex);
		if (rc != BERR_SUCCESS) {
			BDBG_ERR(("Failed to create mutex"));
			return NOT_OK;
		}
	}
	return OK;
}
/****************************************************************************
****************************************************************************/
HDI_STATUS 
CORERequestRS232RxDataBuffer(UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p)
{
	ULONG uBytesTillEnd;

	BDBG_MSG(("Request %d uBytesOutstanding = %d Bytes", length, uBytesOutstanding));

	if (bInitialized == FALSE) {
		BERR_Code rc;

		bInitialized = TRUE;

		/* Set our internal read/write pointers */
		ReadPtr  = 	0;
		WritePtr = 	0;
		EndPtr   = 	BUFFER_SIZE - 1;

		uBytesOutstanding = BUFFER_SIZE;

		rc = BKNI_CreateEvent(&hRxEvent);
		if (rc != BERR_SUCCESS) {
			BDBG_ERR(("Failed to create event"));
			return NOT_OK;
		}
		rc = BKNI_CreateMutex(&hCountMutex);
		if (rc != BERR_SUCCESS) {
			BDBG_ERR(("Failed to create mutex"));
			return NOT_OK;
		}
	}

	/* Parameter checking */
	if ((length < NDS_MIN_BYTE_REQUEST) || (length > NDS_MAX_BYTE_REQUEST)) {
		BERR_TRACE(PARAMETER_ERROR);
		return PARAMETER_ERROR;
	}

	/* Bytes from previous request must be returned before a new request
	   can be made.
	*/
	if (uBytesRequested) {
		BERR_TRACE(INCOMPLETE_TRANSFER);
		return INCOMPLETE_TRANSFER;
	}

	/* Our buffer must have space available */
	if (length > uBytesOutstanding) {
		BDBG_ERR(("CORE buffer BUFFER_SIZE= %d full %d %d", BUFFER_SIZE, length, uBytesOutstanding));
		return NO_SPACE;
	}

    BKNI_AcquireMutex(hCountMutex);

	/* Setup the caller's xfer params */
	buffer_params_p->write_p = &aBuffer[WritePtr];
	buffer_params_p->buffer_start_p = &aBuffer[0];

	uBytesTillEnd = EndPtr - WritePtr + 1;
	if (length > uBytesTillEnd) {
		buffer_params_p->main_transfer_size = uBytesTillEnd;
		buffer_params_p->additional_transfer_size = length - uBytesTillEnd;
		BDBG_MSG(("%d %d %d %d", length, uBytesTillEnd, WritePtr, EndPtr));

	} else {
		buffer_params_p->main_transfer_size = length;
		buffer_params_p->additional_transfer_size = 0;
	}

	uBytesRequested = length;
	uBytesOutstanding -= length;
    BKNI_ReleaseMutex(hCountMutex);

	return OK;
}

/****************************************************************************
****************************************************************************/
#if 0
extern void _writeasm(char);
#endif

#if 0
	static bool bValidData = false;
#endif
	static ULONG uMsgTotalBytes = 0;

HDI_STATUS 
CORERS232RxDataTransferred(USHORT num_bytes_transferred)
{
	ULONG uBytesTillEnd;

    BKNI_AcquireMutex(hCountMutex);
	

	BDBG_MSG(("Xfer %d Bytes uBytesRequested = %d", num_bytes_transferred, uBytesRequested));
	if (num_bytes_transferred < uBytesRequested) 
	{
		/* have to adjust the uBytesOutstanding. We had assumed in CORERequestRS232RxDataBuffer
		that entire buffer will be used. Now we know different. */	
		BDBG_MSG(("Adjust uBytesOutstanding from %d to %d", uBytesOutstanding,
			uBytesOutstanding + uBytesRequested - num_bytes_transferred));

		uBytesOutstanding = (uBytesOutstanding + uBytesRequested) - num_bytes_transferred;

		/* Buffer was partially filled. Assume that the entire buffer
		was returned */
		uBytesRequested -=  uBytesRequested;

	}
	else
	if (num_bytes_transferred > uBytesRequested) 
	{
		/* Trying to return more than was left over */
    	BKNI_ReleaseMutex(hCountMutex);
		BERR_TRACE(PARAMETER_ERROR);
		return PARAMETER_ERROR;
	}
	else
	{
		uBytesRequested -= num_bytes_transferred;
	}

	uMsgTotalBytes += num_bytes_transferred;

	/* TODO - Handle wraround */
	//BDBG_ERR(("Incrementing WritePtr = 0x%08x by %d bytes", WritePtr, num_bytes_transferred));

	uBytesTillEnd = (EndPtr - WritePtr + 1);
	//BDBG_ERR(("uBytesTillEnd : %d WritePtr = %p", uBytesTillEnd, WritePtr));
	
	if (num_bytes_transferred >= uBytesTillEnd)
	{
		BDBG_MSG(("Wraparound : %d %d Setting WritePtr from %d to %d aBuffer = %p EndPtr = %d", 
				  num_bytes_transferred, uBytesTillEnd,
				WritePtr, (num_bytes_transferred - uBytesTillEnd), aBuffer, EndPtr));
		WritePtr = 0 + (num_bytes_transferred - uBytesTillEnd);
	}
	else
	{
		WritePtr = (WritePtr + num_bytes_transferred);
	}

	if(num_bytes_transferred > 0 )
	{
		//BDBG_ERR(("Set hRxEvent"));
		BKNI_SetEvent(hRxEvent);				
		uMsgTotalBytes = 0;
	}

    BKNI_ReleaseMutex(hCountMutex);

	return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMRS232_GetEventHandle(BKNI_EventHandle *pEventHandle)
{
	*pEventHandle = hRxEvent;
	return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMRS232_Read(UBYTE * pBuffer, ULONG uBytesRequest, ULONG * pBytesRead)
{
	ULONG uBytesAvailable, uBytesJustRead;

    BKNI_AcquireMutex(hCountMutex);


	BDBG_MSG(("WritePtr = %d, ReadPtr = %d", 		
	  WritePtr, ReadPtr));
	if ( (ReadPtr > EndPtr) || (ReadPtr < 0) ){
		BDBG_ERR(("WritePtr = %d, ReadPtr = %d EndPtr = %d", 		
				  WritePtr, ReadPtr, EndPtr));
    	BKNI_ReleaseMutex(hCountMutex);
		return NOT_OK;				
	}

	/* calculate the available bytes in the circular buffer */
	if (WritePtr > ReadPtr) {
		uBytesAvailable = WritePtr - ReadPtr;		   
	}
	else if (WritePtr < ReadPtr) {
		uBytesAvailable = BUFFER_SIZE + WritePtr - ReadPtr;
		/*BDBG_ERR(("Wraparound WritePtr = %d ReadPtr = %d uBytesAvailable = %d",
		  WritePtr, ReadPtr, uBytesAvailable));*/
	}
	else
	{
		//uBytesAvailable = 0;		
		*pBytesRead = 0;
    	BKNI_ReleaseMutex(hCountMutex);
		return OK;		
	}


	*pBytesRead = (uBytesAvailable < uBytesRequest)? uBytesAvailable:uBytesRequest;
   
	BDBG_MSG(("uBytesOutstanding  from %d to %d Bytes", uBytesOutstanding,
		uBytesOutstanding + *pBytesRead));
	
	uBytesOutstanding += *pBytesRead;
	if( (ReadPtr + *pBytesRead) > EndPtr) {
		/* wrap up happens for read, we only read to the end of the buf */

		/* 1st read to the end of the buf */
		uBytesJustRead = EndPtr - ReadPtr + 1;
		BDBG_MSG(("Copy = %d bytes from %p to %p", uBytesJustRead, &aBuffer[ReadPtr], pBuffer));

		BKNI_Memcpy(pBuffer, &aBuffer[ReadPtr], uBytesJustRead);

		/* finish the remaining read */
		ReadPtr = 0;

		/* finish the remaining read if there are any bytes left */
		if ((*pBytesRead - uBytesJustRead) > 0)
		{
			BKNI_Memcpy(pBuffer + uBytesJustRead, &aBuffer[ReadPtr], *pBytesRead - uBytesJustRead);
			BDBG_MSG(("Remaining read = %d", *pBytesRead - uBytesJustRead));
			ReadPtr += (*pBytesRead - uBytesJustRead);
		}
		BDBG_MSG(("Remaining ReadPtr = %d", ReadPtr));		
	}
	else{
		/* adjust read ptr*/
		BKNI_Memcpy(pBuffer, &aBuffer[ReadPtr], *pBytesRead);
		BDBG_MSG(("Increment ReadPtr from %d to %d", ReadPtr, ReadPtr + *pBytesRead));
		ReadPtr += *pBytesRead;
	}

	/* fall safely */
	if (ReadPtr > EndPtr) {
		BDBG_ERR(("Error %d %d", ReadPtr, EndPtr));
		ReadPtr = 0;
	}
    BKNI_ReleaseMutex(hCountMutex);

	return OK;		
}

