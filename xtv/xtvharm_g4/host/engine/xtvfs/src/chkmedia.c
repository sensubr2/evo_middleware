/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* Media check functions
*
*
*/
#include <string.h>
#include "pcdisk.h"
#include "XtvHdWrap.h"


extern int card_device_type[2];


#define SERIAL_NUMBER_LENGHT 18		/* Originally 60 */
/* int check_media_entry(int driveno)
*
*  Called from the top of the API
*  Return TRUE if the drive is mounted and it is okay to proceed with IO on
*  a drive
*
*  This routine is called from the top of the io layer. If the drive is
*  Not mounted it may be (re)mounted as a result of this call and the call
*  will return TRUE (it is okay to proceed). A similar call, check_media_io(),
*  is called from a lower layer. It too may end up re-mounting the drive
*  but it will return FALSE since it would be dangerous to proceded from a
*  lower layer to access a newly mounted disk.
*
*  Inputs:
*   int     driveno;        Drive number 0 .. NDRIVES
*
* Outputs:
*   TRUE if is mounted and it is okay to proceed with IO
*   FALSE  if the drive can't be used and the user did not
*   replace it with a usable disk
*
*
*/


int check_media_entry(int driveno)      /*__fn__*/
{
    /* Call media. mount if you can */
    return(check_media(driveno, TRUE, FALSE));
}


/* int check_media_io(int driveno, int raw)
*
*  Called from the IO layer
*  Return TRUE if the drive is mounted and it is okay to proceed with IO on
*  a drive. If this call caused the
*
*  Inputs:
*   int     driveno;        Drive number 0 .. NDRIVES
*
* Outputs:
*   TRUE if is mounted and it is okay to proceed with IO
*   FALSE  if the drive can't be used and the user did not
*   replace it with a usable disk
*
*
*/

int check_media_io(int driveno, int raw)    /*__fn__*/
{
    /* If raw is true we instruct check_media not to mount */
    return(check_media(driveno, FALSE, raw));
}



/* int check_media(int driveno, int mount)
*
*  Return TRUE is it is okay to proceed with IO on a drive
*
*  Inputs:
*   int     driveno;        Drive number 0 .. NDRIVES
*   int mount ;         If FALSE return failure if the current mount
*                           was aborted and a new mount was done.
*   int do_not_mount;   If TRUE do not mount the disk (raw)
*
*/


int check_media(int driveno, int mount_is_not_error, int do_not_mount) /*__fn__*/
{
    int media_status;
    int user_request;
    DDRIVE *pdr;
    int ret_val = TRUE;

    pdr = mem_drives_structures+driveno;

    while (1)
    {
        media_status = check_media_status(driveno);
    /* Floppy. Automatically handle media change if in the top of api
       and floppy is flushed */
        if (
            media_status == CRERR_CHANGED_CARD &&
            (mount_is_not_error || do_not_mount) &&
            !((pdr->opencount && pdr->fat_is_dirty) || (pdr->opencount && pc_test_all_fil(pdr)))
           )
        {
            /* Abort the current mount */
            if (pdr->opencount)
                    pc_dskfree((int)driveno,TRUE);
            media_status = 0;
        }

        if (!media_status)
        {
            if (pdr->opencount || do_not_mount)
            {
                ret_val = TRUE;
                break;
            }
            else
            {
/*
				if(driveno){
					if(!mem_drives_structures->opencount)
						pc_i_dskopen(0);		
				}
*/
                if (pc_i_dskopen(0))
                {
                    ret_val = mount_is_not_error;
                    break;
                }
                else
                {
                    user_request = critical_error_handler(driveno,CRERR_BAD_FORMAT, 0);
                    if (user_request == CRITICAL_ERROR_ABORT)
                    {
                        ret_val = FALSE;
                        break;
                    }
                }
            }
        }
        else
        {
            user_request = critical_error_handler(driveno,media_status, 0);
            if (user_request == CRITICAL_ERROR_ABORT)
            {
                /* Abort the current mount */
                if (pdr->opencount)
                        pc_dskfree((int)driveno,TRUE);
                ret_val = FALSE;
                break;
            }
            /* else retry */
        }
    }
    return(ret_val);
}

//int ide_chk_media_change(int driveno);


int check_media_status(int driveno)     /*__fn__*/
{
    DDRIVE *pdr;
    int socket;
    int drive_lun;
    char serial[62];

    socket = 0;
    pdr = mem_drives_structures+driveno;


   drive_lun = drno_to_devlun(driveno);



    /* Try to access it as an ATA card */
    /* Note: Power down clears the ATA status */
    /* calling ide_chk_media.. Atapi devices can detect a media change */
//       if (ide_chk_media_change(drive_lun) || card_device_type[socket] == PCMCIA_NO_DEVICE)
   if (XHddLowChkMediaChange(drive_lun) || card_device_type[socket] == PCMCIA_NO_DEVICE)
   {
		XHddLow_DRIVE_INFO info;
		info.StructureSize = sizeof(XHddLow_DRIVE_INFO);
        card_device_type[socket] = PCMCIA_ATA_DEVICE;
        /* Now reset the drive */
        if (XHOpen(drive_lun, &info))
        {
		   trueide_card_down(0);
            return(CRERR_BAD_CARD);
        }
        /* OK. We know that we've got a disk installed.
            Now check for a volume change */
        if (pdr->opencount)
        {
            OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
            if (!devio_read_serial(driveno, serial))
            {
                OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
                return(CRERR_CHANGED_CARD);
            }
            OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))

            if (pdr->drv_serial_number[0])
            {
                if (memcmp(serial, pdr->drv_serial_number,SERIAL_NUMBER_LENGHT) != 0)
               {
					trueide_card_down(0);
                    return(CRERR_CHANGED_CARD);
                }
            }
        }
    }

    return(0);
}



