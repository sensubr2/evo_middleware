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
#ifdef FAT_SUPPORT

#include <string.h>

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include "mwpcdisk.h"
#endif

#if (USE_FLOPPY)
BOOLEAN fl_change_line(word driveno);
#endif


extern int card_device_type[2];


/* BOOLEAN check_media_entry(int driveno)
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
BOOLEAN check_media_entry(int driveno)      /*__fn__*/
{
    /* Call media. mount if you can */
    return(check_media(driveno, TRUE, FALSE));
}


/* BOOLEAN check_media_io(int driveno, BOOLEAN raw)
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

BOOLEAN check_media_io(int driveno, BOOLEAN raw)    /*__fn__*/
{
    /* If raw is true we instruct check_media not to mount */
    return(check_media(driveno, FALSE, raw));
}



/* BOOLEAN check_media(int driveno, BOOLEAN mount)
*
*  Return TRUE is it is okay to proceed with IO on a drive
*
*  Inputs:
*   int     driveno;        Drive number 0 .. NDRIVES
*   BOOLEAN mount ;         If FALSE return failure if the current mount
*                           was aborted and a new mount was done.
*   BOOLEAN do_not_mount;   If TRUE do not mount the disk (raw)
*
*/


BOOLEAN check_media(int driveno, BOOLEAN mount_is_not_error, BOOLEAN do_not_mount) /*__fn__*/
{
    int media_status;
/*removing critical error handler because we dont have console to enter input*/
#if 0
    int user_request;
#endif /* #if 0 */

    DDRIVE *pdr;
    BOOLEAN ret_val;
#ifdef ERTFS_DEBUG
    printf ( "\n Calling check_media() driveno[%d]", driveno );
#endif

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
                 if (pc_i_dskopen(driveno))
                {
                    ret_val = mount_is_not_error;
                    break;
                }
                else
                {

/*removing critical error handler because we dont have console to enter input*/
#if 0
                    user_request = critical_error_handler(driveno,CRERR_BAD_FORMAT, 0);
                    if (user_request == CRITICAL_ERROR_ABORT)
                    {
#endif
                        ret_val = FALSE;
                        break;
 //                 }
                }
            }
        }
        else
        {
/*removing critical error handler because we dont have console to enter input*/
#if 0
            user_request = critical_error_handler(driveno,media_status, 0);
            if (user_request == CRITICAL_ERROR_ABORT)
            {
#endif
                /* Abort the current mount */
                if (pdr->opencount)
                        pc_dskfree((int)driveno,TRUE);
                ret_val = FALSE;
                break;
  //        }
            /* else retry */
        }
    }
    return(ret_val);
}

BOOLEAN ide_chk_media_change(int driveno);


int check_media_status(int driveno)     /*__fn__*/
{
    DDRIVE *pdr;
    int socket;
    int drive_lun;
#if (USE_PCMCIA_ATA || USE_TRUE_IDE || USE_PCMCIA_SRAM)
    dword current_power_count;
    char serial[62];
#endif

#ifdef ERTFS_DEBUG
    printf ( "\ncheck_media_status()");
#endif

    socket = drno_to_socket(driveno);
    pdr = mem_drives_structures+driveno;

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
   if (drno_to_devtype(driveno) == DEV_PCMCIA_ATA ||
            (drno_to_devtype(driveno) == DEV_TRUE_IDE_ATA) )
   {
       drive_lun = drno_to_devlun(driveno);

       current_power_count = pcntrl_get_power_count();
       if ( card_device_type[socket] == PCMCIA_ATA_DEVICE )
       {
          if (current_power_count != pdr->current_power_count)
            card_down(driveno);
       }
       pdr->current_power_count = current_power_count;

        /* Check if a card is installed and powered up */
        if (!card_installed(driveno))
        {
            card_down(driveno);
            return(CRERR_NO_CARD);
        }

        /* Try to access it as an ATA card */
        /* Note: Power down clears the ATA status */
        /* calling ide_chk_media.. Atapi devices can detect a media change */
       if (ide_chk_media_change(drive_lun) || card_device_type[socket] == PCMCIA_NO_DEVICE)
       {
            if (card_is_ata(driveno))
                card_device_type[socket] = PCMCIA_ATA_DEVICE;
            else
            {
                card_down(driveno);
                return(CRERR_BAD_CARD);
            }
            /* Now reset the drive */
            if (!ide_drive_open(drive_lun))
            {
                card_down(driveno);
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
                   if (memcmp((const void*)serial, (const void*)pdr->drv_serial_number,60) != 0)
                   {
                        card_down(driveno);
                        return(CRERR_CHANGED_CARD);
                    }
                }
            }
        }
   }
#endif
#if (USE_PCMCIA_SRAM)
   if (drno_to_devtype(driveno) == DEV_PCMCIA_SRAM)
   {
       drive_lun = drno_to_devlun(driveno);

       current_power_count = pcntrl_get_power_count();
       if ( card_device_type[socket] == PCMCIA_SRAM_DEVICE)
       {
          if (current_power_count != pdr->current_power_count)
            card_down(driveno);
       }
       pdr->current_power_count = current_power_count;

        /* Check if a card is installed and powered up */
       if (!card_installed(driveno))
       {
        card_down(driveno);
        return(CRERR_NO_CARD);
       }

       /* Try to access it as an sram card */
       /* Note: Power down clears the DEVICE typestatus */
        if (card_device_type[socket] == PCMCIA_NO_DEVICE)
        {
            if (card_is_sram(driveno))
                card_device_type[socket] = PCMCIA_SRAM_DEVICE;
            else
            {
                card_down(driveno);
                return(CRERR_BAD_CARD);
            }
            /* Now reset the drive */
            if (!sram_open(driveno))
            {
                card_down(driveno);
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
                    if (memcmp(serial, pdr->drv_serial_number,60) != 0)
                   {
                        card_down(driveno);
                        return(CRERR_CHANGED_CARD);
                    }
                }
            }
        }
   }
#endif

#if (USE_FLOPPY)
   if (drno_to_devtype(driveno) == DEV_FLOPPY)
   {
       drive_lun = drno_to_devlun(driveno);

        /* Check if we got  a change */
        if (fl_change_line((word)drive_lun))
        {
            /* Force establish media to clear change line */
            card_down(driveno);
            /* Return NO card if drive is empty */
            if (!card_installed(driveno))
            {
                card_down(driveno);
                return(CRERR_NO_CARD);
            }
            card_down(driveno);
            return(CRERR_CHANGED_CARD);
        }
    }
#endif
#if (USE_RAMDISK || USE_ROMDISK)
    return(0);
#endif
    return(0);
}

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
