/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* devio functions
*
*
*/
#include "pcdisk.h"
extern XSTATUS XHClose(int driveno);




/* Let drno_to_socket return the unit number for the device type */
int drno_to_socket(int driveno)             /*__fn__*/
{
    ARGSUSED_INT(driveno);
    return(0);
}




int drno_to_lockunit(int driveno)               /*__fn__*/
{
    if (driveno >= FIRST_TRUE_IDE_ATA_UNIT
        && driveno < (FIRST_TRUE_IDE_ATA_UNIT+N_TRUE_IDE_ATA_UNITS))
        return(FIRST_TRUE_IDE_ATA_UNIT);
    return(0);
}




int devio_open(int driveno) /* __fn__ */
{
    int ret_val=TRUE;
    ret_val = IdePartitionInit(driveno);
    return(ret_val);
}

void devio_close(int driveno) /* __fn__ */
{
int drive_lun;

    drive_lun = drno_to_devlun(driveno);

    OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
    XHClose(drive_lun);
    trueide_card_down(0);
    OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
}


int card_failed_handler(int driveno, DDRIVE *pdr)   /* __fn__ */
{
int ret_val;

    trueide_card_down(0);

    ret_val = critical_error_handler(driveno,CRERR_CARD_FAILURE, 0);

    if (ret_val == CRITICAL_ERROR_ABORT)
    {
        /* Abort the current mount */
        if (pdr->opencount)
                pc_dskfree((int)driveno,TRUE);
    }
    return(ret_val);
}



int devio_read(int driveno, dword blockno, byte * buf, word n_to_read, int raw) /* __fn__ */
{
XHddLow_Status status;
/* dword bad_block; */
DDRIVE *pdr;
int drive_lun;
   XSTATUS res;

    drive_lun = drno_to_devlun(driveno);
    pdr = mem_drives_structures+driveno;

	if(!raw){		/* map to partition */
		if(X_OK != MapLba(driveno, &blockno, n_to_read))
			return FALSE;
	}
try_again:
    /* Check if disk is accessable and hasn't changed since mounted */
    if (!check_media_io(driveno, raw))
        goto bailout;

    /* Read the current up-down power count */

    /* try the read */
    OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
    /*if (ide_io(drive_lun, blockno, buf, n_to_read , READING, raw)) SZak */
	res = XHddLowRead(drive_lun, blockno, buf, n_to_read);
#ifdef DEBUG_LOW
    XDBG_Printf ("\n XHddLowRead(%u, %d) = %d %c \n", blockno, n_to_read, res, *buf);
#endif /*DEBUG_LOW*/

	if (X_OK == res)
    {
        OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
        return(TRUE);
    }
    else
    {

        OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
        /* pc = drno_to_controller(drive_lun);   SZak */
        /* IO failed, If we got a power condition try again */
		status = XHddLowGetStatus(driveno);       
        /* Internal error. Bad arguments to the driver ?? 
            This should not happen under normal circumstances */
/*            if (pc->error_code == IDE_ERC_ARGS)  SZak */
        if (status == XHddLow_ARGS_ERROR)
            goto bailout;

    /* Bus error. The interface hung up where it shouldn't have .
        Either abort or we'll reset and try it again */
/*            else if (pc->error_code == IDE_ERC_BUS || 
                pc->error_code == IDE_ERC_TIMEOUT)   SZak */
        else if (status == XHddLow_BUS_ERROR || 
                status == XHddLow_TIMEOUT)
        {
BUS_ERROR_HANDLER:
            if (card_failed_handler(driveno, pdr)==CRITICAL_ERROR_ABORT)
                goto bailout;
            else
                goto try_again;
        }
        /* Controller returned with error bit set in the status register */
        else /* if (pc->error_code == IDE_ERC_STATUS) */
        {
/* Use goto here because we want this code documented but unused */
           goto BUS_ERROR_HANDLER;
        }   
    }   


bailout:
    return(FALSE);
}



int devio_write(int driveno, dword blockno, byte * buf, word n_to_write, int raw) /* __fn__ */
{
	XHddLow_Status status;
	DDRIVE *pdr;
	int drive_lun;
	XSTATUS stat;

    drive_lun = drno_to_devlun(driveno);
 
	if(!raw){		/* map to partition */
		if(X_OK != MapLba(driveno, &blockno, n_to_write))
			return FALSE;
	}

    pdr = mem_drives_structures+driveno;
    
try_again:
    /* Check if disk is accessable and hasn't changed since mounted */
    if (!check_media_io(driveno, raw))
        goto bailout;


    OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
    /* try the write */
    /*if (ide_io(drive_lun, blockno, buf, n_to_write , WRITING, raw))  SZak */
   stat = XHddLowWrite(drive_lun, blockno, buf, n_to_write); 	
#ifdef DEBUG_LOW
   XDBG_Printf ("\n XHddLowWrite(%u, %d) = %d %c \n", blockno, n_to_write, stat, *buf);
#endif /*DEBUG_LOW*/
   if (X_OK == stat)
    {
        OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
        return(TRUE);
    }
    else
    {
        OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
        /* pc = drno_to_controller(driveno); SZak */
			XDBG_Printf("SZ@NDS XHddLowWrite failed !!! \n");

        /* Internal error. Bad arguments to the driver ?? 
            This should not happen under normal circumstances */
        /*if (pc->error_code == IDE_ERC_ARGS) SZak */
		status = XHddLowGetStatus(driveno);       
        if (status == XHddLow_ARGS_ERROR)
            goto bailout;
        /* Timeout or controller returned error status.. we'll retry */
        else
        {
            if (card_failed_handler(driveno, pdr)==CRITICAL_ERROR_ABORT)
                goto bailout;
            else
                goto try_again;
        }
    }

bailout:
    return(FALSE);
}
#if (USE_PREERASE_SECTORS)
int devio_erase(int driveno, dword blockno, word n_to_erase, int raw) /* __fn__ */
{
int ret_val;
int drive_lun;

    ret_val = TRUE;
    return(ret_val);
}
#endif


int devio_read_serial(int driveno, char *pserialno) /* __fn__ */
{
int ret_val;
    ret_val = FALSE;
//        OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
       /* ret_val = ide_read_serial(drno_to_devlun(driveno), pserialno); SZak */
        ret_val = X_OK == XHddLowGetSerialNumber(drno_to_devlun(driveno), pserialno);
//        OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))

    return(ret_val);
}
