/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: 


\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "xdebug.h"

/*****************************************************************************\
  \Constants
\*****************************************************************************/



/*****************************************************************************\
  \Definitions
\*****************************************************************************/



/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* DISKMON variables */
static XULONG actualDiskSize = 0;
static XULONG DiskSizeLimit = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDeletionMode (
            _out_ XDEL_MODE *pMode)
{

    XSTATUS ret_stat = X_OK;

    *pMode = E_XDEL_MODE_AUTO;

    return ret_stat ;
}


/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_GetMinimumRecordingDiskSize (
        _out_ XULONG *pSize)
{

	/* TBD */
    return X_ERROR;
}



/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetDestinationClients(_in_ XLOCATOR * pDest,
                                           _out_ int * pNum_xclients,
                                           _out_ XCLIENT_ID * pXclient_id)
{

    XSTATUS         stat = X_OK;

	/* TBD */
    *pNum_xclients = 0;
    return stat;
}



/*===========================================================================*/
XSTATUS XPVR_RB_GetReviewBufferInfo (
        _in_ XPVR_RB_HANDLE rb_handle,
        _out_ XPVR_RB_INFO *pRb_info)
{


    /* TBD */
    return X_ERROR;
}


/* DiskMon module does not exists from XTV6 2.0.4 */
/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_IsRecordingAllowed (XBOOL *is_allowed)
{


	XULONG  recordingLimit = 0;


    *is_allowed = (actualDiskSize > recordingLimit);

    return X_OK;
}

/* DiskMon module does not exists from XTV6 2.0.4 */
/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_GetCurrentLimit (XULONG *limit)
{


    *limit = DiskSizeLimit;
    return X_OK;
}

/* DiskMon module does not exists from XTV6 2.0.4 */
/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_AddToSizeLimit(XLONG size)
{


    XULONG disk_size = 0;
    XSTATUS stat = X_OK;

#ifdef STUB_CODE
    if ((DiskSizeLimit + size) < 0) {
        XDEBUG_TRACE1_1 ("can't add size %d -limit will be less then 0\n", size);
    }
    else {
        stat = XUTIL_DiskSizeInKB (&disk_size);
        if ((stat == X_OK) && ((DiskSizeLimit + size) > disk_size)) {
            XDEBUG_TRACE1_2 ("can't add size %d -limit will be more then disk size %d\n", size, disk_size);
        }
    }
    /*we change limit only if disk size won't get to big*/
    if (stat == X_OK)
        DiskSizeLimit += size;
#endif

	/* TBD */
	stat = X_ERROR;
    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFreeSizeInKB (XULONG *size _out_)
{

    XSTATUS stat = X_OK;

#ifdef STUB_CODE

    XTVFSSpaceInfo disk;
    static XULONG lastFreeSizeKb = 0; /* save last value for queries
                                        when the disk power is off */
    *size = 0;

    if (stat == X_OK)
        stat = XTVFS_DiskFreeSpace(XTV_DRIVE, & disk);

    if (stat == XTVFS_E_POWER) /* disk power is off */
    {
        *size = lastFreeSizeKb;
        stat = X_OK;
    }
    else {
        if (stat == X_OK)
            stat = XUTIL_DISK_FsSizeToPscSize(disk.diskfreespace, size);
        if (stat == X_OK)
            lastFreeSizeKb = *size;
    }
#endif

	/* TBD */		
	stat = X_ERROR;
    return stat;
}


#ifdef PC_TEST
XSTATUS XMW_LOCATOR_IsSame (
                            _in_ const  XLOCATOR                *pFirst_locator,
                            _in_ const  XLOCATOR                *pSecond_locator,
                            _out_ XBOOL                 *pIs_same)
{
   *pIs_same = XFALSE;
   return X_OK;
}

XSTATUS XMW_LOCATOR_IsSameService (
                            _in_ const  XLOCATOR_EVENT  *pFirst_locator,
                            _in_ const  XLOCATOR_EVENT  *pSecond_locator,
                            _out_ XBOOL         *pIs_same_service)
{
   *pIs_same_service = XFALSE;
   return X_OK;
}

XSTATUS XMW_LOCATOR_GetType(_in_ const XLOCATOR    *locator,
                                  _out_ XUCHAR      *pLocator_type)
{
    return X_ERROR;
}



#define XLOCATOR_TAG(pXlocator) (pXlocator)->type.file.tag

#define XLOCATOR_TAG_NULL                   11

XSTATUS XMW_LOCATOR_MakeNull( _out_ XLOCATOR    *pNull_locator)
{
    XLOCATOR_TAG(pNull_locator) = XLOCATOR_TAG_NULL;
    return XSTATUS_OK;
}

#endif
