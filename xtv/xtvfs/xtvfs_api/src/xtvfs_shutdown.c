/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: XTVFS Shut down API, closes XTVFS for STB reboot.

  ===========================================================================
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvfsapi.h"
#include "xtvfs.h"
#include "extent.h"
#include "xtvdisk.h"
#include "xtvfstask.h"
#include "xtvfsdeltask.h"
#include "inout.h"
#include "xtvhdwrap.h"
#include "xporting.h"
#include "xtvfsutil.h"
#include "msd_high.h"
#include "xtvfstask.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_shutdown.c",XFS) 
#define TIME_OUT  10  /* Seconds */


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
void InOutFinish(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/



/*===========================================================================*/
XTVFSSTATUS XTVFS_ShutDown(void)
/*!<
  \Description: Closes XTVFS for reboot.
		Performing the following stages:
		> boosting up deletion task parameters to finish processing the whole messages in the deletion task queue.
		> wait for all XTVFS clients in semaphor queue
		> mark XTVFS as unavailable for further calls
		> waiting for deletion task
		> kill deletion task
		> closing all PC_FILE descriptors (skip ext handles - they will be 
		  closed with the stream handle).
		> Traverse all PC_FILE handles to make sure all files are closed.
		> write FAT to disk
		> set clear bit in FAT
		> Unmount the disk from the XTVFS and from the FS driver.
		> Un init XTVFS
	
	    NOTE : Currently, the box must be restart after calling XTVFS_ShutDown !!!!!
		(Basically because the XTVFS semaphores are not freed during the shut down process).

  \Parameters: None.
  \Returns:
         XTVFS_SUCCEED if shut down succeeded.
\*---------------------------------------------------------------------------*/
#undef FNAME_
#define FNAME_ "XTVFS_ShutDown"
#undef FTIME_
#define FTIME_ XTVFS_ShutDown_Time_
{
	XTVFSSTATUS			status = XTVFS_ERROR, close_stat = XTVFS_SUCCEED;
	PC_FILE				*pfile;
	xtvfsFile			fd;
	XULONG				FTIME_;
	int					i;
    int                 ppartno;
	char                PpartPath[] = "A:";
    int                 do_action = 0;
	XDEBUG_DEFINE_FUNC(XTVFS_ShutDown); 
	XDEBUG_APIENTER_0(0u,""); 

	/* If XTVFS is not initialized yet, exit with error */
	if(!XtvFsInitialised()) {
		XERR_RAISE(status,XTVFS_E_INIT); 
	}
	

    for(ppartno = 0; ppartno < MAX_NUM_PHYS_PARTS; ppartno++){
		/*ppart is not opened ,go to the next one*/
 		if(!IS_OPEN_PPART(ppartno)) {
			continue;
 		}
		XtvfsSetState(ppartno,XTVFS_STATE_SHUTDOWN_IN_PROCESS);

		/*Set current ppart name*/
		PpartPath[0] = (char) (PpartPath[0] + ppartno);
		XtvfsEventNotify(PpartPath, XTVFS_EVENT_UMOUNT);
		/* Make sure all other clients finished their business with XTVFS. Instead of just wait for the In
	       semaphore, use delays, in order to allow also lower priority tasks to finish their calls to 
	       the XTVFS. In any case, we have upper limitation on the waiting loop */
		i = 0;
		while ( (GetInCount(ppartno) > 0) && (i < TIME_OUT) ) {
			X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec() ); /* wait a sec... */
			i ++;
		}
		if(GetInCount(ppartno) > 0){
			XDEBUG_ERROR_2(0u," ppartno = %d, Timeout expired (=%d Sec), but some clients didn't finish their business with XTVFS!!!!!",ppartno,TIME_OUT);
		}
	}
		
	/* Grab exclusive access to XTVFS, and mark XTVFS as un-init. It blocks any further calls to 042 interface */
	OS_CLAIM_FSCRITICAL()
	XtvFsUnInit();	
	OS_RELEASE_FSCRITICAL()	
	XDEBUG_LOW_REPORT_0(0u, "XTVFS was marked as not initialized \n");

#ifdef XTVFS_TASK
	if ( BackgroundFreeChainIsBuisy() ) {
		XDEBUG_LOW_REPORT_0(0u, "Let the deletion task finish its work \n");
		XTVFS_TASK_AccelerateDeletionTask();
	}
	XDEBUG_LOW_REPORT_0(0u, "Kill the deletion task \n");
	/* Send a "kill" message to the task, and wait till the task has been killed */
	/* Save the task handle for later */
	if (X_OK != XTVFS_TASK_Term()) {
		XDBG_Printf ("Deletion Task Termination failed!!!!!\n");
	}
#endif

	/* Grab exclusive access to all physical partitions */
    for(ppartno = 0; ppartno < MAX_NUM_PHYS_PARTS; ppartno++){
        /* Requesting the ppart's In/Out semaphore.
         * Avoided using the (In_NoPowerCheck) Macro here since we can't return from here in case of an error. */
        FTIME_ =  XtvCurrentTime();
        status = InFunc(ppartno, POWER_CHECK_NOT_NEEDED);
        if (XTVFS_SUCCEED != status) {
			XDEBUG_ERROR_2(0u,"XTVFS_ShutDown: InFunc for ppartno = %d failed, status = %d !!!!!", ppartno, status);
            /* Release all the semaphores that were claimed. */
            while( ppartno >= 0 ) {
                Out(ppartno, FNAME_, FTIME_);
                ppartno--;
            }
            XERR_GO(XTVFS_SUCCEED == status); 
        }
	}

	/* Close all PC_FILE descriptors (skip ext handles - they will be closed when closing the stream handles) */
	for ( fd = 0 ; fd < pc_nuserfiles(); fd++,do_action = 0) {
		pfile = pc_fd2file(fd, 0);
		OS_CLAIM_FSCRITICAL()
		if (pfile && !IsFileExtent(pfile->pobj) ) {
			do_action = 1;
		}
		OS_RELEASE_FSCRITICAL()
		/* every open file, which is not ext */
		if (do_action ) {
			/* issue an error message - file should be closed prior to shut down */
			XDEBUG_ERROR_1(0u,"OB@NDS : XTVFS_ShutDown: file still open (%d)!!!!!", fd);
			/* Extent file close (if the file is a data file, nothing will be done) */
 			ExtClose(fd);
			/* close the file itself, flushes file and write inode */
			close_stat = po_close(fd);
			if ( close_stat ) { /* close failed - issue a warning */
				XDEBUG_ERROR_1(0u,"OB@NDS : XTVFS_ShutDown : failed to close handle %d !!!!! ", fd);
			}
		}
	}

	/*   > Traverse all PC_FILE handles to make sure all files are closed. */
	for ( fd = 0 ; fd < pc_nuserfiles(); fd++) {
		pfile = pc_fd2file(fd, 0);
		if ( pfile ) {
			XDEBUG_ERROR_1(0u,"OB@NDS:XTVFS_ShutDown: file was not closed at first traverse (%d)!!!!!",fd);
			/* Extent file close (if the file is a data file, nothing will be done) */
			ExtClose(fd);
			/* close the file itself, flushes file and write inode */
			close_stat = po_close(fd);
			if ( close_stat ) { /* close failed - issue a warning */
				XDEBUG_ERROR_1(0u,"OB@NDS : XTVFS_ShutDown : failed to close handle %d (second traverse) !!!!! ", fd);
			}			
		}
	}
    for(ppartno = 0; ppartno < MAX_NUM_PHYS_PARTS; ppartno++){
		/*ppart is not opened ,go to the next one*/
		if(IS_OPEN_PPART(ppartno)) {
			
			/*   > write FAT to disk */
			OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));      /* Grab exclusive access to the logical partition */
			status = pc_flushfat(ppartno,DATA_PARTITION);
			OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
			OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));      /* Grab exclusive access to the logical partition */
			status |= pc_flushfat(ppartno,STREAM_PARTITION);
			OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
			/* Set clear bit in FAT */
			
			XtvfsUtilClosePpart(ppartno,TRUE);
		}

		if(IS_BOUND_PPART(ppartno)) {
			UnBindPpartByNo(ppartno) ; 
		}
	}

	/* close FS release memory resources: contex data, blk buffers etc. */
	/* ClearMemoryInitialisedFlag(ppartno); static memory flag */
	ExtentFinish();				  /* uninit extent manager flag */

	/* Release all pparts' In/Out semaphore */
    for(ppartno = 0; ppartno < MAX_NUM_PHYS_PARTS; ppartno++) {
		Out(ppartno,FNAME_, FTIME_);
	}

	 /*This is remarked since: 1. it might work if we call twice and we removed the flag used to be at the past.
	                           2.We already call it for every disk init.
							   3. It should be handled by Registration layer.
	 */
	 /*UnInitXHddLow(); 			   uninit XHddLow flag */
	 /*XtvFsSemUnInit();*/            /* uninit semaphores initialization flag */


	/* Ofer : NOTE !!! - this shut down API does not release the semaphores created by XTVFS init 
	    process !!!!! */

    /*clear xtvfs init flag*/
	XtvFsUnInit();
    for(ppartno = 0; ppartno < MAX_NUM_PHYS_PARTS; ppartno++){
        XtvfsSetState(ppartno,XTVFS_STATE_INIT_NOT_INITIALISED);
	}
	XDBG_Printf (" XTVFS_ShutDown calling InOutFinish and XtvFsSemUnInit \n");
	InOutFinish();
	XtvFsSemUnInit();             /* uninit semaphores initialization flag */
	XtvfsClusterBufferFreeAll();
	XTVFS_ObserverUnRegisterAll();
	XTVFS_DetachAllPowerObservers();
	XBIT_FreeBitMap();
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	set_errno(status);
	return status;
}
/*===========================================================================*/
