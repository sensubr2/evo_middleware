/*============================================================================
=  Copyright (c) 1995 - 2005 : NDS Limited
=
=  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.  
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied. 
==============================================================================
=
=  Project Name 		:	NSK2 
=  Task/Module Name		:	Harmonizer NSK2.0 image API
=  File Name			:	harm_image_api.c
=  Author				:	Zvika Naparstek
=  Creation Date		:	January 2010
=
=  Description			:	This file contains the harmonizer image API for NSK2
=
============================================================================*/
#include <memory.h>
#include <string.h>
#include <stdio.h>

#include "nskmapi.h" 

extern NSK2HDI_DEVICE_ID nskm_device_id;

#define DEFAULT_CONTROL_BLOCK               0x01

static unsigned char SendBuffer[1024], ReceiveBuffer[1024];

/***************************************************************************
* Function name		: NSKMTEST_NotifyAccessTimeout
* Description	    : 
* Return type		: static void 
* Argument			: unsigned int lock_handle
* Argument			: unsigned long nsk_status_flags
* Argument			: unsigned long param
***************************************************************************/
static void NSKMTEST_NotifyAccessTimeout(unsigned int lock_handle, unsigned long nsk_status_flags, unsigned long param)
{

	unsigned int	nskm_status;

	printf ("NSKMTEST_NotifyAccessTimeout: handle=%lx, NSK Busy=%d", lock_handle, (nsk_status_flags & NSKM_NSK_STATUS_BUSY_MASK) ? 1 : 0);

	nskm_status = NSKM_Reset(0, NSKM_RESERVED_LOCK_HANDLE);

}                  


/***************************************************************************
* Function name		: LoadKte1
* Description	    : Load Signed CWs and Signed Switches
* Return type		: int  
* Argument			: unsigned char in_buffer[320]
***************************************************************************/
int LoadKte1 (unsigned char *in_buffer)
{

	unsigned int	nskm_status;
	unsigned long	lock_handle;

	nskm_status = NSKM_Lock(nskm_device_id, NSKM_ACCESS_HIGHEST_PRIORITY, NSKM_DEFAULT_ACCESS_TIMEOUT, NSKMTEST_NotifyAccessTimeout, &lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Lock failed\n");
		return nskm_status;
	}

	nskm_status = NSKM_ExecuteCommand(lock_handle, 0x01, 1, 320, in_buffer, 8, ReceiveBuffer);

	if(nskm_status != NSKM_STATUS_OK) {

		if(nskm_status == NSKM_STATUS_FAIL_NCPU_ERROR) {

			printf("NSKM_ExecuteCommand: Failed with error = 0x%02x\n", ReceiveBuffer[0]);
		}
	}

	nskm_status = NSKM_Unlock(lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Unlock failed\n");
		return nskm_status;
	}
}


/***************************************************************************
* Function name		: LoadKte2
* Description	    : Load Unsigned CWs and Signed Switches
* Return type		: int  
* Argument			: unsigned char LocalDCw[16]
* Argument			: unsigned char EsaCw[16]
* Argument			: unsigned char LocalSCw[16]
* Argument			: unsigned char switches[12]
* Argument			: unsigned long genout
* Argument			: unsigned char rsaSig[256]
***************************************************************************/
int LoadKte2 (unsigned char *LocalDCw, unsigned char *EsaCw, unsigned char *LocalSCw, unsigned char *switches, unsigned long genout, unsigned char *rsaSig)
{
	
	unsigned int	nskm_status;
	unsigned long	lock_handle;

	memcpy(&SendBuffer[0x0000], LocalDCw, 16);
	memcpy(&SendBuffer[0x0010], EsaCw, 16);
	memcpy(&SendBuffer[0x0020], LocalSCw, 16);
	memcpy(&SendBuffer[0x0030], switches, 12);
	
	*(unsigned long*)&SendBuffer[0x003c] = genout;
	
	memcpy(&SendBuffer[0x0040], rsaSig, 256);

	nskm_status = NSKM_Lock(nskm_device_id, NSKM_ACCESS_HIGHEST_PRIORITY, NSKM_DEFAULT_ACCESS_TIMEOUT, NSKMTEST_NotifyAccessTimeout, &lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {
        
        printf("NSKM_Lock failed\n");
		return nskm_status;
	}

	nskm_status = NSKM_ExecuteCommand(lock_handle, 0x02, 1, 320, SendBuffer, 8, ReceiveBuffer);

	if(nskm_status != NSKM_STATUS_OK) {

		if(nskm_status == NSKM_STATUS_FAIL_NCPU_ERROR) {

			printf("NSKM_ExecuteCommand: Failed with error = 0x%02x\n", ReceiveBuffer[0]);
		}
	}

	nskm_status = NSKM_Unlock(lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Unlock failed\n");
		return nskm_status;
	}
}


/***************************************************************************
* Function name		: ReadOtpMode
* Description	    : Read OTP Mode - reads the bitmap of modes for all of the keys
* Return type		: int  
* Argument			: unsigned char *mode
***************************************************************************/
int ReadOtpMode (unsigned char *mode)
{

	unsigned int	nskm_status;
	unsigned long	lock_handle;

	nskm_status = NSKM_Lock(nskm_device_id, NSKM_ACCESS_HIGHEST_PRIORITY, NSKM_DEFAULT_ACCESS_TIMEOUT, NSKMTEST_NotifyAccessTimeout, &lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Lock failed\n");
		return nskm_status;
	}

	nskm_status = NSKM_ExecuteCommand(lock_handle, 0x05, 1, 0, NULL, 9, ReceiveBuffer);

	if(nskm_status != NSKM_STATUS_OK) {

		if(nskm_status == NSKM_STATUS_FAIL_NCPU_ERROR) {

			printf("NSKM_ExecuteCommand: Failed with error = 0x%02x\n", ReceiveBuffer[0]);
		}

	}

	nskm_status = NSKM_Unlock(lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Unlock failed\n");
		return nskm_status;
	}

	*mode = ReceiveBuffer[0x0008];

	return nskm_status;
}


/***************************************************************************
* Function name		: ReadOtpValue
* Description	    : Read an OTP Value from Serialization Data Area
* Return type		: int  
* Argument			: unsigned char index
* Argument			: unsigned char value[16]
***************************************************************************/
int ReadOtpValue (unsigned char index ,unsigned char *value)
{

	unsigned int	nskm_status;
	unsigned long	lock_handle;

	SendBuffer[0x0000] = index;

	nskm_status = NSKM_Lock(nskm_device_id, NSKM_ACCESS_HIGHEST_PRIORITY, NSKM_DEFAULT_ACCESS_TIMEOUT, NSKMTEST_NotifyAccessTimeout, &lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Lock failed\n");
		return nskm_status;
	}

	nskm_status = NSKM_ExecuteCommand(lock_handle, 0x06, 1, 1, SendBuffer, 24, ReceiveBuffer);

	if(nskm_status != NSKM_STATUS_OK) {

		if(nskm_status == NSKM_STATUS_FAIL_NCPU_ERROR) {

			printf("NSKM_ExecuteCommand: Failed with error = 0x%02x\n", ReceiveBuffer[0]);
		}
	}

	nskm_status = NSKM_Unlock(lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Unlock failed\n");
		return nskm_status;
	}

	memcpy(value, &ReceiveBuffer[0x0008], 16);

	return nskm_status;
}


/***************************************************************************
* Function name		: DeriveOtpValue
* Description	    : Derive a Value from a Hidden OTP Key
* Return type		: int  
* Argument			: unsigned char index
* Argument			: unsigned char value[16]
***************************************************************************/
int DeriveOtpValue (unsigned char index, unsigned char *value)
{

	unsigned int	nskm_status;
	unsigned long	lock_handle;

	SendBuffer[0x0000] = index;

	nskm_status = NSKM_Lock(nskm_device_id, NSKM_ACCESS_HIGHEST_PRIORITY, NSKM_DEFAULT_ACCESS_TIMEOUT, NSKMTEST_NotifyAccessTimeout, &lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Lock failed\n");
		return nskm_status;
	}

	nskm_status = NSKM_ExecuteCommand(lock_handle, 0x07, 1, 1, SendBuffer, 24, ReceiveBuffer);

	if(nskm_status != NSKM_STATUS_OK) {

		if(nskm_status == NSKM_STATUS_FAIL_NCPU_ERROR) {

			printf("NSKM_ExecuteCommand: Failed with error = 0x%02x\n", ReceiveBuffer[0]);
		}
	}

	nskm_status = NSKM_Unlock(lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Unlock failed\n");
		return nskm_status;
	}

	memcpy(value, &ReceiveBuffer[0x0008], 16);

	return nskm_status;
}


/***************************************************************************
* Function name		: GetTimerCntr
* Description	    : Get Slow Clock Counter
* Return type		: int  
* Argument			: unsigned long *counter
***************************************************************************/
int GetTimerCntr (unsigned long *counter)
{

	unsigned int	nskm_status;
	unsigned long	lock_handle;

	nskm_status = NSKM_Lock(nskm_device_id, NSKM_ACCESS_HIGHEST_PRIORITY, NSKM_DEFAULT_ACCESS_TIMEOUT, NSKMTEST_NotifyAccessTimeout, &lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Lock failed\n");
		return nskm_status;
	}

	nskm_status = NSKM_ExecuteCommand(lock_handle, 0x08, 1, 0, NULL, 12, ReceiveBuffer);

	if(nskm_status != NSKM_STATUS_OK) {

		if(nskm_status == NSKM_STATUS_FAIL_NCPU_ERROR) {

			printf("NSKM_ExecuteCommand: Failed with error = 0x%02x\n", ReceiveBuffer[0]);
		}
	}

	nskm_status = NSKM_Unlock(lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Unlock failed\n");
		return nskm_status;
	}

	counter = *(unsigned long*)&ReceiveBuffer[0x0008];

	return nskm_status;
}


/***************************************************************************
* Function name		: SetPattern
* Description	    : Set up a Pattern for Matching
* Return type		: int  
* Argument			: unsigned char patSize
* Argument			: unsigned char patRetSize
* Argument			: unsigned char patData[12]
***************************************************************************/
int SetPattern (unsigned char patSize, unsigned char patRetSize, unsigned char *patData)
{
	
	unsigned int	nskm_status;
	unsigned long	lock_handle;

	SendBuffer[0x0000] = patSize;
	SendBuffer[0x0001] = patRetSize;
	
	memcpy(&SendBuffer[0x0002], patData, 12);

	nskm_status = NSKM_Lock(nskm_device_id, NSKM_ACCESS_HIGHEST_PRIORITY, NSKM_DEFAULT_ACCESS_TIMEOUT, NSKMTEST_NotifyAccessTimeout, &lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Lock failed\n");
		return nskm_status;
	}

	nskm_status = NSKM_ExecuteCommand(lock_handle, 0x09, 1, 14, SendBuffer, 8, ReceiveBuffer);

	if(nskm_status != NSKM_STATUS_OK) {

		if(nskm_status == NSKM_STATUS_FAIL_NCPU_ERROR) {

			printf("NSKM_ExecuteCommand: Failed with error = 0x%02x\n", ReceiveBuffer[0]);
		}
	}

	nskm_status = NSKM_Unlock(lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Unlock failed\n");
		return nskm_status;
	}
	
	return nskm_status;
}


/***************************************************************************
* Function name		: GetString
* Description	    : Get String after Matched Pattern
* Return type		: int  
* Argument			: unsigned char patRetData[256]
***************************************************************************/
int GetString (unsigned char *patRetData)
{

	unsigned int	nskm_status;
	unsigned long	lock_handle;

	nskm_status = NSKM_Lock(nskm_device_id, NSKM_ACCESS_HIGHEST_PRIORITY, NSKM_DEFAULT_ACCESS_TIMEOUT, NSKMTEST_NotifyAccessTimeout, &lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Lock failed\n");
		return nskm_status;
	}

	nskm_status = NSKM_ExecuteCommand(lock_handle, 0x0a, 1, 0, NULL, 264, ReceiveBuffer);

		if(nskm_status != NSKM_STATUS_OK) {

		if(nskm_status == NSKM_STATUS_FAIL_NCPU_ERROR) {

			printf("NSKM_ExecuteCommand: Failed with error = 0x%02x\n", ReceiveBuffer[0]);
		}
	}

	nskm_status = NSKM_Unlock(lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Unlock failed\n");
		return nskm_status;
	}

	memcpy(patRetData, &ReceiveBuffer[0x0008], 256);

	return nskm_status;
}

/***************************************************************************
* Function name		: GetRand
* Description	    : Get a Block of Random Numbers
* Return type		: int  
* Argument			: unsigned char block[16]
***************************************************************************/
int GetRand (unsigned char * block)
{

	unsigned int	nskm_status;
	unsigned long	lock_handle;

	nskm_status = NSKM_Lock(nskm_device_id, NSKM_ACCESS_HIGHEST_PRIORITY, NSKM_DEFAULT_ACCESS_TIMEOUT, NSKMTEST_NotifyAccessTimeout, &lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Lock failed\n");
		return nskm_status;
	}

	nskm_status = NSKM_ExecuteCommand(lock_handle, 0x70, DEFAULT_CONTROL_BLOCK, 0, NULL, 24, ReceiveBuffer);

	if(nskm_status != NSKM_STATUS_OK) {

		if(nskm_status == NSKM_STATUS_FAIL_NCPU_ERROR) {

			printf("NSKM_ExecuteCommand: Failed with error = 0x%02x\n", ReceiveBuffer[0]);
		}

		return nskm_status;
	}

	nskm_status = NSKM_Unlock(lock_handle);

	if(nskm_status != NSKM_STATUS_OK) {

        printf("NSKM_Unlock failed\n");
		return nskm_status;
	}

	memcpy(block, &ReceiveBuffer[0x0008], 16);

	return NSKM_STATUS_OK;
}

