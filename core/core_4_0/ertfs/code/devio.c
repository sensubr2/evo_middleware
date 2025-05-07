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

#ifdef FAT_SUPPORT

#include "mwpcdisk.h"

/* Let drno_to_socket return the unit number for the device type */
int drno_to_socket(int driveno)             /*__fn__*/
{
#if (USE_PCMCIA_ATA)
    if (driveno >= FIRST_PCMCIA_ATA_UNIT 
        && driveno < (FIRST_PCMCIA_ATA_UNIT+N_PCMCIA_ATA_UNITS))
        return(driveno - FIRST_PCMCIA_ATA_UNIT);
#endif
#if (USE_PCMCIA_SRAM)
    if (driveno >= FIRST_PCMCIA_SRAM_UNIT 
        && driveno < (FIRST_PCMCIA_SRAM_UNIT+N_PCMCIA_SRAM_UNITS))
        return(driveno - FIRST_PCMCIA_SRAM_UNIT);
#endif
    ARGSUSED_INT(driveno);
    return(0);
}

int drno_to_devlun(int driveno)             /*__fn__*/
{
#if (USE_FLOPPY)
    if (driveno >= FIRST_FLOPPY_UNIT 
        && driveno < (FIRST_FLOPPY_UNIT+N_FLOPPY_UNITS))
        return(driveno - FIRST_FLOPPY_UNIT);
#endif
#if (USE_PCMCIA_ATA)
    if (driveno >= FIRST_PCMCIA_ATA_UNIT 
        && driveno < (FIRST_PCMCIA_ATA_UNIT+N_PCMCIA_ATA_UNITS))
    {
#if (USE_TRUE_IDE)
        return(driveno - FIRST_TRUE_IDE_ATA_UNIT);
#else
        return(driveno - FIRST_PCMCIA_ATA_UNIT);
#endif
    }
#endif
#if (USE_PCMCIA_SRAM)
    if (driveno >= FIRST_PCMCIA_SRAM_UNIT 
        && driveno < (FIRST_PCMCIA_SRAM_UNIT+N_PCMCIA_SRAM_UNITS))
    {
        return(driveno - FIRST_PCMCIA_SRAM_UNIT);
    }
#endif
#if (USE_TRUE_IDE)
    if (driveno >= FIRST_TRUE_IDE_ATA_UNIT 
        && driveno < (FIRST_TRUE_IDE_ATA_UNIT+N_TRUE_IDE_ATA_UNITS))
        return(driveno - FIRST_TRUE_IDE_ATA_UNIT);
#endif
#if (USE_RAMDISK)
    if (driveno >= FIRST_RAMDISK_UNIT 
        && driveno < (FIRST_RAMDISK_UNIT+N_RAMDISK_UNITS))
        return(driveno - FIRST_RAMDISK_UNIT);
#endif
#if (USE_ROMDISK)
    if (driveno >= FIRST_ROMDISK_UNIT 
        && driveno < (FIRST_ROMDISK_UNIT+N_ROMDISK_UNITS))
        return(driveno - FIRST_ROMDISK_UNIT);
#endif
    return(0);
}


int drno_to_lockunit(int driveno)               /*__fn__*/
{
#if (USE_FLOPPY)
    if (driveno >= FIRST_FLOPPY_UNIT 
        && driveno < (FIRST_FLOPPY_UNIT+N_FLOPPY_UNITS))
        return(FIRST_FLOPPY_UNIT);
#endif
#if (USE_PCMCIA_ATA)
    if (driveno >= FIRST_PCMCIA_ATA_UNIT 
        && driveno < (FIRST_PCMCIA_ATA_UNIT+N_PCMCIA_ATA_UNITS))
        return(FIRST_PCMCIA_ATA_UNIT);
#endif
#if (USE_PCMCIA_SRAM)
    if (driveno >= FIRST_PCMCIA_SRAM_UNIT 
        && driveno < (FIRST_PCMCIA_SRAM_UNIT+N_PCMCIA_SRAM_UNITS))
        return(FIRST_PCMCIA_SRAM_UNIT);
#endif
#if (USE_TRUE_IDE)
    if (driveno >= FIRST_TRUE_IDE_ATA_UNIT 
        && driveno < (FIRST_TRUE_IDE_ATA_UNIT+N_TRUE_IDE_ATA_UNITS))
        return(FIRST_TRUE_IDE_ATA_UNIT);
#endif
#if (USE_RAMDISK)
    if (driveno >= FIRST_RAMDISK_UNIT 
        && driveno < (FIRST_RAMDISK_UNIT+N_RAMDISK_UNITS))
        return(FIRST_RAMDISK_UNIT);
#endif
#if (USE_ROMDISK)
    if (driveno >= FIRST_ROMDISK_UNIT 
        && driveno < (FIRST_ROMDISK_UNIT+N_ROMDISK_UNITS))
        return(FIRST_ROMDISK_UNIT);
#endif
    return(0);
}



int drno_to_devtype(int driveno)                /* __fn__ */
{

#if (USE_FLOPPY)
    if (driveno >= FIRST_FLOPPY_UNIT 
        && driveno < (FIRST_FLOPPY_UNIT+N_FLOPPY_UNITS))
        return(DEV_FLOPPY);
#endif
#if (USE_PCMCIA_ATA)
    if (driveno >= FIRST_PCMCIA_ATA_UNIT 
        && driveno < (FIRST_PCMCIA_ATA_UNIT+N_PCMCIA_ATA_UNITS))
        return(DEV_PCMCIA_ATA);
#endif
#if (USE_PCMCIA_SRAM)
    if (driveno >= FIRST_PCMCIA_SRAM_UNIT 
        && driveno < (FIRST_PCMCIA_SRAM_UNIT+N_PCMCIA_SRAM_UNITS))
        return(DEV_PCMCIA_SRAM);
#endif

#if (USE_TRUE_IDE)
    if (driveno >= FIRST_TRUE_IDE_ATA_UNIT 
        && driveno < (FIRST_TRUE_IDE_ATA_UNIT+N_TRUE_IDE_ATA_UNITS))
        return(DEV_TRUE_IDE_ATA);
#endif
#if (USE_RAMDISK)
    if (driveno >= FIRST_RAMDISK_UNIT 
        && driveno < (FIRST_RAMDISK_UNIT+N_RAMDISK_UNITS))
        return(DEV_RAMDISK);
#endif
#if (USE_ROMDISK)
    if (driveno >= FIRST_ROMDISK_UNIT 
        && driveno < (FIRST_ROMDISK_UNIT+N_ROMDISK_UNITS))
        return(DEV_ROMDISK);
#endif

    return(0);
}

#if (USE_FLOPPY)
BOOLEAN floppy_io(word driveno, dword l_sector, void KS_FAR *in_buffer, word count, BOOLEAN reading);
void floppy_down(int driveno);
#endif

BOOLEAN devio_open(int driveno) /* __fn__ */
{

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
    int dev_type;
#endif
    BOOLEAN ret_val=TRUE;

printf ( "\n<%d %s> devio_open() Enter driveno[%d]", __LINE__, __FILE__, driveno );

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
    dev_type = drno_to_devtype(driveno);
    if ( dev_type == DEV_PCMCIA_ATA || dev_type == DEV_TRUE_IDE_ATA)
    {
        ret_val = ide_partition_init(driveno);
    }
#endif

    printf ( "\n<%d %s> devio_open() EXIT driveno[%d] ret_val[%d]", __LINE__, __FILE__, driveno, ret_val );
    return(ret_val);
}

void devio_close(int driveno) /* __fn__ */
{
int drive_lun;

    drive_lun = drno_to_devlun(driveno);
 
    OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
   if ( (drno_to_devtype(driveno) == DEV_PCMCIA_ATA) ||
      (drno_to_devtype(driveno) == DEV_TRUE_IDE_ATA) )
        ide_close(drive_lun);
#endif
    card_down(driveno);
    OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
}


int card_failed_handler(int driveno, DDRIVE *pdr)   /* __fn__ */
{
int ret_val;

    card_down(driveno);

    ret_val = critical_error_handler(driveno,CRERR_CARD_FAILURE, 0);
                
    if (ret_val == CRITICAL_ERROR_ABORT)
    {
        /* Abort the current mount */
        if (pdr->opencount)
                pc_dskfree((int)driveno,TRUE);
    }
    return(ret_val);
}



BOOLEAN devio_read(int driveno, dword blockno, byte * buf, word n_to_read, BOOLEAN raw) /* __fn__ */
{
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
PIDE_CONTROLLER pc;
#endif
int current_power_count;
/* dword bad_block; */
DDRIVE *pdr;
int drive_lun;
int devtype;

#ifdef ERTFS_DEBUG
    printf ( "\nCalling devio_read Enter driveno[%d] blockno[%d] n_to_read[%d]", driveno, blockno, n_to_read );
#endif /* #ifdef ERTFS_DEBUG */

    drive_lun = drno_to_devlun(driveno);
    pdr = mem_drives_structures+driveno;


try_again:
    /* Check if disk is accessable and hasn't changed since mounted */
    if (!check_media_io(driveno, raw))
        goto bailout;

    devtype = drno_to_devtype(driveno);
    /* Read the current up-down power count */
    current_power_count = pcntrl_get_power_count();
#if (USE_FLOPPY)
    if (devtype == DEV_FLOPPY)
    {
        OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
        if (floppy_io((word)drive_lun, blockno, buf, n_to_read, TRUE))
        {
            OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
            return(TRUE);
        }
        else
        {
            OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
            floppy_down(drive_lun);
            if (card_failed_handler(driveno, pdr) == CRITICAL_ERROR_RETRY)
                goto try_again;
            else
                goto bailout;
        }
    }
#endif
#if (USE_RAMDISK)
    if (devtype == DEV_RAMDISK)
    {
        if (ramdisk_io(drive_lun, blockno, buf, n_to_read, TRUE))
        {
            return(TRUE);
        }
        else
        {
                goto bailout;
        }
    }
#endif
#if (USE_ROMDISK)
    if (devtype == DEV_ROMDISK)
    {
        if (romdisk_io(drive_lun, blockno, buf, n_to_read, TRUE))
        {
            return(TRUE);
        }
        else
        {
                goto bailout;
        }
    }
#endif

#if (USE_PCMCIA_SRAM)
    if (devtype == DEV_PCMCIA_SRAM)
    {
        if (sram_io(drive_lun, blockno, buf, n_to_read, TRUE))
        {
            return(TRUE);
        }
        else
        {
                goto bailout;
        }
    }
#endif

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
   if ((devtype == DEV_PCMCIA_ATA) || (devtype == DEV_TRUE_IDE_ATA))
    {
        /* try the read */
        OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
        if (ide_io(drive_lun, blockno, buf, n_to_read , READING, raw))
        {
            OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
#ifdef ERTFS_DEBUG
            printf ( "\nCalling devio_read Enter driveno[%d] blockno[%d] n_to_read[%d] success", driveno, blockno, n_to_read );
#endif 
            return(TRUE);
        }
        else
        {
            OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
            pc = drno_to_controller(drive_lun);
            /* IO failed, If we got a power condition try again */
            if (current_power_count != pcntrl_get_power_count())
                goto try_again;
        
            /* Internal error. Bad arguments to the driver ?? 
                This should not happen under normal circumstances */
            if (pc->error_code == IDE_ERC_ARGS)
                goto bailout;

        /* Bus error. The interface hung up where it shouldn't have .
            Either abort or we'll reset and try it again */
            else if (pc->error_code == IDE_ERC_BUS || 
                    pc->error_code == IDE_ERC_TIMEOUT)
            {
BUS_ERROR_HANDLER:
                printf ( "\ndevio_read() failed" ); 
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
    }
#endif /* #if (USE_PCMCIA || USE_TRUE_IDE) */

bailout:
    return(FALSE);
}

#if (RTFS_WRITE)

BOOLEAN devio_write(int driveno, dword blockno, byte * buf, word n_to_write, BOOLEAN raw) /* __fn__ */
{
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
PIDE_CONTROLLER pc;
#endif
int current_power_count;
DDRIVE *pdr;
int drive_lun;
int devtype;

    drive_lun = drno_to_devlun(driveno);
    devtype = drno_to_devtype(driveno);
 
    pdr = mem_drives_structures+driveno;
#if (NORTELPPC)
    if (!nortel_check_write(driveno))
    {
        printf("Write not enabled for this drive\n");
    return(FALSE);
    }
#endif
    
try_again:
    /* Check if disk is accessable and hasn't changed since mounted */
    if (!check_media_io(driveno, raw))
        goto bailout;

    /* Read the current up-down power count */
    current_power_count = pcntrl_get_power_count();

#if (USE_FLOPPY)
    if (devtype == DEV_FLOPPY)
    {
        OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
        if (floppy_io((word)drive_lun, blockno, buf, n_to_write, FALSE))
        {
            OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
            return(TRUE);
        }
        else
        {
            OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
            floppy_down(driveno);
            if (card_failed_handler(driveno, pdr) != CRITICAL_ERROR_RETRY)
                goto try_again;
            else
                goto bailout;
        }
    }
#endif
#if (USE_RAMDISK)
    if (devtype == DEV_RAMDISK)
    {
        if (ramdisk_io(drive_lun, blockno, buf, n_to_write, FALSE))
        {
            return(TRUE);
        }
        else
        {
                goto bailout;
        }
    }
#endif
#if (USE_ROMDISK)
    if (devtype == DEV_ROMDISK)
    {
        if (romdisk_io(drive_lun, blockno, buf, n_to_write, FALSE))
        {
            return(TRUE);
        }
        else
        {
                goto bailout;
        }
    }
#endif

#if (USE_PCMCIA_SRAM)
    if (devtype == DEV_PCMCIA_SRAM)
    {
        if (sram_io(drive_lun, blockno, buf, n_to_write, FALSE))
        {
            return(TRUE);
        }
        else
        {
                goto bailout;
        }
    }
#endif


#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
    if ( (devtype == DEV_PCMCIA_ATA) ||  (devtype == DEV_TRUE_IDE_ATA) )
    {
        OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
        /* try the write */
        if (ide_io(drive_lun, blockno, buf, n_to_write , WRITING, raw))
        {
            OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
            return(TRUE);
        }
        else
        {
            OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
            pc = drno_to_controller(driveno);

            /* IO failed, If we got a power condition try again */
            if (current_power_count != pcntrl_get_power_count())
                goto try_again;
            /* Internal error. Bad arguments to the driver ?? 
                This should not happen under normal circumstances */
            if (pc->error_code == IDE_ERC_ARGS)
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
    }
#endif /* #if (USE_PCMCIA_ATA || USE_TRUE_IDE) */

bailout:
    return(FALSE);
}
#if (USE_PREERASE_SECTORS)
BOOLEAN devio_erase(int driveno, dword blockno, word n_to_erase, BOOLEAN raw) /* __fn__ */
{
BOOLEAN ret_val;
int drive_lun;

    drive_lun = drno_to_devlun(driveno);
    if (drno_to_devtype(driveno) == DEV_PCMCIA_ATA)
    {
        OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
        ret_val = ide_io(drno_to_devlun(driveno), blockno, 0, n_to_erase , ERASING, raw);
        OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
    }
    else
        ret_val = TRUE;
    return(ret_val);
}
#endif

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
#if (IDE_USE_ATAPI)
BOOLEAN devio_format(int driveno)                                           /* format atapi unit */
    {
    HIMAWARI_FORMAT_DESCRIPTOR  format_descriptor;
    BOOLEAN ret_val;
    int drive_lun;
    int phys_drive;
    PIDE_CONTROLLER pc;

    drive_lun = drno_to_devlun(driveno);
    if ( (drno_to_devtype(driveno) == DEV_PCMCIA_ATA) ||
            (drno_to_devtype(driveno) == DEV_TRUE_IDE_ATA)  )
        {
        pc = drno_to_controller(drive_lun);
        phys_drive = drno_to_phys(drive_lun);
        format_descriptor.dlheader.reserved=0x00;
        format_descriptor.dlheader.control_byte=0x80;
        format_descriptor.dlheader.length_msb=0x00;
        format_descriptor.dlheader.length_lsb=0x08;
        format_descriptor.capacity_descriptor.reserved=0x00;
        format_descriptor.capacity_descriptor.block_length[0]=0x00;     /* set default block length to 512 bytes */
        format_descriptor.capacity_descriptor.block_length[1]=0x02;
        format_descriptor.capacity_descriptor.block_length[2]=0x00;
        switch(pc->drive[phys_drive].medium_type_code)                  /*                         Bytes/  Sectors/             */
            {                                                           /*                  Cyl H  Sector   Track   Capacity    */
            case    0x31:                                               /* Unformatted UHD  963 8    512      32    120Mb */
            case    0x30:                                               /* Formatted UHD    963 8    512      32    120Mb */
                format_descriptor.capacity_descriptor.number_of_blocks[0]=0x00; /* set number of blocks to 246,528 */
                format_descriptor.capacity_descriptor.number_of_blocks[1]=0x03;
                format_descriptor.capacity_descriptor.number_of_blocks[2]=0xc3;
                format_descriptor.capacity_descriptor.number_of_blocks[3]=0x00;
                break;
            case    0x20:                                               /* Unformatted HD    80 2    512      18    1.44Mb*/
            case    0x24:                                               /* Formatted HD      80 2    512      18    1.44Mb*/
                format_descriptor.capacity_descriptor.number_of_blocks[0]=0x00;  /* set number of blocks to  2880 */
                format_descriptor.capacity_descriptor.number_of_blocks[1]=0x00;
                format_descriptor.capacity_descriptor.number_of_blocks[2]=0x0b;
                format_descriptor.capacity_descriptor.number_of_blocks[3]=0x40;
                break;
            case    0x26:                                               /* DMF               80 2    512      21    1.7Mb*/
                format_descriptor.capacity_descriptor.number_of_blocks[0]=0x00; /* set number of blocks to  3360 */
                format_descriptor.capacity_descriptor.number_of_blocks[1]=0x00;
                format_descriptor.capacity_descriptor.number_of_blocks[2]=0x0d;
                format_descriptor.capacity_descriptor.number_of_blocks[3]=0x20;
                break;
            case    0x22:                                               /* Formatted NEC     77 2   1024       8    1.20Mb*/
                format_descriptor.capacity_descriptor.block_length[0]=0x00;     /* set default length to 1024 bytes */
                format_descriptor.capacity_descriptor.block_length[1]=0x04;
                format_descriptor.capacity_descriptor.block_length[2]=0x00;
                format_descriptor.capacity_descriptor.number_of_blocks[0]=0x00; /* set number of blocks to  1232 */
                format_descriptor.capacity_descriptor.number_of_blocks[1]=0x00;
                format_descriptor.capacity_descriptor.number_of_blocks[2]=0x04;
                format_descriptor.capacity_descriptor.number_of_blocks[3]=0xd0;
            case    0x23:                                               /* Formatted Toshiba 80 2    512      15    1.20Mb*/
                break;
            case    0x27:                                               /* NEC-DMF           77 2    512       9    720Kb*/
                format_descriptor.capacity_descriptor.number_of_blocks[0]=0x00; /* set number of blocks to  1386 */
                format_descriptor.capacity_descriptor.number_of_blocks[1]=0x00;
                format_descriptor.capacity_descriptor.number_of_blocks[2]=0x05;
                format_descriptor.capacity_descriptor.number_of_blocks[3]=0x6a;
                break;
            case    0x11:                                               /* Formatted DD      80 2    512       9    720Kb*/
            case    0x10:                                               /* Unformatted DD    80 2    512       9    720Kb*/
                format_descriptor.capacity_descriptor.number_of_blocks[0]=0x00; /* set number of blocks to  1440 */
                format_descriptor.capacity_descriptor.number_of_blocks[1]=0x00;
                format_descriptor.capacity_descriptor.number_of_blocks[2]=0x05;
                format_descriptor.capacity_descriptor.number_of_blocks[3]=0xa0;
                break;
            default:
                return(FALSE);
            }
        OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
        pc->user_address=(PFBYTE)&format_descriptor;
        ret_val = atapi_command(ATAPI_PKT_CMD_FORMAT_UNIT, pc, phys_drive, 0, 0);
        OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
        }
    else
        ret_val = TRUE;
    return(ret_val);
    }
#endif /* IDE_USE_ATAPI */
#endif /* #if (USE_PCMCIA_ATA || USE_TRUE_IDE) */
#endif

BOOLEAN devio_read_serial(int driveno, char *pserialno) /* __fn__ */
{
BOOLEAN ret_val;
    ret_val = FALSE;
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
    if ( (drno_to_devtype(driveno) == DEV_PCMCIA_ATA) ||
        (drno_to_devtype(driveno) == DEV_TRUE_IDE_ATA) )
    {
//        OS_CLAIM_DRIVE_IO(drno_to_lockunit(driveno))
        ret_val = ide_read_serial(drno_to_devlun(driveno), pserialno);
//        OS_RELEASE_DRIVE_IO(drno_to_lockunit(driveno))
    }
#endif /* #if (USE_PCMCIA_ATA || USE_TRUE_IDE) */
#if (USE_FLOPPY)
    if (drno_to_devtype(driveno) == DEV_FLOPPY)
    {
        tc_strcpy(pserialno, "FLOPPY");
        ret_val = TRUE;
    }
#endif /* #if (USE_FLOPPY) */
#if (USE_RAMDISK || USE_ROMDISK)
    if  (drno_to_devtype(driveno) == DEV_RAMDISK ||
        drno_to_devtype(driveno) == DEV_PCMCIA_SRAM ||
        drno_to_devtype(driveno) == DEV_ROMDISK)
    {
        tc_strcpy(pserialno, "MEMDISK");
        ret_val = TRUE;
    }
#endif /* #if (USE_RAMDISK || USE_ROMDISK) */

    return(ret_val);
}

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/



