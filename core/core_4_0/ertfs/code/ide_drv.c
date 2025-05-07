/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* Portable IDE Device driver.
*
*
*/

#ifdef FAT_SUPPORT

#include <mwpcdisk.h>
#include "jungo_error.h" /* This has to be modified once the PSCLite headers are available with XTVFS interface supprt */

#if (defined(ERTFS_SA))
#define OS_IDE_SIGNAL_TEST(X,Y) ks_test_ide_signal(X, Y)
#define  OS_IDE_SIGNAL_CLEAR(X) ks_clear_ide_signal(X)
#define  OS_IDE_SIGNAL_BIND(X)
#endif

#if (NORTELPPC)
PFBYTE nortel_register_file_address(int socket);
#endif

#if (defined(ERTFS_SA))
void ks_invoke_ide_interrupt(int controller_number);
void hook_ide_interrupt(int irq, int controller_number);
void ks_clear_ide_signal(int controller);
BOOLEAN ks_test_ide_signal(int controller, word timeout);
#endif

#define ZERO 0
/* Set USE_SETPARMS to 1 to force this driver to set the drive to use its
   true geometry (cyls, hds, sec/track) when this driver initializes.
   This is only necessary if the IDE drive had already been set to use
   a translated geometry during BIOS initialization at boot. It may also
   be needed for ancient IDE drives. It should not cause any harm on
   newer devices -- it just adds a little unnecessary code. */

#define USE_SETPARMS 0

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)

#ifdef CORE_FUTURE_USE
#if (IDE_USE_SET_FEATURES || IDE_USE_ATAPI)
static BOOLEAN ide_set_features(PIDE_CONTROLLER pc, int phys_drive, byte feature, byte config);
#endif
#endif /* CORE_FUTURE_USE */
static BOOLEAN ide_command(byte command, PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks);
       BOOLEAN atapi_command(byte command, PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks);
#ifdef CORE_FUTURE_USE
/*static BOOLEAN ide_reset(PIDE_CONTROLLER pc);*/
static BOOLEAN ide_command_diags(PIDE_CONTROLLER pc);
#endif /* CORE_FUTURE_USE */
#if (IDE_USE_MULTI)
static BOOLEAN ide_command_read_multiple(PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks);
static BOOLEAN ide_command_write_multiple(PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks);
#endif
static BOOLEAN ide_rdwr_setup(PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks);
static BOOLEAN ide_do_command(PIDE_CONTROLLER pc);
#if (USE_SETPARMS)
static BOOLEAN ide_command_setparms(PIDE_CONTROLLER pc, int phys_drive, byte heads, byte sectors);
#endif
static void ide_clear_voregs(PIDE_CONTROLLER pc);
#ifdef CORE_FUTURE_USE
static void ide_read_register_file(PIDE_CONTROLLER pc);
#endif /* CORE_FUTURE_USE */

BOOLEAN ide_in_words(PIDE_CONTROLLER pc, word nwords);
BOOLEAN ide_out_words(PIDE_CONTROLLER pc, word nwords);

extern Jungo_XSTATUS XHddLowCloseTag(int driveno);
extern Jungo_XSTATUS XHddLowWriteTag(int driveno, Jungo_XULONG lba, void *buffer, Jungo_XUSHORT count);
extern Jungo_XSTATUS XHddLowGetSerialNumberTag(int driveno, char* pserialno);
extern Jungo_XSTATUS XHddLowReadTag(int driveno, Jungo_XULONG lba, void *buffer, Jungo_XUSHORT count);

/* Which order do we use the drives in.
    1, 0 meanes use Primary first. 0, 1 means use primary first */
extern KS_CONSTANT IOADDRESS ata_io_addresses[N_ATA_UNITS];
extern KS_CONSTANT int  ata_interrupts[N_ATA_UNITS];

#if (USE_IDE_MEMMODE)
extern KS_CONSTANT byte KS_FAR *isa_8bit_address_pointer[2];
extern KS_CONSTANT byte KS_FAR *isa_16bit_address_pointer[2];
#endif

extern IDE_CONTROLLER controller_s[N_ATA_UNITS];

#ifndef ide_rd_status

/* If ide_rd_status is defined it is a macro in ide_drv.h   */
#if (USE_IDE_MEMMODE)
#define ide_inbyte(X) *((byte KS_FAR *) (X))
#define ide_outbyte(X,Y) *((byte KS_FAR *) (X)) = (byte)(Y)
#else
#define ide_inbyte(X) ((byte) INBYTE((X)))
#define ide_outbyte(X,Y) OUTBYTE((X), (byte)(Y))
#endif

byte ide_rd_status(PIDE_CONTROLLER pc)      /* __fn__ */
{
    return(ide_inbyte(pc->register_file_address + IDE_OFF_STATUS));
}
byte ide_rd_sector_count(PIDE_CONTROLLER pc)        /* __fn__ */
{
    return(ide_inbyte(pc->register_file_address + IDE_OFF_SECTOR_int));
}
byte ide_rd_alt_status(PIDE_CONTROLLER pc)      /* __fn__ */
{
    return(ide_inbyte(pc->register_file_address + IDE_OFF_ALT_STATUS));
}
byte ide_rd_error(PIDE_CONTROLLER pc)       /* __fn__ */
{
    return(ide_inbyte(pc->register_file_address + IDE_OFF_ERROR));
}
byte ide_rd_sector_number(PIDE_CONTROLLER pc)       /* __fn__ */
{
    return(ide_inbyte(pc->register_file_address + IDE_OFF_SECTOR_NUMBER));
}
byte ide_rd_cyl_low(PIDE_CONTROLLER pc)     /* __fn__ */
{
    return(ide_inbyte(pc->register_file_address + IDE_OFF_CYL_LOW));
}
byte ide_rd_cyl_high(PIDE_CONTROLLER pc)        /* __fn__ */
{
    return(ide_inbyte(pc->register_file_address + IDE_OFF_CYL_HIGH));
}
byte ide_rd_drive_head(PIDE_CONTROLLER pc)      /* __fn__ */
{
    return(ide_inbyte(pc->register_file_address + IDE_OFF_DRIVE_HEAD));
}
byte ide_rd_drive_address(PIDE_CONTROLLER pc)       /* __fn__ */
{
    return(ide_inbyte(pc->register_file_address + IDE_OFF_DRIVE_ADDRESS));
}
void ide_wr_dig_out(PIDE_CONTROLLER pc, byte v)     /* __fn__ */
{
    ide_outbyte(pc->register_file_address + IDE_OFF_DIG_OUTPUT, v);
}
void ide_wr_sector_count(PIDE_CONTROLLER pc, byte v)        /* __fn__ */
{
    ide_outbyte(pc->register_file_address + IDE_OFF_SECTOR_int, v);
}
void ide_wr_sector_number(PIDE_CONTROLLER pc, byte v)       /* __fn__ */
{
    ide_outbyte(pc->register_file_address + IDE_OFF_SECTOR_NUMBER, v);
}
void ide_wr_cyl_low(PIDE_CONTROLLER pc, byte v)     /* __fn__ */
{
    ide_outbyte(pc->register_file_address + IDE_OFF_CYL_LOW, v);
}
void ide_wr_cyl_high(PIDE_CONTROLLER pc, byte v)        /* __fn__ */
{
    ide_outbyte(pc->register_file_address + IDE_OFF_CYL_HIGH, v);
}
void ide_wr_drive_head(PIDE_CONTROLLER pc, byte v)      /* __fn__ */
{
    ide_outbyte(pc->register_file_address + IDE_OFF_DRIVE_HEAD, v);
}
void ide_wr_command(PIDE_CONTROLLER pc, byte v)     /* __fn__ */
{
    ide_outbyte(pc->register_file_address + IDE_OFF_COMMAND, v);
}
void ide_wr_feature(PIDE_CONTROLLER pc, byte v)     /* __fn__ */
{
    ide_outbyte(pc->register_file_address + IDE_OFF_FEATURE, v);
}

#endif   /* #ifndef ide_rd_status */


/* void ide_in_words(word nwords)
*
*   This routine reads nwords 16 bit words from the IDE data register
*   and places it in the buffer at user_address. It must increment the
*   user_address pointer so future calls will work correctly. In the IBM
*   PC port we do an equivalent operation in assembler and update
*   user_offset and user_segment.
*
*   This has to be FAST !!!!
*
*/

BOOLEAN ide_in_words(PIDE_CONTROLLER pc, word nwords)       /* __fn__ */
{
#if 0
unsigned short KS_FAR *p;
#if (USE_IDE_MEMMODE)
word i;
unsigned short KS_FAR *pdatareg;
    pdatareg = (unsigned short KS_FAR *)
        isa_16bit_address_pointer[pc->controller_number];
#endif
    pc->vi_status = ide_rd_status(pc);
    if (!(pc->vi_status & IDE_STB_DRQ))     /* Drive should have data ready */
    {
        /* Serious problem. Bus state incorrect   */
        pc->error_code = IDE_ERC_BUS;
        return(FALSE);
    }
    /* Note: the word wide data port is at offset 0 in the register file   */
    p = (unsigned short KS_FAR *) pc->user_address;
#if (USE_IDE_MEMMODE)
    for (i=0; i < nwords; i++)
        *p++ = *pdatareg;
#else
    insw(pc->register_file_address, p, nwords);
#endif
    pc->user_address += (nwords*2);
#endif
    return(TRUE);
}

/* extern void ide_out_words(word nwords)
*
*   This routine writes nwords 16 bit words from the buffer at
*   user_address to the IDE data register.
*   It must increment the user_address pointer so future calls will work
*   correctly. In the IBM PC port we do an equivalent operation in assembler
*   and update user_offset and user_segment.
*
*   This is just a sample. This has to be FAST !!!!
*
*/


BOOLEAN ide_out_words(PIDE_CONTROLLER pc, word nwords)      /* __fn__ */
{
#if 0
unsigned short KS_FAR *p;
#if (USE_IDE_MEMMODE)
word i;
unsigned short KS_FAR *pdatareg;
    pdatareg = (unsigned short KS_FAR *)
        isa_16bit_address_pointer[pc->controller_number];
#endif

    pc->vi_status = ide_rd_status(pc);

    if (!(pc->vi_status & IDE_STB_DRQ))     /* Drive should be requesting */
    {
        pc->error_code = IDE_ERC_BUS;
        return(FALSE);
    }

    p = (unsigned short KS_FAR *) pc->user_address;
#if (USE_IDE_MEMMODE)
    for (i=0; i < nwords; i++)
        *pdatareg = *p++;
#else
    outsw((IOADDRESS)pc->register_file_address, p, nwords);
#endif

    pc->user_address += (nwords*2);
        return(TRUE);
#else
	return TRUE;
#endif
}


/* ide_isr() - IDE ISR routine.
*
*   This routine is a portable interrupt service routine.
*
*/

#if (USE_IDE_INTERRUPTS)
void  KS_FAR ide_isr(int controller_no)                           /*__fn__*/
{
PIDE_CONTROLLER pc;

    pc = &controller_s[controller_no];
    /* Read the status register. to clear the interrupt status   */
    pc->vi_status = ide_rd_status(pc);
    /* Signal that we got an interrupt   */
    ks_invoke_ide_interrupt(controller_no);
}
#endif




/* Open function. This is pointed to by the bdevsw[] table */
/*
* Note: This routine is called with the drive already locked so
*       in several cases there is no need for critical section code handling
*/
void pcmctrl_swap_ata_regs(int oldsocket, int newsocket); /* tbd */

/* Logical drive to controller number */
int drno_to_controller_no(int driveno)
{
//DM: fixed 3/24/98
// tbd
#if (NORTELPPC||NORTELTREECOPY)
/* Special code to support accessing the IDE drive from DOS and both pcmcia
   slots. To do this we map in one pcmcia slot and map out the other
   when we use it. This way we use one io region for both pcmcia slots */

static int last_control = -1;  // tbd
int this_control = driveno/IDE_DRIVESPERCONTROLLER; // tbd

    if (last_control != this_control)            // tbd
    {
        pcmctrl_swap_ata_regs( last_control, this_control); // tbd
        last_control = this_control;                        // tbd
    }
#endif

    return (driveno/IDE_DRIVESPERCONTROLLER);
}

/* Logical drive to controller structure */
PIDE_CONTROLLER drno_to_controller(int driveno)
{
    driveno = drno_to_controller_no(driveno);
    if (driveno >= N_ATA_UNITS)
    {
        return(0);
    }
    else
    {
        return(&controller_s[driveno]);
    }
}

/* Logical drive to physical drive on controller (always 0 for sundisk) */
int drno_to_phys(int driveno)
{
//DM: fixed 3/24/98
   if (IDE_DRIVESPERCONTROLLER == 2)
      return(driveno&1);
   else
       return(0);
}



BOOLEAN ide_controller_open(int driveno)                            /*__fn__*/
{
PIDE_CONTROLLER pc;

    printf ( "\nide_controller_open() Enter" );

    pc = drno_to_controller(driveno);
    if (!pc)
        return(FALSE);

    if (!pc->opencount)
    {
        pc->controller_number = drno_to_controller_no(driveno);
#if 0
#if (USE_IDE_MEMMODE)
        /* This is host's view of the register file           */
        /* In memory mapped mode use the CIS memory region    */
        pc->register_file_address =
                        isa_8bit_address_pointer[pc->controller_number];
#else
#if (NORTELPPC)
        pc->register_file_address = nortel_register_file_address(driveno);
#elif (JMRTX3904)
        pc->register_file_address = JMRTX3904_ISA_ATA_PRIMARY_IO_ADDRESS;
#else
        /* This is the IO address of the register file   */
        pc->register_file_address =
                        ata_io_addresses[pc->controller_number];
#endif
#endif
        pc->interrupt_number =
                        ata_interrupts[pc->controller_number];

        /* Clear IEN bar if interrupts are requested: Otherwise we poll   */
        if (pc->interrupt_number >= 0)
            pc->vo_dig_out = 0;
        else
            pc->vo_dig_out = IDE_OUT_IEN;

        /* Set up OS operating layer and interrupt service routines   */
#if (USE_IDE_INTERRUPTS)
        if (pc->interrupt_number >= 0)
        {
#if (defined(ERTFS_SA))
            hook_ide_interrupt(pc->interrupt_number, pc->controller_number);
#else
            ks_hook_interrupt(pc->interrupt_number, (PFVOID) 0, ide_isr, (RTIPINTFN_POINTER) 0, pc->controller_number);
#endif
            /* Clear the signal */
            OS_IDE_SIGNAL_CLEAR(pc->controller_number);
        }
#endif
#endif
        pc->opencount = 1;
    }
    printf ( "\nide_controller_open() exit" );

    return(TRUE);
}

#ifndef CDFS_ONLY
BOOLEAN ide_eject_media(int driveno)
{
    int phys_drive;
    PIDE_CONTROLLER pc;

    phys_drive = drno_to_phys(driveno);
    pc = drno_to_controller(driveno);
    if (!pc)
        return(FALSE);
#if (IDE_USE_ATAPI)
    /* If its an atapi drive do a get media status and check the media changed
      bit in bit 5 */
    if(pc->drive[phys_drive].protocol==2)
    {
        pc->drive[phys_drive].media_changed = TRUE;
        atapi_command(ATAPI_PKT_CMD_START_STOP_UNIT, pc, phys_drive, 0, 0);
    }
#endif
    return(FALSE);
}


BOOLEAN ide_chk_media_change(int driveno)
{
    int phys_drive;
    PIDE_CONTROLLER pc;

    phys_drive = drno_to_phys(driveno);
    pc = drno_to_controller(driveno);
    if (!pc)
        return(FALSE);
    if (pc->drive[phys_drive].media_changed)
    {
        pc->drive[phys_drive].media_changed = FALSE;
        return(TRUE);
    }
#if (IDE_USE_ATAPI)
    /* If its an atapi drive do a get media status and check the media changed
      bit in bit 5 */
    if(pc->drive[phys_drive].protocol==2)
    {
        /* Do a media status call - if it fails try it again.
           needed by some LS-120 drives */
        if (ide_command(IDE_CMD_GET_MEDIA_STATUS, pc, phys_drive, 0, 0))
            if (ide_command(IDE_CMD_GET_MEDIA_STATUS, pc, phys_drive, 0, 0))
                return(FALSE);

        /* If the user accepted a media change.. do an eject */
        if (pc->vi_error & 0x08)
        {
            ide_eject_media(driveno);
            return(TRUE);
        }

        if (pc->vi_error & 0x20)
            return(TRUE);
    }
#endif
    return(FALSE);
}
#endif

BOOLEAN ide_drive_open(int driveno)                         /*__fn__*/
{
    int phys_drive;
    PIDE_CONTROLLER pc;

#if 0
#if (IDE_USE_ATAPI)
    int i;
#endif
    byte heads;
    byte sectors;
    dword ltemp;
    word buf[256];
#endif

    printf ( "\nide_drive_open() Enter" );
    if (!ide_controller_open(driveno))
        return(FALSE);
    phys_drive = drno_to_phys(driveno);
    pc = drno_to_controller(driveno);

    if (!pc)
        return(FALSE);
#if 0
    /*ide_controller_reset(pc) */
    ide_clear_voregs(pc);               /* Clear virtual output registers */

//BUG BUG test this
    if (!ide_wait_ready(pc, (int)TIMEOUT_RESET))
        return(FALSE);
    /* First issue a reset to the controller */
    ide_wr_dig_out(pc, IDE_OUT_RESET);
    /* sleep 2 ticks can be as little as 12 microseconds) */
    ks_sleep(2);
    ide_wr_dig_out(pc, 0);
    /* Wait for busy to drop */
    if (!ide_wait_not_busy(pc, (int)TIMEOUT_RESET))
        return(FALSE);

      /*DM: This check fails on CDROM. If it can't be made to work, how can we
      do it only for hard disks? -- we haven't yet determined whether it's
      a hard disk or ATAPI device. That's done below. That's why this is
      done as a conditional, which is not great, since it means that this
      call is not done for IDE drives either, if CDFS linked. */
#if (!defined(USE_CDFS))
    /* Now perform drive diagnostics   */
    if (!ide_command_diags(pc))
        return(FALSE);
#endif

   /* Set the power value in case we are on a lowl power system */
   /* Note: change the default value */
#if (IDE_USE_SET_FEATURES)
    ide_set_features(pc, phys_drive, IDE_FEATURE_SETPERF, IDE_FEATURE_SETPERF_VALUE);
#endif
    /* Clear the atapi flag to start */
    pc->drive[phys_drive].protocol = 0;
    /*  Use the ATA identify command. word 3 == # heads */
    /*  word 6 == sectors per track */
    /*  word 47 bits 0-7 ==s max sectors per read/write multiple */
    /*  word 49 bit  9  == if 1 supports logocal block addressing */
    /*  word 60-61      == number of user addressable LBA's in LBA mode */
    pc->user_address = (PFBYTE) &buf[0];
    pc->drive[phys_drive].enable_mapping = TRUE;
    if (!ide_command(IDE_CMD_IDENT, pc, phys_drive, 0, 0))
    {
#if (IDE_USE_ATAPI)
        pc->user_address = (PFBYTE) &buf[0];
        if (ide_command(ATAPI_CMD_IDENT, pc, phys_drive, 0, 0))
        {

{
/* CDROM JERRY  START */

                if((to_WORD((byte *) &buf[0])&0xdf03)==0x8500)
                {
                    pc->drive[phys_drive].media_descriptor=0xef;
                    pc->drive[phys_drive].CMD_DRQ_type=(byte)(to_WORD((byte *) &buf[0])&0x60);
                }
/* CDROM JERRY  STOP */
}


            /* It is atapi */
            pc->drive[phys_drive].protocol = 2;
            // PVO 11-26-99 just send reset. don't treat as a command
             ide_wr_command(pc, IDE_CMD_SOFT_RESET);
//          ide_command(IDE_CMD_SOFT_RESET, pc, phys_drive, 0, 0);          /* reset the drive */
            for(i=0;i<6;i++)
            {
                if(atapi_command(ATAPI_PKT_CMD_TEST_UNIT_READY, pc, phys_drive, 0, 0))
                    break;
                ks_sleep((word)(2*ks_ticks_p_sec()));
            }

            pc->user_address = (PFBYTE) &buf[0];
            if(tc_comparen(((byte *)buf)+54, "SL1-02", 6))                          /* If a HIMAWARI drive? Jerry*/
            {
                // ??? Do first time to make sure MC is clear (needed by some LS-120 drives)
                ide_command(IDE_CMD_GET_MEDIA_STATUS, pc, phys_drive, 0, 0);
                if (ide_command(IDE_CMD_GET_MEDIA_STATUS, pc, phys_drive, 0, 0))
                {
                    if (ide_command(ATAPI_CMD_IDENT, pc, phys_drive, 0, 0))
                    {
                        /* capture the media descriptor for the format routine */
                        switch(pc->drive[phys_drive].medium_type_code=(byte)buf[4])                                                 /*                         Bytes/  Sectors/             */
                        {             /*                    Cyl H  Sector   Track   Capacity    */
                            case    0x30: /* Formatted   UHD    963 8    512      32    120Mb */
                            case    0x31: /* Unformatted UHD    963 8    512      32    120Mb */
                            case    0x20: /* Unformatted HD      80 2    512      18    1.44Mb*/
                            case    0x24:   /* Formatted HD      80 2    512      18    1.44Mb*/
                            case    0x26:   /* DMF               80 2    512      21    1.7Mb*/
                                pc->drive[phys_drive].media_descriptor=0xf0;
                                pc->drive[phys_drive].allocation_unit=0x01;
                                break;
                            case    0x22:   /* Formatted NEC     77 2   1024       8    1.20Mb*/
                            case    0x23:   /* Formatted Toshiba 80 2    512      15    1.20Mb*/
                                pc->drive[phys_drive].media_descriptor=0xf9;
                                pc->drive[phys_drive].allocation_unit=0x01;
                                break;
                            case    0x27:   /* NEC-DMF           77 2    512       9    720Kb*/
                            case    0x10:   /* Unformatted DD    80 2    512       9    720Kb*/
                            case    0x11:   /* Formatted DD      80 2    512       9    720Kb*/
                                pc->drive[phys_drive].media_descriptor=0xf9;
                                pc->drive[phys_drive].allocation_unit=0x02;
                                break;
                            default:
                                return(FALSE);
                        }
                        pc->drive[phys_drive].enable_mapping = FALSE;
#if (ZERO)
                        switch(pc->drive[phys_drive].medium_type_code=(byte)buf[4])                                                 /*                         Bytes/  Sectors/             */
                        {             /*                    Cyl H  Sector   Track   Capacity    */
                            case    0x30: /* Formatted   UHD    963 8    512      32    120Mb */
                            case    0x31: /* Unformatted UHD    963 8    512      32    120Mb */
                                pc->drive[phys_drive].enable_mapping = TRUE;
                                break;
                            default:
                                pc->drive[phys_drive].enable_mapping = FALSE;
                                break;
                        }
#endif
                    }
                }
                else
                    return(FALSE);
            }                                                                       // its not a Himawari drive is it a CDROM?
            else
            {
/* CDROM JERRY  START */
                if((to_WORD((byte *) &buf[0])&0xdf03)==0x8500)
                {
                    pc->drive[phys_drive].media_descriptor=0xef;
                    pc->drive[phys_drive].CMD_DRQ_type=(byte)(to_WORD((byte *) &buf[0])&0x60);
                }
                else
                    return(FALSE);
/* CDROM JERRY  STOP */
            }
        }
        else
#endif /* (IDE_USE_ATAPI) */
            return(FALSE);
    }
    else
    {
        // BUG BUG - In CDFS system we should d diagnostics here.
        pc->drive[phys_drive].media_descriptor=0xf8; /* assume hard disk media */
    }
    pc->drive[phys_drive].num_cylinders = to_WORD((byte *) &buf[1]);
    heads   = (byte) (to_WORD((byte *) &buf[3]));
    sectors  = (byte)(to_WORD((byte *) &buf[6]));
    pc->drive[phys_drive].max_multiple = (byte) (to_WORD((byte *) &buf[47]) & 0xff);


    if (to_WORD((byte *) &buf[49]) & 0x200)
    {
        pc->drive[phys_drive].supports_lba = TRUE;
        /* Get highword low word of highest lba */
        ltemp = to_WORD((byte *) &buf[61]);
        ltemp <<= 16;
        ltemp += to_WORD((byte *) &buf[60]);
        pc->drive[phys_drive].total_lba = ltemp;
    }
    else
    {
#if (IDE_USE_ONLY_LBA)
        return(FALSE);
#else
        pc->drive[phys_drive].supports_lba = FALSE;
#endif
    }

    /* Our local view of the drive for block to track::sector::head xlations */
    pc->drive[phys_drive].num_heads =   heads;
    pc->drive[phys_drive].sec_p_track = sectors;
    pc->drive[phys_drive].sec_p_cyl =  (word) heads;
    pc->drive[phys_drive].sec_p_cyl =  (word) (pc->drive[phys_drive].sec_p_cyl  * sectors);

#if (IDE_USE_ATAPI)
    /* If it's an ATAPI IDE drive enable media status notification */
    if (pc->drive[phys_drive].protocol == 2)
        ide_set_features(pc, phys_drive, 0x95, 0);
#endif

#if (USE_SETPARMS)
#if (IDE_USE_ATAPI)
   /* Initialize drive parms (on hard drives only, not ATAPI drives) */
   if (pc->drive[phys_drive].protocol != 2)  /* if not ATAPI drive: */
#endif
      if (!ide_command_setparms(pc, phys_drive, heads, sectors))
      {
         return(FALSE);
      }
#endif

#else
   {
      Jungo_XHddLow_DRIVE_INFO pinfo;

      pc->drive[phys_drive].enable_mapping = TRUE;
      if ( XHddLowOpenTag(driveno, &pinfo) == Jungo_X_OK )
      {
         pc->drive[phys_drive].supports_lba = TRUE;

         pc->drive[phys_drive].num_cylinders = pinfo.NumCylinders;
         pc->drive[phys_drive].max_multiple = 1; /* TBD */

         pc->drive[phys_drive].num_heads =   pinfo.NumHeads;
         pc->drive[phys_drive].sec_p_track = pinfo.SecPTrack;
         pc->drive[phys_drive].sec_p_cyl =  pinfo.NumHeads;
         pc->drive[phys_drive].sec_p_cyl =  (word) (pc->drive[phys_drive].sec_p_cyl  * pinfo.SecPTrack);
      }
   }

#endif
    pc->drive[phys_drive].open_count++;                         /*CDROM Support Jerry */

    printf ( "\nide_drive_open() Exit" );

    return(TRUE);
}

#ifndef CDFS_ONLY


BOOLEAN ide_partition_init(int driveno)                         /*__fn__*/
{
    int phys_drive;
    PIDE_CONTROLLER pc;
    int i;
    int drive_lun;

    printf ( "\n<%d %s> ide_partition_init() Enter driveno[%d]", __LINE__, __FILE__, driveno );

    drive_lun = drno_to_devlun(driveno);
    pc = drno_to_controller(drive_lun);
    phys_drive = drno_to_phys(drive_lun);

    if (!pc || !pc->opencount)
    {
        return(FALSE);
    }
    if(pc->drive[phys_drive].enable_mapping == TRUE)
    {
        /* Call partition init function. Ask for only the first partition */
        i = ext_partition_init((word)driveno,
                                    &pc->drive[phys_drive].volume_start,
                                    &pc->drive[phys_drive].volume_end);
        return ((BOOLEAN) (i));
        printf ( "\n<%d %s> ide_partition_init() EXIT driveno[%d]", __LINE__, __FILE__, driveno );

    }
    else
    {
        printf ( "\n<%d %s> ide_partition_init() EXIT driveno[%d]", __LINE__, __FILE__, driveno );
        return(TRUE);
    }

}

#endif


/* Close function. This is pointed to by the bdevsw[] table */
/*
* Note: This routine is called with the drive already locked so
*       in several cases there is no need for critical section code handling
*/

BOOLEAN ide_close(int driveno)                                  /*__fn__*/
{
   PIDE_CONTROLLER pc;
   int phys_drive;

    pc = drno_to_controller(driveno);
    phys_drive = drno_to_phys(driveno);                     /*CDROM Support Jerry */
    if(pc && pc->drive[phys_drive].open_count)                    /*CDROM Support   Jerry */
        pc->drive[phys_drive].open_count--;                 /*CDROM Support Jerry */

    XHddLowCloseTag(driveno);

    return(TRUE);
}


/* Read/write function: */

BOOLEAN ide_io(int driveno, dword sector, void *buffer, word count, int op, BOOLEAN raw)    /*__fn__*/
{
BOOLEAN ret_val;
int phys_drive;
PIDE_CONTROLLER pc;
dword bad_block;
int retry_strategy;
byte *p;

#ifdef ERTFS_DEBUG
   printf( "\n ide_io() sector[%d] count[%d] op[%d]", sector, count, op );
#endif

    pc = drno_to_controller(driveno);
    phys_drive = drno_to_phys(driveno);

    if (!count || !pc)                      /* Must have a count */
        return(FALSE);

#if 1
    if (!raw && pc->drive[phys_drive].enable_mapping)
    {
        sector += pc->drive[phys_drive].volume_start;
        if ((sector+count) > pc->drive[phys_drive].volume_end)
        {
        return(FALSE);
        }
    }
#endif

    ret_val = FALSE;

    /* Set up a counter for data transfer (See ide_isr) */
    pc->sectors_remaining = count;
    if (op == ERASING)
    {
#if 0
        ret_val = ide_command(IDE_CMD_ERASES, pc, phys_drive, sector, count);
#else
       if ( XHddLowWriteTag(driveno, sector, buffer, count ) == Jungo_XSTATUS_OK )
       {
           ret_val = TRUE;
       }
#endif

    }
    else if (op == READING)
    {
        pc->user_address = (PFBYTE) buffer;
#if (IDE_USE_MULTI)
        /* Use read multiple command */
        if ((count > 1) && pc->drive[phys_drive].max_multiple)
        {
            /* Call set multiple */
            ret_val = ide_command_read_multiple(pc, phys_drive, sector, count);
            if (!ret_val)
            {
                /* Set up a counter for data transfer (See ide_isr) */
                pc->sectors_remaining = count;
                goto non_multiple_read;
            }
        }
        else
#endif
        {
#if (IDE_USE_MULTI)
non_multiple_read:
#endif
            do
            {
                pc->block_size = 1;
#if 0
                ret_val = ide_command(IDE_CMD_READS, pc, phys_drive, sector, count);
#else
               if ( XHddLowReadTag(driveno, sector, buffer, count ) == Jungo_XSTATUS_OK )
               {
                   ret_val = TRUE;
               }
#endif

                if (!ret_val)
                {

                    /* Try to recover from ecc or id not found errors */
                    if (pc->error_code == IDE_ERC_STATUS &&
                        (pc->vi_error & (0x40|0x10)) )
                    {
                        /* Get the sector that failed */
                        bad_block = ide_regs_to_block(pc, phys_drive);
                        if (pc->vi_error & 0x10)    /* Sector ID not found */
                        {
                            retry_strategy = critical_error_handler(driveno, CRERR_ID_ERROR,  bad_block );
                        }
                        else if (pc->vi_error & 0x40)   /* ECC Error */
                            retry_strategy = critical_error_handler(driveno, CRERR_ECC_ERROR, bad_block);
                        else
                            retry_strategy = CRITICAL_ERROR_ABORT;

                        if (retry_strategy == CRITICAL_ERROR_ABORT)
                            break;  /* Break out of do loop */
                        else if (retry_strategy == CRITICAL_ERROR_CLEARECC)
                        {
                            bad_block = ide_regs_to_block(pc, phys_drive);

                            /* Get it's address in the user buffer */
                            p = (byte *) buffer;
                            if ( (bad_block >= sector)
                                && (bad_block < (dword)(sector + count) ))
                                p = (byte *) (p + ((bad_block - sector) * 512));
                            pc->user_address = (PFBYTE) p;
                            /* Write it back out */
                            pc->sectors_remaining = 1;
                            ide_command(IDE_CMD_WRITES, pc, phys_drive, bad_block, 1);
                            /* Restore the user address. We'll loop and
                               re-read the whole region */
                            pc->sectors_remaining = count;
                            pc->user_address = (PFBYTE) buffer;
                        }
                        else /* if (retry_strategy == CRITICAL_ERROR_RETRY)) */
                            ;   /* Loop */
                    }
                    else
                        break;  /* Break out of do loop */
                }
            } while(!ret_val);
        }
    }
#if (RTFS_WRITE)
    else if (op == WRITING)
    {
        pc->user_address = (PFBYTE) buffer;
#if (IDE_USE_MULTI)
        if ( (count > 1) && pc->drive[phys_drive].max_multiple)
        {
            /* Try write multiple. */
            ret_val = ide_command_write_multiple(pc, phys_drive, sector, count);
            if (!ret_val)
            {
                pc->sectors_remaining = count;
                goto non_multiple_write;
            }
        }
        else
#endif
        {
#if (IDE_USE_MULTI)
non_multiple_write:
#endif
            pc->block_size = 1;
#if 0
            ret_val =   ide_command(IDE_CMD_WRITES, pc, phys_drive, sector, count);
#else
            if ( XHddLowWriteTag(driveno, sector, buffer, count ) == Jungo_XSTATUS_OK )
            {
                ret_val = TRUE;
            }
#endif

        }
    }
#endif
    return(ret_val);
}


static BOOLEAN ide_command(byte command, PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks)
{
#if (USE_PREERASE_SECTORS)
    if (command == IDE_CMD_WRITEM)
        command = IDE_CMD_WRITEM_NE;
    else if (command == IDE_CMD_WRITES)
        command = IDE_CMD_WRITES_NE;
#endif

    ide_clear_voregs(pc);               /* Clear virtual output registers */
     /* Call ide_rdwr_setup to set transfer addresses, sector_count, sector_number,
        cylinder_low, cylinder_hi and drive_head */
    if ((command == IDE_CMD_ERASES) ||
        (command == IDE_CMD_READS) ||
        (command == IDE_CMD_WRITEM_NE) ||
        (command == IDE_CMD_WRITEM) ||
        (command == IDE_CMD_WRITES_NE) ||
        (command == IDE_CMD_WRITES) )
    {
        if (!ide_rdwr_setup(pc, phys_drive, blockno, nblocks))
            return(FALSE);
        pc->timer = (word)TIMEOUT_RDWR;
    }
    else
    {
        pc->timer = (word)TIMEOUT_TYPICAL;
    }
    pc->vo_drive_head  |= 0x20;                 /* Bit five is always one */
    if (phys_drive)                             /* Bit four is drive (1 or 0) */
        pc->vo_drive_head |= 0x10;              /* select device 1 (slave) */
    if (command == IDE_CMD_ERASES)              /* Erase sets bit 7 */
        pc->vo_drive_head |= 0x80;
#if (IDE_USE_MULTI)
    if (command == IDE_CMD_SETM)
    {
        pc->block_size = pc->drive[phys_drive].max_multiple;
        pc->vo_sector_count = pc->block_size;
    }
#endif
    pc->vo_command = command;

    /* Call the processing routine */
    return(ide_do_command(pc));
}

#if (IDE_USE_ATAPI)

BOOLEAN atapi_command(byte command, PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks)
{
    ARGSUSED_INT((int) blockno);
    ARGSUSED_INT((int) nblocks);

    ide_clear_voregs(pc);               /* Clear virtual output registers */
     /* Call ide_rdwr_setup to set transfer addresses, sector_count, sector_number,
        cylinder_low, cylinder_hi and drive_head */
    if(command==ATAPI_PKT_CMD_FORMAT_UNIT)
        pc->timer=(word)TIMEOUT_FORMAT;
    else
        pc->timer = (word)TIMEOUT_TYPICAL;
    pc->vo_drive_head  |= 0x20;                 /* Bit five is always one */
    if (phys_drive)                             /* Bit four is drive (1 or 0) */
        pc->vo_drive_head |= 0x10;              /* select device 1 (slave) */
    pc->vo_command = command;

    /* Call the processing routine */
    return(ide_do_command(pc));
}
#endif  /*  #if (IDE_USE_ATAPI) */

/* ........................................................................
    .... End Device driver external interface routines.             .......
    .......................................................................*/
#ifdef CORE_FUTURE_USE
#if (IDE_USE_SET_FEATURES || IDE_USE_ATAPI)
static BOOLEAN ide_set_features(PIDE_CONTROLLER pc, int phys_drive, byte feature, byte config) /* __fn__ */
{
    ide_clear_voregs(pc);               /* Clear virtual output registers */
    if (phys_drive)                         /* Bit four is drive (1 or 0) */
        pc->vo_drive_head |= 0x10;          /* select device 1 (slave) */
    pc->vo_feature      = feature;
    pc->vo_sector_count = config;
    pc->vo_command = IDE_CMD_SETF;
    pc->timer = (word)TIMEOUT_TYPICAL;
 /* Call the processing routine */
    return(ide_do_command(pc));
}
#endif
#endif /* CORE_FUTURE_USE */

/*  ide_read_serial - Call identify drive. Get the serial number
*
*
* Inputs:
*   driveno - drive number
*   pserialno   -  pointer to a buffer to hold the model number (at least 21 bytes)
*
* Returns:
*   TRUE on success else FALSE. If FALSE pc->error_no will contain the error.
*
*   This routine does the following operations:
*       . calls identify drive to get serial no
*       . copies the string into the output string and null terminate
*
*   This routine is portable.
*
*/


BOOLEAN ide_read_serial(int driveno, char *pserialno) /* __fn__*/
{
#if 0
    word buf[256];
#endif /* #if 0 */

    PIDE_CONTROLLER pc;
    int phys_drive;
#if (!KS_LITTLE_ENDIAN)
    int n;
#endif

    pc = drno_to_controller(driveno);
    phys_drive = drno_to_phys(driveno);
    if (!pc)
        return(FALSE);
    *pserialno = 0;                     /* make sure it's null to start */

#if 0
/*  Use the ATA identify command. word 3 == # heads */
/*  word 10-19  == serial no */
    pc->user_address = (PFBYTE) &buf[0];
    if (!ide_command(IDE_CMD_IDENT, pc, phys_drive, 0, 0))
        if (!ide_command(ATAPI_CMD_IDENT, pc, phys_drive, 0, 0))
            return(FALSE);

       * Byte reverse the model and serial number if moto endian */
#if (!KS_LITTLE_ENDIAN)
            for (n = 10;  n < 20;  n++)
                buf[n] = to_WORD ((byte*)&buf[n]);
            for (n = 27;  n < 47;  n++)
                buf[n] = to_WORD ((byte*)&buf[n]);
#endif

            copybuff(pserialno+40, &buf[10], 20);
            copybuff(pserialno, &buf[27], 40);
            *(pserialno+60) = 0;
            /* For Himawari always return false */
            if(pc->drive[phys_drive].protocol==2)
                return(FALSE);

#else
   XHddLowGetSerialNumberTag( driveno, pserialno);
#endif

    return(TRUE);
}


//DM: commented out conditional to re-enable. Put back conditional if
//    routine really is no good for CDROM
//#ifndef CDFS_ONLY

/* Command execution routines. */

/*  ide_command_diags - Execute drive diagnostics
*
*
*
* Returns:
*   TRUE if the drive diagnostic succeeded else FALSE.
*
*   This routine execute a diagnostic request. If the diagnostic succeeds
*   it returns TRUE otherwise it returns FALSE.
*
* called by: ide_drive_init
*
* This routine is portable
*
*/

#ifdef CORE_FUTURE_USE
static BOOLEAN ide_command_diags(PIDE_CONTROLLER pc) /* __fn__ */
{
    ide_clear_voregs(pc);               /* Clear virtual output registers */
    pc->vo_command = IDE_CMD_DIAG;      /* Command */
    pc->timer = (word)TIMEOUT_DIAG;
    return(ide_do_command(pc));
}
#endif /* CORE_FUTURE_USE */
//DM: commented out conditional to re-enable
//#endif // CDFS_ONLY



/*  ide_command_setparms - Set drive parameters
*
* Inputs:
*   drive       - Drive number (0 or 1)
*   heads      -
*   sectors
*
* Returns:
*   TRUE on success else FALSE. If FALSE pc->error_no will contain the error.
*
*   This routine tells the drive how many heads and sectors per track
*   we will be basing our block to sector:trak:head calculations. The
*   drive will map sector:trak:head to its internal geometry.
*
* This routine is portable
*/

#if (USE_SETPARMS)

static BOOLEAN ide_command_setparms(PIDE_CONTROLLER pc, int phys_drive, byte heads, byte sectors) /* __fn__ */
{
byte max_head;

    ide_clear_voregs(pc);                 /* Clear virtual output registers */
  /* Sectors per track go in sector count register */
    pc->vo_sector_count  = sectors;
  /* number of heads - 1 goes in the drive head register */
    max_head = (byte) (heads - 1);
    pc->vo_drive_head    = (byte) (max_head & 0x0f);   /* bit 0-3 is head */
    pc->vo_drive_head    |= 0x20;                   /* Bit five is always one */
    if (phys_drive)                                     /* Bit four is drive (1 or 0) */
        pc->vo_drive_head |= 0x10;
    pc->vo_command = IDE_CMD_INITP;
    pc->timer = (word)TIMEOUT_TYPICAL;
 /* Call the processing routine */
    return(ide_do_command(pc));
}

#endif


#if (IDE_USE_MULTI)
/*  ide_command_read_multiple - Execute read multiple commands
*
* Inputs:
*   address - Destination address for the data
*   drive       - Drive number (0 or 1)
*   blockno - Block number to read
*   nblocks - Number of blocks (legal range: 1-256)
*
* Returns:
*   TRUE on success else FALSE. If FALSE pc->error_no will contain the error.
*
*   This is the read worker function for the device driver. It performs a one
*   or many block read operation. It calls ide_rdwr_setup() and ide_do_command
*   to do most of the work.
*
*   Called by ide_io
*
* This routine is portable
*/

static BOOLEAN ide_command_read_multiple(PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks) /* __fn__ */
{
    /* Call set multiple */
    if (!ide_command(IDE_CMD_SETM, pc, phys_drive, 0, 0))
        return(FALSE);

    return(ide_command(IDE_CMD_READM, pc, phys_drive, blockno, nblocks));
}

#if (RTFS_WRITE)

/*  ide_command_write_multiple - Execute write_multiple(s) command
*
* Inputs:
*   address - Source address for the data
*   drive       - Drive number (0 or 1)
*   blockno - Block number to read
*   nblocks - Number of blocks (legal range: 1-256)
*
* Returns:
*   TRUE on success else FALSE. If FALSE pc->error_no will contain the error.
*
*   This routine performs a one or many block write operation. It calls
*   ide_rdwr_setup() and ide_do_command() to do most of the work.
*
*   This is the write worker function for the device driver. It performs a one
*   or many block write operation. It calls ide_rdwr_setup() and ide_do_command
*   to do most of the work.
*
*   Called by ide_do_block
*
* This routine is portable
*/

static BOOLEAN ide_command_write_multiple(PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks) /* __fn__ */
{
    /* Call set multiple */
    if (!ide_command(IDE_CMD_SETM, pc, phys_drive, 0, 0))
        return(FALSE);

    return(ide_command(IDE_CMD_WRITEM, pc, phys_drive, blockno, nblocks));
}

#endif
#endif

/* ide_rdwr_setup - Setup routine for read  for read and write operations
* Inputs:
*   address - Destination address for the data
*   drive       - Drive number (0 or 1)
*   blockno - Block number to read/write
*   nblocks - Number of blocks (legal range: 1-256)
*
* Outputs:
*
*   Sets the following register file registers:
*   vo_sector_count,vo_sector_number,vo_cyl_low,vo_cyl_high,vo_drive_head
*
*
* Returns:
*   TRUE if inputs are valid else FALSE
*
*   This routine performs setup operations common to read and write. The
*   registers listed above are set up and the user transfer address is
*   set up.
*
* This routine is portable
*
*/

static  byte l_to_byte(dword l, int bit)
{
    if (bit)
        l >>= bit;
    l &= 0xff;
    return( (byte) l);
}


/* This needs to be tested if you are doing ecc error recovery
in devio.c ............
.................................................................
   This routine converts the block addresses from the virtual input
    registers and converts them to logical block values.
    This is called by error handlers read block number out of the
    input registers. */

dword ide_regs_to_block(PIDE_CONTROLLER pc, int phys_drive) /* __fn__ */
{
dword block;
#if (!IDE_USE_ONLY_LBA)
word t;
#endif
    if (pc->drive[phys_drive].supports_lba)
    {
        block = pc->vi_drive_head & 0x0f;
        block <<= 8;
        block |= pc->vi_cyl_high;
        block <<= 8;
        block |= pc->vi_cyl_low;
        block <<= 8;
        block |= pc->vi_sector_number;

    }
#if (!IDE_USE_ONLY_LBA)
    else
    {
        t = pc->vi_cyl_high;
        t <<= 8;
        t |= pc->vi_cyl_low;
        block = t * pc->drive[phys_drive].sec_p_cyl;
        block = block + (pc->vi_drive_head & 0x0f) * pc->drive[phys_drive].sec_p_track;
        block = block + pc->vi_sector_number - 1;
    }
#endif
    return(block);
}

#if (IDE_USE_ATAPI)
static void reverse(byte *sink, byte *source, word bytes)
{
    source+=bytes;
    while(bytes--)
        *(sink++)=*(--source);
}
#endif



static BOOLEAN ide_rdwr_setup(PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks) /* __fn__ */
{
#if (!IDE_USE_ONLY_LBA)
word cylinder;
word head;
word sector;
word blk_offs_in_cyl;
#endif

    /* Check against max_blocks. this is 256 for IDE. In real mode 80xx we limit
        it to 128 to eliminate segment wrap. */
    if ( (nblocks > MAX_BLOCKS) ||
        (phys_drive && phys_drive != 1)  ||             /* Can only be 0 or 1 */
        (!pc->drive[phys_drive].sec_p_cyl&&(pc->drive[phys_drive].media_descriptor!=0xef)) )    /* Will be non zeroe if the */ /* CDROM Jerry*/
    {                                               /* Drive is initted */
        pc->error_code      = IDE_ERC_ARGS;
        return(FALSE);                          /* Drive is initted */
    }

#if (IDE_USE_ATAPI)
    /* In lba mode sector no = block (0.7), cyl_low = (8.15), cyl_high = (16,23)
        drive_head = (24, 27) */
    if(pc->drive[phys_drive].protocol==2)
    {
        reverse((byte *)&pc->drive[phys_drive].atapi_packet.generic.lba,(byte *)&blockno,4);
        pc->drive[phys_drive].atapi_packet.generic.transfer_length.lsb=(byte)nblocks;
        pc->drive[phys_drive].atapi_packet.generic.transfer_length.msb=(byte)(nblocks>>8);
    }
#endif

#if (!IDE_USE_ONLY_LBA)
    if (pc->drive[phys_drive].supports_lba)
#endif
    {
        pc->vo_sector_number = (byte) l_to_byte(blockno, 0);
        pc->vo_cyl_low      = (byte) l_to_byte(blockno, 8);
        pc->vo_cyl_high     = (byte) l_to_byte(blockno, 16);
        pc->vo_drive_head   = (byte) (l_to_byte(blockno, 24) & 0x0f);
        pc->vo_drive_head   |= 0x40;  /* Select lba mode */
    }
#if (!IDE_USE_ONLY_LBA)
    else
    {
    /* Calculate block address */
        cylinder = (word) (blockno/pc->drive[phys_drive].sec_p_cyl);
        blk_offs_in_cyl = (word) (blockno%pc->drive[phys_drive].sec_p_cyl);
        head = (word) (blk_offs_in_cyl/pc->drive[phys_drive].sec_p_track);
        sector = (word) (blk_offs_in_cyl%pc->drive[phys_drive].sec_p_track);
/* Load registers */
        pc->vo_sector_number = (byte) (sector + 1); /* Note in 1-N order at the controller */
        pc->vo_cyl_low      = (byte) (cylinder & 0xff);
        pc->vo_cyl_high     = (byte) (cylinder >> 8);
        pc->vo_drive_head   = (byte) (head & 0x0f); /* bit 0-3 is head */
    }
#endif
    pc->vo_sector_count  = (byte) nblocks; /* 1-255. 256 becomes 0 */
    return(TRUE);
}


#ifdef CORE_FUTURE_USE
static  BOOLEAN ide_error(PIDE_CONTROLLER pc, word error_code)
{
    pc->error_code = error_code;
    pc->command_complete = TRUE;            /* Shesssaaa hung */
    return(FALSE);
}
#endif /* CORE_FUTURE_USE */

/*  ide_do_command- Execute an ide cmd and poll or block until complete
* Inputs:
*   uses values in cs (the control structure)
* Outputs:
*   pc->command_complete and pc->error_code are updated. As well as all the
*   vi_xxx (virtual register file in) are read in.
* Returns:
*   TRUE if command succeeded else look in error_code.
*
*   This routine is called by all ide_command_xxx routines to begin
*   command executiion. It copies the vo_xxxxx register file from the control
*   structure to the drive and then polls or blocks until completion. If
*   pc->vo_dig_out & IDE_OUT_IEN is true it polls waiting for completion,
*   otherwise it blocks waiting for the ISR to wake it. Each command has
*   a time out value in pc->timer.
*
*/

static BOOLEAN ide_do_command(PIDE_CONTROLLER pc) /* __fn__ */
{
#if 0
    word        utemp;
#if (IDE_USE_ATAPI)
    dword       words_remaining;
    dword       words_to_transfer;
    int         phys_drive;
    PFBYTE      save_useraddress;
    byte        save_vo_command;        /* command register see command patterns above (W) */
#endif
    int         loop_count=8;
#if (IDE_USE_ATAPI)
    dword    i;
    word     dummyWord;
#endif

    pc->error_code = 0;
    pc->command_complete = FALSE;

 /* The drive may be busy. If so, wait for it to complete */

    if (!ide_wait_not_busy(pc, pc->timer))
        return(ide_error(pc,IDE_ERC_BUS));                  /* bus is hung */

    /* There should be no pending interrupt complete signals
        so call os_ide_clear_signal(); to be sure we aren't
        signalled until after an int occurs. */

    if (!(pc->vo_dig_out & IDE_OUT_IEN))
    {
        OS_IDE_SIGNAL_BIND(pc->controller_number);
        OS_IDE_SIGNAL_CLEAR(pc->controller_number);
    }
#if (IDE_USE_ATAPI)
    phys_drive=(pc->vo_drive_head & 0x10)>>4;               /* GET PHYSICAL DRIVE */
    if( ((pc->drive[phys_drive].protocol==2)            &&
        (pc->vo_command!=IDE_CMD_DIAG)              &&
        (pc->vo_command!=IDE_CMD_IDENT)             &&
        (pc->vo_command!=ATAPI_CMD_IDENT)           &&
        (pc->vo_command!=IDE_CMD_GET_MEDIA_STATUS)  &&
        (pc->vo_command!=IDE_CMD_SOFT_RESET)    &&
        (pc->vo_command!=IDE_CMD_SETF)) ||
        (pc->vo_command==ATAPI_PKT_CMD_TEST_UNIT_READY) ||
        (pc->vo_command==ATAPI_PKT_CMD_REQUEST_SENSE)   ||
        (pc->vo_command==ATAPI_PKT_CMD_MODE_SENSE)      ||
        (pc->vo_command==ATAPI_PKT_CMD_START_STOP_UNIT) ||
        (pc->vo_command==ATAPI_PKT_CMD_FORMAT_UNIT))
    {
        save_vo_command=pc->vo_command;
        pc->vo_command=ATAPI_CMD_PKT;
        switch(save_vo_command)
        {
            case    IDE_CMD_READS:      /* Read sector(s) */
                pc->timer<<=1;                  /* increase the timer to allow for spin up */
                pc->drive[phys_drive].atapi_packet.generic.op_code=ATAPI_PKT_CMD_READ;
                break;
            case    IDE_CMD_WRITES:     /* Write sector(s) */
                pc->timer<<=1;                  /* increase the timer to allow for spin up */
                pc->drive[phys_drive].atapi_packet.generic.op_code=ATAPI_PKT_CMD_WRITE;
                break;
            case    ATAPI_PKT_CMD_TEST_UNIT_READY:
                pc_memfill(&pc->drive[phys_drive].atapi_packet, sizeof(ATAPI_PACKET), (byte) 0);
                /* fall thru */
            case    ATAPI_PKT_CMD_MODE_SENSE:
            case    ATAPI_PKT_CMD_REQUEST_SENSE:
                pc->timer<<=1;                  /* increase the timer to allow for spin up */
                pc->drive[phys_drive].atapi_packet.generic.op_code=save_vo_command;
                break;
            case ATAPI_PKT_CMD_START_STOP_UNIT:
                /* timer should be already set for a few minutes */
                pc_memfill(&pc->drive[phys_drive].atapi_packet, sizeof(ATAPI_PACKET), (byte) 0);
                /* Eject the packet if possible */
                pc->drive[phys_drive].atapi_packet.start_stop.op_code=ATAPI_PKT_CMD_START_STOP_UNIT;
                pc->drive[phys_drive].atapi_packet.start_stop.eject = 0x02;
                break;
            case    ATAPI_PKT_CMD_FORMAT_UNIT:
                /* timer should be already set for a few minutes */
                pc_memfill(&pc->drive[phys_drive].atapi_packet, sizeof(ATAPI_PACKET), (byte) 0);
                switch(pc->drive[phys_drive].medium_type_code)                  /*                         Bytes/  Sectors/             */
                {                                                           /*                  Cyl H  Sector   Track   Capacity    */
                    case    0x22:                                               /* Formatted NEC     77 2   1024       8    1.20Mb*/
                    case    0x23:                                               /* Formatted Toshiba 80 2    512      15    1.20Mb*/
                    case    0x26:                                               /* DMF               80 2    512      21    1.7Mb*/
                    case    0x27:                                               /* NEC-DMF           77 2    512       9    720Kb*/
                    case    0x30:                                               /* Formatted UHD    963 8    512      32    120Mb */
                    case    0x31:                                               /* Unformatted UHD  963 8    512      32    120Mb */
                        pc->drive[phys_drive].atapi_packet.format.op_code=save_vo_command;
                        pc->drive[phys_drive].atapi_packet.format.defect_list_format=0x17;
                        pc->drive[phys_drive].atapi_packet.format.track_number=0x01;
                        break;
                    case    0x11:                                               /* Formatted DD      80 2    512       9    720Kb*/
                    case    0x10:                                               /* Unformatted DD    80 2    512       9    720Kb*/
                        pc->drive[phys_drive].atapi_packet.old_format.medium=0x11;
                        pc->drive[phys_drive].atapi_packet.old_format.op_code=ATAPI_PKT_CMD_OLD_FORMAT_UNIT;
                        pc->drive[phys_drive].atapi_packet.old_format.control_byte=0x21;
                        break;
                    case    0x20:                                               /* Unformatted HD    80 2    512      18    1.44Mb*/
                    case    0x24:                                               /* Formatted HD      80 2    512      18    1.44Mb*/
                        pc->drive[phys_drive].atapi_packet.old_format.medium=0x24;
                        pc->drive[phys_drive].atapi_packet.old_format.op_code=ATAPI_PKT_CMD_OLD_FORMAT_UNIT;
                        pc->drive[phys_drive].atapi_packet.old_format.control_byte=0x21;
                        break;
                    default:
                        return(FALSE);
                }
                break;
            case    IDE_CMD_ERASES:     /* Erase sector(s) */
            case    IDE_CMD_WRITES_NE:  /* Write sector(s) No pre-erase */
            case    IDE_CMD_WRITEM:     /* Write multiple sectors/interrupt */
            case    IDE_CMD_WRITEM_NE:  /* Write multiple No pre-erase */
            case    IDE_CMD_READM:      /* Read multiple sectors/interrupt */
            case    IDE_CMD_SETM:       /* Set multiple mode */
            default:
                pc->error_code=IDE_ERC_BAD_CMD;
                return(FALSE);
        }
        pc->drive[phys_drive].atapi_packet.generic.lun=0;
        pc->drive[phys_drive].atapi_packet.generic.reserved1=
        pc->drive[phys_drive].atapi_packet.generic.reserved2=
        pc->drive[phys_drive].atapi_packet.generic.reserved3=
        pc->drive[phys_drive].atapi_packet.generic.reserved4=0;
    /* Now load the rest of the register file. (send command last) */
        if(pc->drive[phys_drive].media_descriptor==0xef)
            ide_wr_drive_head(pc, (pc->vo_drive_head|0xa0)&0xb0);               /* ALAN CDROM */
        else
            ide_wr_drive_head(pc, pc->vo_drive_head|0xa0);                          /* 176 Atapi Drive Select */
        while((pc->vi_status = ide_rd_status(pc))&(IDE_STB_BUSY|IDE_STB_DRQ))   /* wait till busy off and drq off*/
        {
            pc->vi_sector_number = ide_rd_sector_number(pc);
            if(pc->vi_sector_number&IDE_IRR_CoD)
            {
                if(pc->vi_sector_number&IDE_IRR_IO)
                    INWORD(pc->register_file_address + IDE_OFF_DATA);               /* read a word  */
                 else
                    OUTWORD(pc->register_file_address + IDE_OFF_DATA, 0x0000);      /* write a word */
            }
            else
            {
                if(loop_count)
                    loop_count--;
                else
                {
                    ide_wr_command(pc, IDE_CMD_SOFT_RESET);
                    loop_count=8;
                }
            }
        }
        utemp=pc->drive[phys_drive].atapi_packet.generic.transfer_length.lsb;
        utemp += (word)(pc->drive[phys_drive].atapi_packet.generic.transfer_length.msb<<8);
        utemp<<=9;
        ide_wr_cyl_low(pc,  utemp);        /* 174 Atapi Byte Count Register (bits 0-7) */
        ide_wr_cyl_high(pc, utemp>>8);     /* 175 Atapi Byte Count Register (bits 8-15) */
        ide_wr_feature(pc, pc->vo_feature);/* 171 Atapi Features */

    /* Write the digital output register (interrupts on/off) */
        ide_wr_dig_out(pc, pc->vo_dig_out | 0x08);

    /* The register file is loaded.Now load the command into the command register. */
        ide_wr_command(pc, ATAPI_CMD_PKT);
        if(pc->drive[phys_drive].CMD_DRQ_type == 0x01)                              /* CDROM Alan*/
        {
            // DRQ type is == 1. drive interrupts when ready for packet
            if (!(pc->vo_dig_out & IDE_OUT_IEN))    /* Interupt mode */
            {
                if (!OS_IDE_SIGNAL_TEST(pc->controller_number, pc->timer))
                    return(ide_error(pc,IDE_ERC_BUS));
            }
            else
            {
               // DRQ type is == 1. but we aren't using interrupt
               // This is not guaranteed to always work
                if (!ide_wait_not_busy(pc, pc->timer)) /* Polled mode */
                    return(ide_error(pc,IDE_ERC_BUS));
            }
        }
        else
        {
            /* CDROM Alan*/
            // DRQ type is != 1. drive drops busy and asserts drq
            if (!(ide_wait_not_busy(pc, TIMEOUT_TYPICAL) && ide_wait_drq(pc, TIMEOUT_TYPICAL)))
            {
                pc->vo_command=save_vo_command;
                return(ide_error(pc,IDE_ERC_BUS));
            }                                                                        /* CDROM Alan*/
        }                                                                            /* CDROM Alan*/

        // DRQ should be set error should be clear
        if(!(ide_rd_status(pc)&IDE_STB_DRQ)||(ide_rd_status(pc)&IDE_STB_ERROR))
        {
            return(ide_error(pc,IDE_ERC_BUS));
        }

        save_useraddress=pc->user_address;
        pc->user_address=(PFBYTE)&pc->drive[phys_drive].atapi_packet;

//      if((ide_rd_sector_count(pc)&0x03)!=0x01)
//          _asm int 3
        if(!ide_out_words(pc, sizeof(ATAPI_PACKET_DESC)>>1))            /* Packet size /2 */
            return(ide_error(pc,IDE_ERC_BUS));

        pc->user_address=save_useraddress;
        if(pc->drive[phys_drive].atapi_packet.generic.op_code==ATAPI_PKT_CMD_FORMAT_UNIT)
        {
            if(!ide_out_words(pc, sizeof(HIMAWARI_FORMAT_DESCRIPTOR)>>1))           /* Packet size /2 */
            {
                return(ide_error(pc,IDE_ERC_BUS));
            }
        }
        if (!(pc->vo_dig_out & IDE_OUT_IEN))    /* Interupt mode */
        {
            if (!OS_IDE_SIGNAL_TEST(pc->controller_number, pc->timer))
                return(ide_error(pc,IDE_ERC_BUS));
        }
        else
        {
            if (!ide_wait_not_busy(pc, pc->timer)) /* Polled mode */
                return(ide_error(pc,IDE_ERC_BUS));
        }
        if (ide_rd_status(pc)&IDE_STB_ERROR)    /* if error */
        {
            if (save_vo_command != ATAPI_PKT_CMD_TEST_UNIT_READY)
                return(ide_error(pc,IDE_ERC_STATUS));
        }
        words_remaining = ((dword)pc->sectors_remaining)<<10;           /* Calculate the number of words (blocks * 1024) CDROM Jerry; I think this is in error in the Himawari Code */
        while(ide_rd_status(pc)&IDE_STB_DRQ)                        /* if DRQ then data to transfer */
        {
            words_to_transfer =(dword)(((ide_rd_cyl_low(pc))+(ide_rd_cyl_high(pc)<<8))>>1); /* number of words to transfer */
            if(words_remaining)
            {
                if(words_remaining<words_to_transfer)
                    words_to_transfer=words_remaining;
                switch(ide_rd_sector_count(pc)&0x03)
                {
                    case    0x00:                                           /* write to device */
                        ide_out_words(pc, (word)words_to_transfer);
                        break;
                    case    0x02:                                           /* read from device */
                        ide_in_words(pc, (word)words_to_transfer);
                        break;
                    case    0x01:
                    case    0x03:
                        return(ide_error(pc,IDE_ERC_BUS));
                }
            }
            else
            {
                switch(ide_rd_sector_count(pc)&0x03)
                {
                    case    0x00:                                           /* write to device */
                        for (i=0; i < words_to_transfer; i++)
                            OUTWORD(pc->register_file_address,dummyWord);
                        break;
                    case    0x02:                                           /* read from device */
                        for (i=0; i < words_to_transfer; i++)
                            dummyWord = INWORD(pc->register_file_address);
                        break;
                    case    0x01:
                    case    0x03:
                        return(ide_error(pc,IDE_ERC_BUS));
                }
            }

            words_remaining -= words_to_transfer;
            if(words_remaining)
            {
                if (!(pc->vo_dig_out & IDE_OUT_IEN))    /* Interupt mode */
                {
                     if (!OS_IDE_SIGNAL_TEST(pc->controller_number, pc->timer))
                            return(ide_error(pc,IDE_ERC_BUS));
                }
                else
                {
                    if (!ide_wait_not_busy(pc, pc->timer)) /* Polled mode */
                            return(ide_error(pc,IDE_ERC_BUS));
                }
            }
        }
        pc->vo_command=save_vo_command;

        if (ide_rd_status(pc)&IDE_STB_ERROR)    /* if error */
                return(ide_error(pc,IDE_ERC_STATUS));

        if (ide_rd_status(pc)&IDE_STB_DRQ)     /* if drq */
            return(ide_error(pc,IDE_ERC_BUS));
    }
    else
#endif /* (IDE_USE_ATAPI) */

    {
     /* Now load the rest of the register file. (send command last) */
        ide_wr_sector_count(pc, pc->vo_sector_count);
        ide_wr_sector_number(pc, pc->vo_sector_number);
        ide_wr_cyl_low(pc,  pc->vo_cyl_low);
        ide_wr_cyl_high(pc, pc->vo_cyl_high);
        ide_wr_drive_head(pc, pc->vo_drive_head);
        ide_wr_feature(pc, pc->vo_feature);
     /* Write the digital output register (interrupts on/off) */
        ide_wr_dig_out(pc, pc->vo_dig_out);
     /* The register file is loaded.Now load the command into the command register. */

        ide_wr_command(pc, pc->vo_command);

        if ((pc->vo_command == IDE_CMD_WRITES) ||
            (pc->vo_command == IDE_CMD_WRITES_NE) ||
            (pc->vo_command == IDE_CMD_WRITEM) ||
            (pc->vo_command == IDE_CMD_WRITEM_NE) )
        {
            /* Busy should deassert. DRQ should assert */
            if (!(ide_wait_not_busy(pc, pc->timer) && ide_wait_drq(pc, pc->timer)))
            {
                pc->error_code = IDE_ERC_BUS;
                pc->command_complete = TRUE;            /* Shesssaaa hung */
                return(FALSE);
            }
            if (pc->sectors_remaining >= (word) pc->block_size)
                utemp = (word) pc->block_size;
            else
                utemp = pc->sectors_remaining;

            ide_out_words(pc, (word) (utemp << 8));/* 256 times xfer size */
            pc->sectors_remaining -= utemp;
        }

    /* The NEW SMART WAY OF DOING IT. DOING THE DATA TRANSFER AT THE APP LAYER */
        while (!pc->command_complete)
        {
            if (!(pc->vo_dig_out & IDE_OUT_IEN))    /* Interupt mode */
            {
                /* Wait for a signal of completion from ide_interrupt. Pass in
                   pc->timer (# ticks to wait before detecting a timeout */
                if (!OS_IDE_SIGNAL_TEST(pc->controller_number, pc->timer))
                    goto bail;
            }
            else
            {
                io_delay(); /* Give time for BUSY to assert */
                io_delay();
                if (!ide_wait_not_busy(pc, pc->timer)) /* Polled mode */
                {
    bail:
                    pc->error_code      = IDE_ERC_TIMEOUT;
                    pc->command_complete = TRUE;            /* Shesssaaa hung */
                }
            }
            if (!pc->command_complete)
                ide_interrupt(pc->controller_number);
        }
    }
    if (pc->error_code)
        return(FALSE);
    else
        return(TRUE);
#else
      return(TRUE); /* */
#endif
}

/*  ide_interrupt - Respond to the ide_disk interupt.
* Inputs:
*   uses values in cs (the control structure)
* Outputs:
*   pc->command_complete and pc->error_code are set. If error_code is non zero
*   the command failed.
* Returns:
*   Nothing
*
*   This routine is called by ide_isr or do_command if it is polling. Its job
*   is to
*   determine the cause of the IDE disk interrupt and process it correctly.
*   On multi block reads and writes it performs the data transfer and returns if
*   the multiblock transfer is incomplete. In other cases it checks the status
*   bits for errors. If no errors were found pc->error_code is zero other wise
*   pc->error_code is set to an appropriate value. If the driver is in interrupt
*   mode the task is woken up when command_complete is set.
*
*/

void ide_interrupt(int controller_no)                       /* __fn__ */
{
#if 0
word utemp;
PIDE_CONTROLLER pc;

    pc = &controller_s[controller_no];

 /* Read the status register. This also clears the interrupt status if pending */
    pc->vi_status = ide_rd_status(pc);

 /* Read the sector count register. We'll need it in reads and writes */
    pc->vi_sector_count = ide_rd_sector_count(pc);

  /* Check if the drive reported an error */
    if (pc->vi_status & IDE_STB_ERROR)
    {
// BUGBUGBUG - For READS and READM commands we need to read the data
// to put the controller in command mode

        ide_read_register_file(pc);
        /* Report the error on all but diagnostipc-> The error bits
            are treated differently on this command. */
        if (pc->vo_command != IDE_CMD_DIAG)
        {
            pc->error_code = IDE_ERC_STATUS;
            goto io_done_label;
        }
    }
    /* =================================================================== */
    /* ================= Now process command completes==================== */
    /* =================================================================== */

    /* Reads and Write are treated differently from the rest of the commands.
        They may recieve multiple interrupts and the performance of this
        routine is very important. To pick up some performance we only read
        the register file entries that we need.
    */
/* Command::::: IDE_CMD_READM - read multiple, IDE_CMD_READS - read sector(s) */
    if((pc->vo_command == IDE_CMD_READM)||(pc->vo_command == IDE_CMD_READS))
    {
        if (pc->sectors_remaining >= (word) pc->block_size)
            utemp = (word) pc->block_size;
        else
            utemp = pc->sectors_remaining;
//BUGBUGBUG - We should compare the sector count register.

        if (!ide_in_words(pc, (word) (utemp << 8)))/* 256 times xfr size */
        {
            /* Serious problem. Bus state incorrect */
            pc->error_code = IDE_ERC_BUS;
            goto io_done_label;
        }
        pc->sectors_remaining -= utemp;

        /* see if we've completed transferring all of our blocks */
        if (pc->sectors_remaining)
            return;             /* NOPE - More to come */
        else
        {
            ide_read_register_file(pc);
            if (pc->vi_status & IDE_STB_ERROR)
                pc->error_code = IDE_ERC_STATUS;
            goto io_done_label;
        }
    }

/* Command::::: IDE_CMD_WRITEM IDE_CMS_WRITES - write multiple, write sectors */
    if ((pc->vo_command == IDE_CMD_WRITES) ||
        (pc->vo_command == IDE_CMD_WRITES_NE) ||
        (pc->vo_command == IDE_CMD_WRITEM) ||
        (pc->vo_command == IDE_CMD_WRITEM_NE))
    {
        if (!pc->sectors_remaining)
        {
            /* Sector count reg is 0. we're done. We'll read the register
                File in case we want to look at the values */
            ide_read_register_file(pc);
            goto io_done_label;
        }
    /* Not Done. We have to send more data */
        /* Note: blocks size is 1 for write sectors */
        if (pc->sectors_remaining >= (word) pc->block_size)
            utemp = (word) pc->block_size;
        else
            utemp = pc->sectors_remaining;
        ide_out_words(pc, (word) (utemp << 8));/* 256 times xfer size */
        pc->sectors_remaining -= utemp;
        return;     /* Return from the int with the command still valid. */
    }

    /* all other interrupts are not as performance sensitive so load the
        register file up */
    ide_read_register_file(pc);

    if(pc->vo_command == IDE_CMD_DIAG)
    {
#if (ZERO)
        /* Diagnostics return 01 on no error */
        if (pc->vi_error != 0x01)
                pc->error_code = IDE_ERC_DIAG;
        goto io_done_label;
#else
        /* Diagnostics return 01 on no error */
/*      if (pc->vi_error != 0x01)*/                                                     /* this fails if either drive fails*/
/*              pc->error_code = IDE_ERC_DIAG;*/
/* the following tests to see if the relavent drive failed */
        if(pc->vo_drive_head&0x10)
            {
            if ((pc->vi_error == 0x00)||(pc->vi_error == 0x81))                         /* drive 1 failure */
                pc->error_code = IDE_ERC_DIAG;
            }
        else
            if ((pc->vi_error != 0x01)&&(pc->vi_error != 0x81))                         /* drive 0 failure */
                pc->error_code = IDE_ERC_DIAG;
        goto io_done_label;
#endif
    }
    else
    {
        if ((pc->vo_command == IDE_CMD_IDENT) || (pc->vo_command == ATAPI_CMD_IDENT))   /* :::::- Identify drive completed */
        {
            if (!(pc->vi_status & IDE_STB_DRQ))     /* Drive should be requesting */
            {
                /* Serious problem. Bus state incorrect */
                pc->error_code = IDE_ERC_BUS;
                goto io_done_label;
            }
            ide_in_words(pc, 256); /* 256 times xfr size 1 block */
            ide_read_register_file(pc);
            if (pc->vi_status & IDE_STB_ERROR)
                pc->error_code = IDE_ERC_STATUS;
        }
    }

io_done_label:
 /* If it gets here the current command is complete. If pc->error_code is
    zero we had success */
    pc->command_complete = TRUE;
    return;
#else
return;
#endif
}


/* void ide_clear_voregs()
*
*  This routine clears the virtual output register file to a known state.
*  All commands first call this routine. This is done because they all
*  eventually send the vo_regs to the ide drive. We want them to be in a
*  known state when sent.
*
*  Note: We don't clear the digital output register. This is used to enable
*       interrupts on the drive. We don't want to effect this each time.
*
*  This routine is portable
*/

static void ide_clear_voregs(PIDE_CONTROLLER pc) /* __fn__ */
{
    pc->vo_write_precomp =
    pc->vo_sector_count  =
    pc->vo_sector_number =
    pc->vo_cyl_low      =
    pc->vo_cyl_high     =
    pc->vo_drive_head   =
    pc->vo_feature      =
    pc->vo_command      =  0;
}

/* ide_wait_not_busy - Wait for the busy bit to deassert
*
*
*  This routine polls the busy bit in the alternate status register
*  until is clears. It uses a watchdog timer to guard against
*  latchup
*
*   Returns:
*       TRUE if the bit cleared
*       FALSE  if it timed out.
*
*/

BOOLEAN ide_wait_not_busy(PIDE_CONTROLLER pc,int ticks) /* __fn__ */
{
#if 0
byte alt_status;
dword  l;
dword  lticks;

    alt_status = ide_rd_alt_status(pc);
    if (!(alt_status & IDE_STB_BUSY))
        return(TRUE);

    /* Set a watchdog to time out in ticks seconds */
    lticks = l = ks_get_ticks();
    lticks += ticks;
    if (l > lticks)
        lticks = ticks;

    while(alt_status & IDE_STB_BUSY)
    {
        if (ks_get_ticks() > lticks)
            break;                      /* timer expired. hung, */
        alt_status = ide_rd_alt_status(pc);
    }
    if(alt_status & IDE_STB_BUSY)
    {
        pc->error_code      = IDE_ERC_TIMEOUT;
        return(FALSE);
    }
    else
        return(TRUE);
#else
   return(TRUE);
#endif
}


/* ide_wait_ready - Wait for the ready bit to assert
*
*
*  This routine polls the ready bit in the alternate status register
*  until is asserts. It uses a watchdog timer to guard against
*  latchup
*
*   Returns:
*       TRUE if the bit set
*       FALSE  if it timed out.
*
*/

BOOLEAN ide_wait_ready(PIDE_CONTROLLER pc,int ticks) /* __fn__ */
{
#if 0
byte alt_status;
dword  l;
dword  lticks;

    alt_status = ide_rd_alt_status(pc);
    if (alt_status & IDE_STB_READY)
        return(TRUE);

    /* Set a watchdog to time out in ticks seconds   */
    lticks = l = ks_get_ticks();
    lticks += ticks;
    if (l > lticks)
        lticks = ticks;

    while(!(alt_status & IDE_STB_READY))
    {
        if (ks_get_ticks() > lticks)
            break;                      /* timer expired. hung, */
        alt_status = ide_rd_alt_status(pc);
    }
    if(!(alt_status & IDE_STB_READY))
    {
        pc->error_code      = IDE_ERC_TIMEOUT;
        return(FALSE);
    }
    else
        return(TRUE);
#else
   return(TRUE);
#endif
}




/* ide_wait_drq - Wait for the data request bit to assert
*
*
*  This routine polls the drq bit in the alternate status register
*  until it asserts. It uses a watchdog timer to guard against
*  latchup.
*
*   If the bit never sets ERC_BUS is set
*
*   Returns:
*       TRUE if the bit set
*       FALSE  if it timed out.
*
*/

BOOLEAN ide_wait_drq(PIDE_CONTROLLER pc, int ticks) /* __fn__ */
{
#if 0
byte alt_status;
dword lticks, l;
int i;


    /* At first stay in a tight loop without a watch dog. This
        is because DRQ should come up fast. We don't want the overhead of
        setting a watchdog */
    for (i =0; i < 10000; i++)
    {
        alt_status = ide_rd_alt_status(pc);
        if (alt_status & IDE_STB_DRQ)
            return(TRUE);
    }

    /* Set a watchdog to time out in ticks seconds */
        /* Set a watchdog to time out in ticks seconds */
    lticks = l = ks_get_ticks();
    lticks += ticks;
    if (l > lticks)
        lticks = ticks;

    while(!(alt_status & IDE_STB_DRQ))
    {
        if (ks_get_ticks() > lticks)
            break;                      /* timer expired. hung, */
        alt_status = ide_rd_alt_status(pc);
    }

    if(!(alt_status & IDE_STB_DRQ))
    {
        pc->error_code      = IDE_ERC_BUS;
        return(FALSE);
    }
    else
        return(TRUE);
#else
   return(TRUE);
#endif

}

/* void ide_read_register_file(pc)
*
*  This routine reads the register file into the vi_xxxx fields
*  in ide control structure. It is called after a drive interrupt
*  has occured and register file data is needed.
*
*/

#ifdef CORE_FUTURE_USE
static void ide_read_register_file(PIDE_CONTROLLER pc) /* __fn__ */
{
#if 0
    pc->vi_error        = ide_rd_error(pc);
    pc->vi_sector_count  = ide_rd_sector_count(pc);
    pc->vi_sector_number = ide_rd_sector_number(pc);
    pc->vi_cyl_low      = ide_rd_cyl_low(pc);
    pc->vi_cyl_high     = ide_rd_cyl_high(pc);
    pc->vi_drive_head   = ide_rd_drive_head(pc);
    pc->vi_status       = ide_rd_status(pc);
    pc->vi_drive_addr   = ide_rd_drive_address(pc);
#endif
}
#endif /* CORE_FUTURE_USE */

#endif /* (USE_PCMCIA_ATA   || USE_TRUE_IDE) */

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/


