/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV 
	Module:			XTVFS
	File:			PortIde.h
	Author:			Semion Zak
	Date:			18/07/2000

	Description:	Platform dependent configuration for DRV_IDE
					Nec platform
	History:

****************************************************************************/
/* Register file address offsets */
/* offsets for read ops and for write ops (where write==read) */
#if 1
#define IDE_OFF_DATA                0x00
#define IDE_OFF_ERROR               0x02
#define IDE_OFF_FEATURE             0x02
#define IDE_OFF_SECTOR_COUNT        0x04
#define IDE_OFF_SECTOR_NUMBER       0x06
#define IDE_OFF_CYL_LOW             0x08
#define IDE_OFF_CYL_HIGH            0x0a
#define IDE_OFF_DRIVE_HEAD          0x0c
#define IDE_OFF_STATUS              0x0e
#else
#define IDE_OFF_DATA                0
#define IDE_OFF_ERROR               2
#define IDE_OFF_FEATURE             2
#define IDE_OFF_SECTOR_COUNT        2
#define IDE_OFF_SECTOR_NUMBER       3
#define IDE_OFF_CYL_LOW             4
#define IDE_OFF_CYL_HIGH            5
#define IDE_OFF_DRIVE_HEAD          6
#define IDE_OFF_STATUS              7
#endif
#if (USE_CONTIG_IO)
#define IDE_OFF_ALT_STATUS          0x1c
#define IDE_OFF_DRIVE_ADDRESS       0x1e
#else
#define IDE_OFF_ALT_STATUS          0x206
#define IDE_OFF_DRIVE_ADDRESS       0x207
#endif

/* NEC 
/* MSM transfer mode */
#define MSM_ATA_MODE1 0x01
#define MSM_ATA_MODE2 0x02

/* NEC Added Set Features for PIO Flow Control */
#define IDE_FEATURES_SETPIO


/*                          ============                                */

/* Error bits: These bits are returned in the error register. They are valid
                only if the error bit in the status register is set. */
#if 0
#define IDE_ERB_AMNF        0x01            /* Address mark not found */
#define IDE_ERB_RECAL       0x02            /* Seek failed during recal */
#define IDE_ERB_ABORT       0x04            /* Drive error (write fault etc)
                                                or invalid command code */
#define IDE_ERB_MCR         0x08            /* Media change request */
#define IDE_ERB_IDNF        0x10            /* Read/Write or Seek failed
                                                requested sector not found */
#define IDE_ERB_MC          0x20            /* Media change requested */
#define IDE_ERB_UNC         0x40            /* Uncorrectable data error */
#define IDE_ERB_BADBLK      0x80            /* Requested Block Is Bad */
#else

#define IDE_ERB_AMNF        0x04            /* Address mark not found */
#define IDE_ERB_RECAL       0x04            /* Seek failed during recal */
#define IDE_ERB_ABORT       0x04            /* Drive error (write fault etc)
                                                or invalid command code */
#define IDE_ERB_MCR         0x04            /* Media change request */
#define IDE_ERB_IDNF        0x04            /* Read/Write or Seek failed
                                                requested sector not found */
#define IDE_ERB_MC          0x04            /* Media change requested */
#define IDE_ERB_UNC         0x04            /* Uncorrectable data error */
#define IDE_ERB_BADBLK      0x04            /* Requested Block Is Bad */
#endif

/* Status bits: These bits are returned in the status register. If the 
                busy bit is set no other bits are busy              */
#if 0
#define IDE_STB_ERROR       0x01            /* Error occured: consult error reg */
#define IDE_STB_INDEX       0x02            /* Pulses as the disk rotates */
#define IDE_STB_CORRECTED   0x04            /* The drive had to use ECC on the data */
#define IDE_STB_DRQ     0x08            /* Drive will send or accept data */
#define IDE_STB_ONTRACK 0x10            /* Set when the head is on track */
#define IDE_STB_WFAULT      0x20            /* Drive write fault occured */
#define IDE_STB_READY       0x40            /* Drive is up and spinning if 1 */
#define IDE_STB_BUSY        0x80            /* Drive side cpu is busy. It owns
                                             the register file now. All register
                                                File accesses from the host side
                                                will return status register 
                                                contents */
#else
#define IDE_STB_ERROR       0x01   
#define IDE_STB_INDEX       0x01 
#define IDE_STB_CORRECTED   0x01
#define IDE_STB_DRQ     	0x08   
#define IDE_STB_ONTRACK 	0x80  
#define IDE_STB_WFAULT      0x01
#define IDE_STB_READY       0x40
#define IDE_STB_BUSY        0x80

#endif

typedef struct ide_control
    {
    int opencount;
#if (USE_IDE_MEMMODE)
    byte  KS_FAR *register_file_address; /* Address of the controller if memory mode */
#else
    IOADDRESS register_file_address;        /* Address of the controller */
#endif
    int interrupt_number;         /* -1 if not being used */
    int controller_number;

    BOOLEAN transfer_mode;          /* NEC Mode 1 or mode 2 */
    BOOLEAN command_complete;       /* Set by ISR when operation is complete */

    word error_code;            /* Set if an error occured - This is the error
                                    reported to the user */
    word timer;             /* Command fails if this much time elapsed */
    byte  block_size;           /* Block size for read/write multiple cmds */
    word sectors_remaining; /* Sectors remaining for read/write mult */
    PFBYTE user_address;    /* C pointer address of the user's buffer */
                
    /* Geometry of the drives */
    IDE_DRIVE_DESC drive[2];
    
    /* Virtual output register file - we load these and then send them to
        the IDE drive. */
    byte vo_write_precomp;  /* Used to turn on read ahead on certain drives */
    byte vo_sector_count;   /* Sector transfer request */
    byte vo_sector_number;  /* Sector number request    */
    byte vo_cyl_low;        /* Low byte of cylinder */
    byte vo_cyl_high;       /* High byte of cylinder    */
    byte vo_drive_head; /* Drive & Head register    
                                Bit 5 == 1
                                Bit 4 = Drive 0/1 == C/D,
                                bit 0-3 == head */
    byte vo_feature;        /* Feature register */
    byte vo_command;        /* command register see command patterns above (W) */
    byte vo_dig_out;        /*  Digital output register. Bits enable interrupts
                                and software reset See BIT patterns above */

    /* Virtual input register file - We read these from the drive during our
        command completion code */
    byte vi_error;          /* Error register. See IDE_ERB_XXXX above */
    byte vi_sector_count;   /* # Sectors left in request */
    byte vi_sector_number;  /* Current sector number in request  */
    byte vi_cyl_low;        /* Low byte of cylinder in request  */
    byte vi_cyl_high;       /* High byte of cylinder in request  */
    byte vi_drive_head; /* Drive & Head register in request  */
                            /* Byte 5 == 1
                                Byte 4 = Drive 1/0 == C/D,
                                bytes 0-3 == head */
    byte vi_status;     /* Status register see IDE_STB_XXXX above. Reading
                                this register sends an interrupt acknowledge
                                to the drive.  */
    byte vi_alt_status; /* Same as status register but does not clear
                                interrupt state. */
    byte vi_drive_addr; /* Bit 0 & 1 are a mask of which drive is selected
                                bits 2-5 are the head number in ones complement.
                                ~(BITS2-5) == head number */
    } IDE_CONTROLLER;

#define ide_mem_inbyte(X) ((*((volatile unsigned short KS_FAR *) (X))) >> 8 )
#define ide_mem_outbyte(X,Y) *((volatile unsigned short KS_FAR *) (X)) = (unsigned short)(Y << 8)


