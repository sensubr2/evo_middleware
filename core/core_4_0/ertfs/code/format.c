#ifdef FAT_SUPPORT

#include "mwpcdisk.h"

BOOLEAN floppy_format(word driveno, int drivesize, int interleave, void (*callback)(int, int));
BOOLEAN devio_format(int driveno);
BOOLEAN ide_format(int driveno);
char *get_volume_label(void);

#if (RTFS_WRITE)
#define BIN_VOL_LABEL 0x12345678L
extern KS_CONSTANT char volume_label[12];

#if (USE_RAMDISK)
word ramdisk_size(word);
#endif

#if (USE_RAMDISK)
word sram_size(int);
#endif

#if (USE_RAMDISK || USE_PCMCIA_SRAM)
BOOLEAN do_ramdisk_format(int driveno, int nblocks);
#endif




char *get_volume_label(void)
{
    return((char *) &volume_label[0]);
}


/***************************************************************************
    pc_format   -  Format an ATA card.

Description
    Place a standard partition and volume on an ATA card.
    This routine uses the ATA identify drive command to ascertain
    the drive parameters from the card. It then parttions an formats
    the device based on those values.


Returns
    Returns TRUE if it was able to format the card, otherwise
    it returns FALSE.

    If pc_format fails, xn_getlasterror() will be set to one of the following:

        PEDEVICE    - Invalid device
****************************************************************************/
BOOLEAN do_floppy_format(int driveno);


BOOLEAN pc_format(char *drive)
{
    DDRIVE *pdr;
    int  driveno;
    CHECK_MEM(BOOLEAN, 0)

    driveno = (int) (pc_byte2upper(*drive) - 'A');
    if (driveno >= NDRIVES)
        goto bail;
    pdr = mem_drives_structures+driveno;
    switch (drno_to_devtype(driveno))
    {
#if (USE_PCMCIA_SRAM)
        case DEV_PCMCIA_SRAM:
#endif
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
        case DEV_TRUE_IDE_ATA:
        case DEV_PCMCIA_ATA:
#endif
#if (USE_FLOPPY)
        case DEV_FLOPPY:
#endif
#if (USE_RAMDISK)
        case DEV_RAMDISK:
#endif
            break;
        default:
            return(FALSE);
    }

    /* Abort the current mount   */
    if (pdr->opencount)
    {
        pc_dskfree((int)driveno,TRUE);
    }
    /* Make sure the card is down.. we don't want unpredictable behavior   */
    card_down(driveno);

    /* Check if it's an IDE device and do a low level open   */
    if ( (check_media_status(driveno) != 0) &&
         (check_media_status(driveno) != 0) )
    {
        card_down(driveno);
bail:
        set_errno(PEDEVICE);
        return(FALSE);
    }
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
    /* Format it. then shut the card down so we will mount it next time we're
      in */
    if ( (drno_to_devtype(driveno) == DEV_PCMCIA_ATA) ||
          (drno_to_devtype(driveno) == DEV_TRUE_IDE_ATA) )
    {
        if (!ide_format(driveno))
        {
            card_down(driveno);
            goto bail;
        }
    }
#endif
#if (USE_FLOPPY)
    /* Format it. then shut the card down so we will mount it next time we're
      in */
    if (drno_to_devtype(driveno) == DEV_FLOPPY)
    {
        if (!do_floppy_format(driveno))
        {
            card_down(driveno);
            goto bail;
        }
    }
#endif
#if (USE_PCMCIA_SRAM)
    /* Format it. then shut the card down so we will mount it next time we're
      in */
    if (drno_to_devtype(driveno) == DEV_PCMCIA_SRAM)
    {
        if (!do_ramdisk_format(driveno, sram_size(driveno)))
        {
            card_down(driveno);
            goto bail;
        }
    }
#endif

#if (USE_RAMDISK)
    /* Format it. then shut the card down so we will mount it next time we're
      in */
    if (drno_to_devtype(driveno) == DEV_RAMDISK)
    {
        if (!do_ramdisk_format(driveno, ramdisk_size(driveno)))
        {
            card_down(driveno);
            goto bail;
        }
    }
#endif


    card_down(driveno);
    return(TRUE);
}

word pc_fat_size(word nreserved, word cluster_size, word n_fat_copies, word root_sectors, dword volume_size, int *nibs_per_entry);

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)


extern KS_CONSTANT byte part_boot[218];

static BOOLEAN ide_fdisk(byte *pbuf, dword partition_size, word n_cyls,
                word n_heads,   word sec_ptrack, int driveno, int   nibs_per_entry)
{
    PTABLE part;
    word utemp;
    word utemp2;
    int drive_lun;

    drive_lun = drno_to_devlun(driveno);

    pc_memfill(&part, sizeof(part), (byte) 0);
    pc_memfill(pbuf, 512, (byte) 0);
#if 0 /* svs - comment for now because format can be done later */
    /* Copy in the boot code   */
    copybuff(pbuf, &part_boot[0], sizeof(part_boot));
#endif

    /* Now fill in partition entry 0   */
    part.ents[0].boot = 0x80;   /* Set this to 0x80  for bootable */
    part.ents[0].s_head = 1;    /* Start at head 1 */
    fr_WORD((byte *) &(part.ents[0].s_cyl), (word)1); /* Cyinder at 0, sector 1 */

    if (partition_size > (dword) 0xffff)
#if (FAT32)
        if (nibs_per_entry == 8)
            part.ents[0].p_typ = 0x0b;              /* DOS 32 bit */
        else
#endif
            part.ents[0].p_typ = 6;             /* Huge */
    else
    {
        if (nibs_per_entry == 4)
            part.ents[0].p_typ = 4;             /* DOS 16 bit */
        else
            part.ents[0].p_typ = 1;             /* DOS 12 bit */
    }
        /* Ending head is NHEADS-1 since heads go from 0 to n     */
    part.ents[0].e_head = (byte) (n_heads-1);
    /* Ending cylinder is in the top ten bits, secptrack in lower 6 ??     */
    /* -2 cause we leave one free and ncyls is count of cyls, we want the
       lst cyl */
    utemp = (word)(((n_cyls-2) & 0xff) << 8);   /* Low 8 bit to hi bite */
    utemp2 = (word)(((n_cyls-2) >> 2) & 0xc0);  /* Hi 2 bits to bits 6 + 7 */
    utemp |= utemp2;
    utemp |= sec_ptrack;

    fr_WORD((byte *)&(part.ents[0].e_cyl), utemp);
    /* We always start one track into the drive. So relative sector starting
    sector is sec_ptrack */
    fr_DWORD((byte *)&(part.ents[0].r_sec), (dword) sec_ptrack);
    /* And partition size   */
    fr_DWORD((byte *)&(part.ents[0].p_size), partition_size);
    /* Now for the signature   */
    fr_WORD((byte *)&(part.signature), 0xAA55);

    /* Now copy the partition into a block   */
    /* The info starts at buf[1be]           */
#if 0 /* svs - comment for now because format can be done later */
   copybuff((pbuf + 0x1be), &part, sizeof(PTABLE));
#endif
    /* try the write   */
    return(ide_io(drive_lun, 0 /*blockno*/, pbuf, 1 , WRITING, TRUE));
}

/*extern KS_CONSTANT byte bootcode[201];   */
extern KS_CONSTANT byte bootcode[0x1E5];
extern KS_CONSTANT FORMAT_DEC_TREE f_d_c[];


BOOLEAN ide_format(int driveno)
{
    byte *pbuf;
#if (PREERASE_ON_FORMAT)
    dword ltemp;
#endif
    dword partition_size;
    dword disk_size;
    int i;
    int     nibs_per_entry;
    word n_cyls;
    word n_heads;
    word sec_ptrack;
    word root_start=0;
    BLKBUFF *buf;
    int phys_drive;
    PIDE_CONTROLLER pc;
    BOOLEAN ret_val;
    byte secpalloc;
    word secpfat;
    int root_sectors;
    int root_entries;
    int drive_lun;

    drive_lun = drno_to_devlun(driveno);

    /* Get drive control info   */
    phys_drive = drno_to_phys(drive_lun);
    pc = drno_to_controller(drive_lun);

    /* Get drive geometry   */
    n_heads =  (word) pc->drive[phys_drive].num_heads;
    sec_ptrack = (word) pc->drive[phys_drive].sec_p_track;
    if(pc->drive[phys_drive].enable_mapping == TRUE)
        root_start=sec_ptrack;
    n_cyls = (word) pc->drive[phys_drive].num_cylinders;

    /* Get drive geometry   */
    if (!(n_heads && sec_ptrack &&  n_cyls))
        return (FALSE);

    ret_val = FALSE;            /* Start by assuming failure */

    /* Grab some working space   */
    buf = pc_scratch_blk();
    if (!buf)
        return(FALSE);

    pbuf = buf->data;

    disk_size = (dword) n_cyls;
    disk_size = disk_size * (dword) n_heads;
    disk_size = disk_size * (dword) sec_ptrack;
    partition_size = disk_size;
    /*  Subtract out the reserved track in the front of the drive
        and one cylinder at the end of the volume that fdisk uses */
    if(pc->drive[phys_drive].enable_mapping == TRUE)
        partition_size = disk_size - (dword) ((n_heads + 1) * sec_ptrack);

   if(pc->drive[phys_drive].media_descriptor==0xf8)                         /* if hard disk media */
        {
        for(i = 0; 1; i++)
            if (!f_d_c[i].n_blocks || disk_size <= f_d_c[i].n_blocks)
                {
                root_entries = f_d_c[i].ents_p_root;
                secpalloc = (byte) f_d_c[i].sec_p_alloc;
                break;
                }
        }
    else
        {
        secpalloc = pc->drive[phys_drive].allocation_unit;
        root_entries = 112;
        }
   root_sectors = (int) (root_entries/16);

    /* Calculate sectors per pfat was not provided calculate it here     */
    secpfat = pc_fat_size(  (word)1 /* reserved */, (word)secpalloc,
                            (word)2 /*numfats*/, (word)root_sectors  /* root sectors */,
                            partition_size, &nibs_per_entry);

#if (PREERASE_ON_FORMAT)
    if(pc->drive[phys_drive].protocol!=2)
    /* Erase all sectors 1 track at a time starting at the end of the root   */
        {
        for (ltemp = root_start + 1;ltemp < partition_size - (root_start + 1);ltemp += sec_ptrack)
            if (!(devio_erase(drive_lun, ltemp, sec_ptrack, TRUE)))
                goto done;
        }
#if (IDE_USE_ATAPI)
    else
        if(!devio_format(drive_lun))
            goto done;
#endif
#else
#if (IDE_USE_ATAPI)
    if(pc->drive[phys_drive].protocol==2)
        switch(pc->drive[phys_drive].medium_type_code)                  /*                         Bytes/  Sectors/             */
            {                                                           /*                  Cyl H  Sector   Track   Capacity    */
            case    0x10:                                               /* Unformatted DD    80 2    512       9    720Kb*/
            case    0x31:                                               /* Unformatted UHD  963 8    512      32    120Mb */
            case    0x20:                                               /* Unformatted HD    80 2    512      18    1.44Mb*/
                if(!devio_format(drive_lun))
                    goto done;
                break;
            case    0x30:                                               /* Formatted UHD    963 8    512      32    120Mb */
            case    0x24:                                               /* Formatted HD      80 2    512      18    1.44Mb*/
            case    0x26:                                               /* DMF               80 2    512      21    1.7Mb*/
            case    0x22:                                               /* Formatted NEC     77 2   1024       8    1.20Mb*/
            case    0x23:                                               /* Formatted Toshiba 80 2    512      15    1.20Mb*/
            case    0x27:                                               /* NEC-DMF           77 2    512       9    720Kb*/
            case    0x11:                                               /* Formatted DD      80 2    512       9    720Kb*/
                break;
            default:
                goto done;
            }
#endif
#endif
    /* DO fdisk   */
    if(pc->drive[phys_drive].enable_mapping == TRUE)
        if (!ide_fdisk(pbuf, partition_size,  n_cyls,
                    n_heads, sec_ptrack, driveno, nibs_per_entry))
            goto done;
#if (FAT32)
    if (nibs_per_entry == 8) /* FAT32 Format */
    {
        FMTPARMS fmt;

#define BIN_VOL_LABEL 0x12345678L
#define STR_VOL_LABEL "VOLUMELABE" /* 11 chars max */

        tc_strcpy(&fmt.oemname[0], "EBSNET");
        fmt.secpalloc =      (unsigned char)  secpalloc;
        fmt.secreserved =    (unsigned short) 32;
        fmt.numfats     =    (unsigned char)  2;
        fmt.fmttype     =    FMT_FAT32;
        fmt.numhide     =    (unsigned long) sec_ptrack;
        fmt.secpfat     =    (unsigned short) 0;
        fmt.numroot     =    (unsigned short) 0;
        fmt.mediadesc   =    (unsigned char)  0xF8;
        fmt.secptrk     =    (unsigned short) sec_ptrack;
        fmt.numhead     =    (unsigned short) n_heads;
        // Subtract 1 from n_cyls since the partion contains n_cyls -1
        // cylinders
        fmt.numcyl     =     (unsigned short) (n_cyls-1);
        fmt.physical_drive_no =  (unsigned char) driveno;
        fmt.binary_volume_label = BIN_VOL_LABEL;
        tc_strcpy(fmt.text_volume_label, STR_VOL_LABEL);

        ret_val = pc_mkfs(driveno, &fmt );
        goto done;
    }
#endif

    /* now format       */
    pc_memfill(pbuf, 512, (byte) 0);
    copybuff(pbuf, (void *)&bootcode[0], sizeof(bootcode));

    fr_WORD ( pbuf+11, 512);                                /* bytes per sector */
    pbuf[13] = secpalloc;                                   /* sectors / cluster */
    fr_WORD ( pbuf+14, 1);                                  /* Number of reserved sectors. (Including block 0) */

    fr_WORD ( pbuf+17, (word) root_entries);                        /* number of dirents in root */

    if (partition_size <= 0xffffL)
        fr_WORD ( pbuf+19, (word) partition_size);      /* Non-Huge partition  */
    else
        fr_DWORD ( pbuf+32, partition_size);                /* Huge partition */

    fr_WORD ( pbuf+22, secpfat);                            /* Sectors per fat */
    /* Media descriptor   */
/*  pbuf[21] = 248;       */
    pbuf[21] = pc->drive[phys_drive].media_descriptor;      /* Media descriptor */
    fr_WORD ( pbuf+24, sec_ptrack);                         /* sectors per trak */
    fr_WORD ( pbuf+26, n_heads);                            /* number heads */
    fr_DWORD ( pbuf+28, root_start);                        /* Hidden sectors */

    pbuf[16] = 2;                                           /* number of duplicate fats */

    pbuf[38] = 0x29;                                        /* extended boot signature */
    fr_DWORD(   pbuf+39 , ks_get_ticks());                  /* Use the current tick for binary volume id */
    pc_cppad(   pbuf+43 , (unsigned char*)get_volume_label(), 11);
   if (nibs_per_entry == 3)
    pc_cppad(   pbuf+54 , (unsigned char*)string_fat_12, 8);
   else
    pc_cppad(   pbuf+54 , (unsigned char*)string_fat_16, 8);

    fr_WORD ( pbuf+510, 0xAA55);                            /* Signature */

    /* Write the root block at root_start. This is where the file syste starts   */
    if (!ide_io(drive_lun, root_start/*blockno*/, pbuf, 1 , WRITING, TRUE))
        goto done;

    pc_memfill(pbuf, 512, (byte) 0);

#if (PREERASE_ON_FORMAT)
    /* Erase all sectors 1 track at a time starting at the end of the root     */
    for (ltemp = sec_ptrack + 1;
        ltemp < partition_size - (sec_ptrack + 1);
         ltemp += sec_ptrack)
    {
        if (!(devio_erase(drive_lun, ltemp, sec_ptrack, TRUE)))
            goto done;
    }
#else
    /* Now zero the the fats and root directory     */
    for (i = 1;
        i < (int) ((2 /*numfats*/ * secpfat) + 1 /* reserved */ + root_sectors); i++)
    {
        if (!ide_io(drive_lun, (dword) (i + root_start), pbuf, 1 , WRITING, TRUE))
            goto done;
    }
#endif
    /* Now put the signature in the fats   */
    pbuf[0] = pc->drive[phys_drive].media_descriptor;       /* Media descriptor */
    pbuf[1] = (byte) 0xff;
    pbuf[2] = (byte) 0xff;
    if (nibs_per_entry == 4)
        pbuf[3] = (byte) 0xff;
    if (!ide_io(drive_lun, (dword) (1 + root_start), pbuf, 1 , WRITING, TRUE))
        goto done;
    if (!ide_io(drive_lun, (dword) (1 + root_start+secpfat), pbuf, 1 , WRITING, TRUE))
        goto done;
    ret_val = TRUE;     /* We've done all we need */

done:
    pc_free_buf(buf, TRUE);
    return(ret_val);
}
#endif /* USE_PCMCIA_ATA or USE_TRUEIDE */

#if (USE_FLOPPY)


#define DT_360  1
#define DT_12   2
#define DT_720  3
#define DT_144  4

BOOLEAN do_floppy_format(int driveno);
byte os_floppy_type(int driveno);
BOOLEAN floppy_io(word driveno, dword l_sector, void KS_FAR *in_buffer, word count, BOOLEAN reading);
BOOLEAN devio_format(int driveno);


/* Callback routine for format progress     */
void fl_callback(int track, int max)
{
#if (!defined(ERTFS_SA))
    DEBUG_ERROR("Formatting track of total tracks", EBS_INT2, track, max);
#else
    tm_printf_3("Formatting %d track of %d total tracks\r",  track, max);
#endif
}


BOOLEAN do_floppy_format(int driveno)
{
FMTPARMS fmt;
int size;
int fmtno;
byte fltype;
int drive_lun;

    drive_lun = drno_to_devlun(driveno);

    /* Get the floppy type from the OS and fromat based on it   */

    fltype = os_floppy_type(drive_lun);

    switch (fltype)
    {
        case DT_360:
            fmtno = 0;    /* 360 K */
            break;
        case DT_12:
            fmtno = 2;    /* 1.2 m */
            break;
        case DT_720:
            fmtno = 1;    /* 720 K */
            break;
        case DT_144:
            fmtno = 3;    /* 1.4 m */
            break;
        default:
#if (!defined(ERTFS_SA))
        DEBUG_ERROR("Unrecognized disk ", NOVAR, 0, 0);
#else
        tm_printf("Unrecognized disk \n");
#endif
            return(FALSE);
    }

    pc_memfill(&fmt, sizeof(FMTPARMS), '\0');
    size = 0;

    if (fmtno == 0)    /* 360 K */
    {
        tc_strcpy(&fmt.oemname[0], "EBS");
        fmt.secpalloc =      (byte)  2;
        fmt.secreserved =    (word) 1;
        fmt.numfats     =    (byte)  2;
        fmt.secpfat     =    (word) 2;
        fmt.numroot     =    (word) 112;
        fmt.mediadesc =      (byte)  0xFD;
        fmt.secptrk     =    (word) 9;
        fmt.numhead     =    (word) 2;
        fmt.numcyl     =     (word) 40;
        fmt.physical_drive_no =   0;
        fmt.binary_volume_label = BIN_VOL_LABEL;
        tc_strcpy(fmt.text_volume_label, get_volume_label());
        size = 360;
    }
    else if (fmtno == 1)    /* 720 K */
    {
        tc_strcpy(&fmt.oemname[0], "EBS");
        fmt.secpalloc =      (byte)  2;
        fmt.secreserved =    (word) 1;
        fmt.numfats     =    (byte)  2;
        fmt.secpfat     =    (word) 3;
        fmt.numroot     =    (word) 0x70;
        fmt.mediadesc =      (byte)  0xF9;
        fmt.secptrk     =    (word) 9;
        fmt.numhead     =    (word) 2;
        fmt.numcyl     =     (word)  80;
        fmt.physical_drive_no = (byte) driveno;
        fmt.binary_volume_label = BIN_VOL_LABEL;
        tc_strcpy(fmt.text_volume_label, get_volume_label());
        size = 720;
    }
    else if (fmtno == 2)    /* 1.2 m */
    {
        tc_strcpy(&fmt.oemname[0], "EBS");
        fmt.secpalloc =      (byte)     1;
        fmt.secreserved =    (word)    1;
        fmt.numfats     =    (byte)     2;
        fmt.secpfat     =    (word)    7;
        fmt.numroot     =    (word)    224;
        fmt.mediadesc =      (byte)     0xF9;
        fmt.secptrk     =    (word)    15;
        fmt.numhead     =    (word)    2;
        fmt.numcyl     =     (word)    80;
        fmt.physical_drive_no =  (byte) driveno;
        fmt.binary_volume_label = BIN_VOL_LABEL;
        tc_strcpy(fmt.text_volume_label, get_volume_label());
        size = 1200;
    }
    else if (fmtno == 3)    /* 1.4 m */
    {
        tc_strcpy(&fmt.oemname[0], "EBS");
        fmt.secpalloc =      (byte)     1;
        fmt.secreserved =    (word)    1;
        fmt.numfats     =    (byte)     2;
        fmt.secpfat     =    (word)    9;
        fmt.numroot     =    (word)    224;
        fmt.mediadesc =      (byte)     0xF0;
        fmt.secptrk     =    (word)    18;
        fmt.numhead     =    (word)    2;
        fmt.numcyl     =     (word)    80;
        fmt.physical_drive_no = (byte) driveno;
        fmt.binary_volume_label = BIN_VOL_LABEL;
        tc_strcpy(fmt.text_volume_label, get_volume_label());
        size = 1440;
    }

    if (!floppy_format((word)drive_lun, size, 1, fl_callback))
    {
#if (!defined(ERTFS_SA))
        DEBUG_ERROR("Format Failed", NOVAR, 0, 0);
#else
        tm_printf("Format Failed\n");
#endif
        return(FALSE);
    }

    if (! pc_mkfs(driveno, &fmt) )
    {
#if (!defined(ERTFS_SA))
        DEBUG_ERROR("Format Failed", NOVAR, 0, 0);
#else
        tm_printf("Format Failed\n");
#endif
        return(FALSE);
    }
    else
    {
        return(TRUE);
    }
}
#endif

#if (USE_RAMDISK || USE_PCMCIA_SRAM)

BOOLEAN do_ramdisk_format(int driveno, int nblocks)
{
FMTPARMS fmt;
int drive_lun;
dword volume_size;
int nibs_per_entry;
    drive_lun = drno_to_devlun(driveno);

    volume_size = nblocks; // ramdisk_size(drive_lun);
    /* Make it divisable by 2     */
    if (volume_size & 0x1)
        volume_size -= 1;

    pc_memfill(&fmt, sizeof(FMTPARMS), '\0');

    tc_strcpy(&fmt.oemname[0], "EBS");
    fmt.secpalloc =      (byte)  1;
    fmt.secreserved =    (word) 1;
    fmt.numfats     =    (byte)  1;
    /* word pc_fat_size(word nreserved, word cluster_size,
    word n_fat_copies, word root_sectors,
    dword volume_size, int *nibs_per_entry) */
    fmt.secpfat     =   pc_fat_size(1, 1, 1, 2, volume_size, &nibs_per_entry);
    fmt.numroot     =    (word) 32;  /* Note: the two above give 32 entries/root
                                              4 give 64 etc */
    fmt.mediadesc =      (byte)  0xFD;
    /* volume_size/2 * 2 back to volume size     */
    fmt.secptrk     =    (word) (volume_size/2);
    fmt.numhead     =    (word) 1;
    fmt.numcyl     =     (word) 2;
    fmt.physical_drive_no =   0;
    fmt.binary_volume_label = BIN_VOL_LABEL;
    tc_strcpy(fmt.text_volume_label, get_volume_label());

    if (! pc_mkfs(driveno, &fmt) )
    {
#if (!defined(ERTFS_SA))
        DEBUG_ERROR("Unrecognized disk ", NOVAR, 0, 0);
#else
        tm_printf("Unrecognized disk \n");
#endif
        return(FALSE);
    }
    return(TRUE);
}
#endif

/*****************************************************************************
    PC_MKFS  -  Make a file system on a disk MS-DOS 4.0 version

 Description
    Given a drive number and a format parameter block. Put an MS-DOS
    file system on the drive:
    The disk MUST already have a low level format. All blocks on the drive
    should be intitialize with E5's or zeros.

    see pcmkfs in the samples directory.

    Some common parameters. Note: For other drive types use debug to get the
    parameters from block zero after FORMAT has been run.

            360     720     20M    80M          (DRIVE SIZE)
oemname     =====  UP TO YOU. ONLY 8 Chars matter. Right filled with ' '
secpalloc   2       2       4       8
secreserved 1       1       1       1
numfats     2       2       2       2
numroot     0x70    0x70    0x200   0x200
mediadesc   0xFD    0xF9    0xF8    0xF8
secpfat     2       3       44      88
secptrk     9       9       0x11    0x11
numhead     2       2       4       8
numcyl      40      80      612     1224

    Note: If pc_mkfs is called secpfat equal zero, secpfat will be calculated
          internally.

Returns
    Returns TRUE if the filesystem disk was successfully initialized.
See Also:
    pcmkfs.c format utility program
****************************************************************************/

BOOLEAN pc_mkfs(int driveno, FMTPARMS *pfmt)                         /*__fn__*/
{
    byte *b;
    BLKBUFF *buf;
    dword  ltotsecs;
    word totsecs;
    word nclusters = 0;
    dword  lnclusters;
    dword ldata_area;
    int fausize;
    word i,j;
#if (FAT32)
    word k;
#endif
    BLOCKT blockno;
    BOOLEAN ret_val;

    ret_val = FALSE;

    buf = pc_scratch_blk();
     b = buf->data;

    /* Build up a block 0   */
    pc_memfill(&b[0], 512, '\0');
#if (FAT32)
    if (pfmt->fmttype == FMT_FAT32)
    {
        for (i=0;i<pfmt->secreserved;i++)
        {
            /* WRITE   */
            if (!devio_write(driveno, (dword) i + pfmt->numhide, &(b[0]), 1, TRUE) )
            {
                goto errex;
            }
        }
#if (0) // NECNEC Change this to if 0
// HEREHERE - This is wrong we don't have initial free cluster value yet
        fr_DWORD( &(b[0]), (dword) 0x41615252ul);
        fr_DWORD( &(b[0x01e4]), (dword) FSINFOSIG);
        fr_DWORD( &(b[0x01e8]), (dword)0xFFFFFFFFul);
        fr_DWORD( &(b[0x01ec]), (dword)0x00000002);
        fr_WORD( &(b[0x01fe]), (word)0xaa55);

        if (!devio_write(driveno, (dword) 7 + pfmt->numhide, &(b[0]), 1, TRUE) )
        {
            goto errex;
        }
        if (!devio_write(driveno, (dword) 1 + pfmt->numhide, &(b[0]), 1, TRUE) )
        {
            goto errex;
        }
#endif
#if (INCLUDE_FAT32_BOOT_CODE)
        copybuff(&b[0],&FAT32_BOOT_CODE[512],512);
        if (!devio_write(driveno, (dword) 8 + pfmt->numhide, &(b[0]), 1, TRUE) )
        {
            goto errex;
        }
        if (!devio_write(driveno, (dword) 2 + pfmt->numhide, &(b[0]), 1, TRUE) )
        {
            goto errex;
        }
        copybuff(&b[0],&FAT32_BOOT_CODE[0],512);
#else
        pc_memfill(&b[0], 512, '\0');
#endif
    }
#endif
    b[0] = (byte) 0xe9;    /* Jump vector. Used to id MS-DOS disk */
    b[1] = (byte) 0x00;
    b[2] = (byte) 0x00;
#if (FAT32)
    if (pfmt->fmttype == FMT_FAT32)
    {
        b[0x40] = 0x80;
        b[0x41] = 0x00;
        b[0x42] = 0x29;
#if (INCLUDE_FAT32_BOOT_CODE)
        b[0] = (byte) 0xeb;    /* Jump vector. Used to id MS-DOS disk */
        b[1] = (byte) 0x58;
        b[2] = (byte) 0x90;
#endif
    }
#endif
    /* Copy the OEM name   */
    pc_cppad(&b[3], (unsigned char *)pfmt->oemname, 8);
    /* bytes per sector   */

    fr_WORD ( &(b[11]), 512);   /*X*/
    /* sectors / cluster   */
    b[13] = pfmt->secpalloc;
    /* Number of reserved sectors. (Including block 0)   */
    fr_WORD ( &(b[14]), pfmt->secreserved); /*X*/
    /* number of dirents in root   */
    fr_WORD ( &(b[17]), pfmt->numroot);     /*X*/
    /* total sectors in the volume   */

    /* Set totsecs to 0 if size > 64k. This triggers sensing huge 4.0
       partitions. */

    ltotsecs = pfmt->numcyl;
    ltotsecs *= pfmt->secptrk;
    ltotsecs *= pfmt->numhead;
#if (FAT32)
    if (pfmt->fmttype == FMT_FAT32)
        ltotsecs -= pfmt->numhide;
#endif

    if (ltotsecs > 0xffffL)
    {
        /* HUGE partition  the 3.xx totsecs field is zeroed   */
        totsecs = 0;
    }
    else
    {
        totsecs = (word) ltotsecs;
    }
    fr_WORD ( &(b[19]), totsecs);   /*X*/

    /* if secpfat was not provided calculate it here   */
    /* TONY - Bug fix 6/23/98 */
#if (FAT32)
    if (!pfmt->secpfat)
    {
        if (pfmt->fmttype == FMT_FAT32)
        {
            pfmt->secpfat = (ltotsecs + 128*pfmt->secpalloc)
                                /(128*pfmt->secpalloc + 1);
        }
    }
#endif
    /* Media descriptor   */
    b[21] = pfmt->mediadesc;
    /* sectors per trak   */
    fr_WORD ( &(b[24]), pfmt->secptrk); /*X*/
    /* number heads   */
    fr_WORD ( &(b[26]), pfmt->numhead); /*X*/
    /* number hidden sectors   */
#if (FAT32)
    if (pfmt->fmttype == FMT_FAT32)
        fr_DWORD ( &(b[28]), pfmt->numhide);
    else
#endif
        fr_WORD ( &(b[28]), 0);             /*X*/
    /* number of duplicate fats   */
    b[16] = pfmt->numfats;
#if (FAT32)
    if (pfmt->fmttype == FMT_FAT32)
    {
        fr_WORD ( &(b[22]), (word)0);
        fr_DWORD ( &(b[36]), (dword)pfmt->secpfat);
        fr_DWORD ( &(b[40]), (dword)0); /* flags and version */
        fr_DWORD ( &(b[44]), (dword)2); /* root dir starting cluster */
        fr_WORD ( &(b[48]), (word)1);   /* info sector */
        fr_WORD ( &(b[50]), (word)6); /* backup boot sector */
    }
    else
        fr_WORD ( &(b[22]), (word)pfmt->secpfat); /*X*/
#else
    fr_WORD ( &(b[22]), pfmt->secpfat); /*X*/
#endif

    /* Now fill in 4.0 specific section of the boot block   */
    if (ltotsecs > 0xffffL)
    {
        /* HUGE partition   */
        fr_DWORD ( &(b[32]), ltotsecs); /*X*/
    }
    else
    {
        fr_DWORD ( &(b[32]), 0L);       /*X*/
    }

#if (FAT32)
    if (pfmt->fmttype == FMT_DOS) {
#endif
    b[36] = pfmt->physical_drive_no;
    b[38] = 0x29;                       /* extended boot signature */
    fr_DWORD(&(b[39]) , pfmt->binary_volume_label); /*X*/
#if (FAT32)
    }
    if (pfmt->fmttype == FMT_FAT32)
    {
        pc_cppad( &(b[0x47]), (byte*)pfmt->text_volume_label, 11);
        pc_cppad( &(b[0x52]), (byte*)"FAT32",8);
    }
    else
#endif
    pc_cppad( &(b[43]), (unsigned char*)pfmt->text_volume_label, 11);

    /* Count the size of the area managed by the fat.   */
    ldata_area = ltotsecs;
    ldata_area -= pfmt->numfats * pfmt->secpfat;
    ldata_area -= pfmt->secreserved;

    /* Note: numroot must be an even multiple op INOPBLOCK   */
    ldata_area -= pfmt->numroot/INOPBLOCK;

    /* Nibbles/fat entry if < 4087 clusters then 12 bit else 16   */
    lnclusters =  ldata_area/pfmt->secpalloc;
    if (lnclusters > 0xffffL)
    {
#if (!FAT32)
        goto errex;
#endif
    }
    else
    {
        nclusters = (word) lnclusters;
    }

    fausize = (int) ( (nclusters < 4087) ? 3 : 4 );

#if (FAT32)
    fausize = (word) ( (lnclusters > 0xffffL) ? 8 : fausize);
#endif


    /* Check the FAT.
    if ( (nibbles needed) > (nibbles if fatblocks)
            trouble;
    */
    {
    long ltotnibbles;
    long lnibsinfatbls;

        /* Total nibbles = (# clusters * nibbles/cluster)   */
        ltotnibbles = nclusters;
        ltotnibbles *= fausize;

        /* How many nibbles are available.   */
        lnibsinfatbls = pfmt->secpfat;
        lnibsinfatbls <<= 10;            /* 1024 nibbles/block */

        if (ltotnibbles > lnibsinfatbls)
        {
            goto errex;
        }
    }

    if (pfmt->numroot % INOPBLOCK)
    {
        goto errex;
    }


    if (!devio_write(driveno, (dword) 0 + pfmt->numhide, &(b[0]), 1, TRUE) )
    {
        goto errex;
    }
#if (FAT32)
//
    if (pfmt->fmttype == FMT_FAT32)
    {
    // HEREHERE - Put the initial free cluster value in right
        pc_memfill(&b[0], 512, '\0');
        fr_DWORD( &(b[0]), (dword) 0x41615252ul);
        fr_DWORD( &(b[0x01e4]), (dword) FSINFOSIG);
        fr_DWORD( &(b[0x01e8]), (dword)(lnclusters-1));
        fr_DWORD( &(b[0x01ec]), (dword)0x00000002);
        fr_WORD( &(b[0x01fe]), (word)0xaa55);

        if (!devio_write(driveno, (dword) 7 + pfmt->numhide, &(b[0]), 1, TRUE) )
        {
            goto errex;
        }
        if (!devio_write(driveno, (dword) 1 + pfmt->numhide, &(b[0]), 1, TRUE) )
        {
            goto errex;
        }
    }
#endif
    /* Now write the fats out   */
    for (i = 0; i < pfmt->numfats; i++)
    {
        pc_memfill(&b[0], 512, '\0');
        /* The first 3(4) bytes of a fat are MEDIADESC,FF,FF,(FF)   */
        b[0] = pfmt->mediadesc;
        b[1] = (byte) 0xff;
        b[2] = (byte) 0xff;
#if (FAT32)
        j = (word) fausize;
        if (j==8) j=12;
        while(j > 3)
        {
            if (j%4 == 0 && fausize == 8)
                b[--j] = (byte) 0x0f;
            else
                b[--j] = (byte) 0xff;
        }
#else
        if (fausize == 4)
            b[3] = (byte) 0xff;
#endif

        blockno = pfmt->secreserved + (i * pfmt->secpfat) + pfmt->numhide;
        for ( j = 0; j < pfmt->secpfat; j++)
        {
            /* WRITE   */
            if (!devio_write(driveno, blockno, &(b[0]), 1, TRUE) )
            {
                goto errex;
            }
            blockno += 1;
            pc_memfill(&b[0], 512, '\0');
        }
    }

    /* Now write the root sectors   */
    blockno = pfmt->secreserved + pfmt->numfats * pfmt->secpfat + pfmt->numhide;
    pc_memfill(&b[0], 512, '\0');
#if (FAT32)
    if (pfmt->fmttype == FMT_FAT32)
    {
            // Bug fix 11-22-99 use <pfmt->secpalloc instead of 8
        for(k=0;k<pfmt->secpalloc;k++) // Is 8 blocks per cluster?
        {
            if (!devio_write(driveno, blockno+k, &(b[0]), 1, TRUE) )
                goto errex;
        }
    }
    else
#endif
    for ( j = 0; j < (pfmt->numroot/INOPBLOCK) ; j++)
    {
        if (!devio_write(driveno, blockno + pfmt->numhide, &(b[0]), 1, TRUE) )
        {
            goto errex;
        }
        blockno += 1;
    }
    ret_val = TRUE;

errex:      /* Not only errors return through here. Everything does. */
    pc_free_buf(buf,TRUE);
    return(ret_val);

}

word pc_fat_size(word nreserved, word cluster_size, word n_fat_copies,
                 word root_sectors, dword volume_size,
                 int *nibs_per_entry)   /*__fn__*/
{

    dword  fat_size;
    dword  total_clusters;
    word entries_per_block;


#if (FAT32)
    if ((root_sectors == 0) || ((volume_size>>11) >= 512))/* FAT32 Format */
    {
        fat_size = (volume_size + 128*cluster_size) / (128*cluster_size + 1);
        *nibs_per_entry = 8;
        return ((word)fat_size);
    }
#endif

    /* Calulate total cluster size. Assuming zero size fat:
        We round up to the nearest cluster boundary */
    total_clusters = volume_size - nreserved - root_sectors;
    total_clusters /= cluster_size;

    /* Calculate the number of fat entries per block in the FAT. If
        < 4087 clusters total the fat entries are 12 bits hence 341
        will fit. else 256 will fit
        we add in n_fat_copies * 12 here since it take 12 blocks to represent
        4087 clusters in 3 nibble form. So we add in the worst case FAT size
        here to enhance the accuracy of our guess of the total clusters.
    */

    if (total_clusters <= (dword) (4087 + (n_fat_copies * 12)) )
    {
        entries_per_block = 341;
        *nibs_per_entry = 3;
    }
    else
    {
        entries_per_block = 256;
        *nibs_per_entry = 4;
    }

    fat_size = (total_clusters + entries_per_block - 1)/entries_per_block;

    return((word) fat_size);
}

#endif  /* Write */

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/


