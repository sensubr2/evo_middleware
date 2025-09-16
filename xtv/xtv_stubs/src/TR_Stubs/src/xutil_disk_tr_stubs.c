/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xutil_disk_tr_stubs.h"
#include "xutil_disk_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, STUB)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_TR_STUB_ComputeApproxSizeByBitrate(XDURATION duration,
															  XULONG max_bitrate,
															  XULONG ave_bitrate,
															  XULONG* size _out_)
{

    ave_bitrate = ave_bitrate / BIT_PER_KILO_BYTE;

    if (duration*ave_bitrate > 0) {
        *size = (XULONG) (duration * ave_bitrate);
    }
    else {
        /* In case of overflow */
        *size = 0;
    }

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_TR_STUB_ComputeApproxDurationByBitrate (XULONG size,
																   XULONG max_bitrate,
																   XULONG ave_bitrate,
																   XDURATION *duration _out_)
{

	XSTATUS stat = X_OK;
	XULONG internal_ave_bitrate = 1;
	
    /* ave_bitrate is bits per second. to make it kilobyte per second ,
	we need to divide it by bit per kilo byte (8*1024)
    then we can use size/ave_bitrate.    */
    
    if (ave_bitrate == 0) {
		stat = X_ERROR;
	}
	
    if (stat == X_OK) {
		
		internal_ave_bitrate = ave_bitrate;
	    
	    ave_bitrate = ave_bitrate / BIT_PER_KILO_BYTE;
	    
		if (ave_bitrate != 0) {
	    	*duration = (XDURATION) size / ave_bitrate;
	   	} else {
	   		/* ave_bitrate may be zerro, this will happen since ave_bitrate is of type ulong, and while we devide 
			   we may get a result smaller than 1 resulting in 0 */
			
			if (size < internal_ave_bitrate){
				*duration = (XDURATION) (size * BIT_PER_KILO_BYTE) / internal_ave_bitrate; 	
			} else {
				*duration = (XDURATION) (size / internal_ave_bitrate) * BIT_PER_KILO_BYTE;
			}   	
		}
	} /* if (stat == X_OK) */

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_TR_STUB_DriveSizeInKB (_in_ XCHAR *drvString,
											 _out_ XULONG *size)
{
	void* pPos = XNULL;
	XUD_DISK* pDisk = 0;

	pDisk = XUD_RES_FindEntry(drvString, &pPos);
	if(pDisk != 0)
	{
		*size = pDisk->DiskSize;
		return XSTATUS_OK;
	}
	else
	{
		*size = 0;
		return X_ERROR;
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_TR_STUB_DriveFreeSizeInKB (_in_ XCHAR *drvString,
												 _out_ XULONG *size)
{
	void* pPos = XNULL;
	XUD_DISK* pDisk = 0;

	pDisk = XUD_RES_FindEntry(drvString, &pPos);
	if(pDisk != 0)
	{
		*size = pDisk->FreeSize;
		return XSTATUS_OK;
	}
	else
	{
		*size = 0;
		return X_ERROR;
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_TR_STUB_DriveUsedSizeInKB (_in_ XCHAR *drvString,
												 _out_ XULONG *size)
{
	void* pPos = XNULL;
	XUD_DISK* pDisk = 0;

	pDisk = XUD_RES_FindEntry(drvString, &pPos);

	if(pDisk != 0)
	{
		*size = pDisk->DiskSize - pDisk->FreeSize;
		return XSTATUS_OK;
	}
	else
	{
		*size = 0;
		return X_ERROR;
	}
}

