/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS inc., 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
 Portable IDE Device driver.
*
*
*/

#ifdef FAT_SUPPORT

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)

    /* Don't allow more then 128 blocks (64K) for fear of a segment wrap. */
#define MAX_BLOCKS  128


/* Function prototypes */
 /* Timeout values - These indicate how long we will wait until deciding
    that an operation has failed. Set these high if you are not worried about
    bus latches. Values are in ticks */
#define TIMEOUT_RDWR  (4*ks_ticks_p_sec())      /*  4 second for a multiblock read or write
                                                    transfer to take. This is from start to finish.
                                                    We can't diddle the timer on each interrupt of
                                                    a multiblock transfer */
#define TIMEOUT_DIAG    (12*ks_ticks_p_sec())   /* 12 seconds maximum to complete diagnostics */
#define TIMEOUT_RESET   (12*ks_ticks_p_sec())   /* 2 seconds maximum to complete reset */
#define TIMEOUT_TYPICAL (12*ks_ticks_p_sec())   /* Max ticks for other commands not listed*/
#define TIMEOUT_FORMAT  (3*60*ks_ticks_p_sec()) /* three minute timeout on format */


/* Error codes. One  will be in c_s.error_code if an ide function fails. */
#define IDE_ERC_DIAG        1   /* Drive diagnostic failed in initialize */
#define IDE_ERC_ARGS        2   /* User supplied invalid arguments */
#define IDE_ERC_BUS         3   /* DRQ should be asserted but it isn't
                                    or driver and controller are out of phase*/
#define IDE_ERC_TIMEOUT     4   /* Timeout during some operation */
#define IDE_ERC_STATUS      5   /* Controller reported an error look in the error register */ 
#define IDE_ERC_BAD_CMD     6   /* Drive does't support command */                                  

/* Register file address offsets */
/* offsets for read ops and for write ops (where write==read) */
#define IDE_OFF_DATA                0
#define IDE_OFF_ERROR               1
#define IDE_OFF_FEATURE             1
#define IDE_OFF_SECTOR_COUNT        2
#define IDE_OFF_SECTOR_NUMBER       3
#define IDE_OFF_CYL_LOW             4
#define IDE_OFF_CYL_HIGH            5
#define IDE_OFF_DRIVE_HEAD          6
#define IDE_OFF_STATUS              7
#if (USE_CONTIG_IO)
#define IDE_OFF_ALT_STATUS          0xe
#define IDE_OFF_DRIVE_ADDRESS       0xf
#else
#define IDE_OFF_ALT_STATUS          0x206
#define IDE_OFF_DRIVE_ADDRESS       0x207
#endif
/* offsets for write ops when register usage differs from read. */
#define IDE_OFF_PRECOMP     IDE_OFF_ERROR
#define IDE_OFF_DIG_OUTPUT  IDE_OFF_ALT_STATUS
#define IDE_OFF_COMMAND     IDE_OFF_STATUS

/* Commands: These are placed in the command register to start an operation.
            The values put into the other registers are context dependent */

#define IDE_LONG_MASK                   0x02    /* Mask in to read/write ECC on 
                                                CMD_IDE_READS, CMD_IDE_WRITES */
#define IDE_RETRY_MASK                  0x01    /* Mask in to enable drive retries 
                                                CMD_IDE_READS, CMD_IDE_WRITES 
                                                CMD_IDE_READV */
#define IDE_CMD_READS                   0x20    /* Read sector(s) */
#define IDE_CMD_WRITES                  0x30    /* Write sector(s) */
#define IDE_CMD_WRITES_NE               0x38    /* Write sector(s) No pre-erase */
#define IDE_CMD_ERASES                  0xC0    /* Erase sector(s) */
#define IDE_CMD_DIAG                    0x90    /* Initiate drive diagnostics */
#define IDE_CMD_INITP                   0x91    /* Initialize drive parameters */
#define IDE_CMD_READM                   0xC4    /* Read multiple sectors/interrupt */
#define IDE_CMD_WRITEM                  0xC5    /* Write multiple sectors/interrupt */
#define IDE_CMD_WRITEM_NE               0xCD    /* Write multiple No pre-erase */
#define IDE_CMD_SETM                    0xC6    /* Set multiple mode */
#define IDE_CMD_IDENT                   0xEC    /* Return drive parameters */
#define IDE_CMD_SETF                    0xEF    /* Set Features */
#define IDE_CMD_GET_MEDIA_STATUS        0xDA    /* GET THE MEDIA STATUS */
#define IDE_CMD_SOFT_RESET              0x08    /* Soft Reset */

#define ATAPI_CMD_IDENT                 0xA1            /* Return drive parameters */
#define ATAPI_CMD_PKT                   0xA0            /* ATAPI Packet command */
#define ATAPI_CMD_GETMS                 0xDA            /* ATAPI GET MEDIA STATUS */ 
#define ATAPI_CMD_SERVICE               0xA2            /* ATAPI SERVICE */             /* CDROM Jerry */

#define ATAPI_PKT_CMD_READ              0x28    /* ATAPI PACKET READ COMMAND */
#define ATAPI_PKT_CMD_WRITE             0x2A    /* ATAPI PACKET WRITE COMMAND */
#define ATAPI_PKT_CMD_MODE_SENSE        0x5A    /* ATAPI MODE SENSE */          
#define ATAPI_PKT_CMD_TEST_UNIT_READY   0x00    /* ATAPI TEST UNIT READY */
#define ATAPI_PKT_CMD_FORMAT_UNIT       0x04    /* ATAPI FORMAT UNIT */
#define ATAPI_PKT_CMD_OLD_FORMAT_UNIT   0x24    /* ATAPI FORMAT UNIT */
#define ATAPI_PKT_CMD_REQUEST_SENSE     0x03    /* ATAPI CDROM Jerry */
#define ATAPI_PKT_CMD_START_STOP_UNIT   0x1B    /* Start Stop eject */


#define IDE_FEATURE_SETPERF             0x9A     /* Set Perfomance Option */
#define IDE_FEATURE_SETPERF_VALUE       0xff     /* Default. Max performance (current) */



/*                          ============                                */

/* Error bits: These bits are returned in the error register. They are valid
                only if the error bit in the status register is set. */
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
/*                          ============                                */

/* Status bits: These bits are returned in the status register. If the 
                busy bit is set no other bits are busy              */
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
#define IDE_IRR_IO          0x02
#define IDE_IRR_CoD         0x01                                                

/* Digital output register: Bitwise command latch */
#define IDE_OUT_IEN         0x02            /* Enable AT bus's IRQ14 line */
#define IDE_OUT_RESET       0x04            /* Hold high for 10 uSecs to
                                                reset drives */ 
                                                
#define HIMAWARI_FLEXIBLE_DISK_PAGE_CODE    0x05

typedef struct transfer_length
    {
    byte    msb;
    byte    lsb;
    }   TRANSFER_LENGTH;
                                                
typedef struct  himawari_flexible_disk_page
    {
    byte    page_code;                      /* should be x000 0101 */
    byte    page_length;                    /* should be 0001 1110 */
    byte    transfer_rate_msb;
    byte    transfer_rate_lsb;
    byte    number_of_heads;
    byte    sectors_per_track;
    byte    bytes_per_cylinder_msb;
    byte    bytes_per_cylinder_lsb;
    byte    number_of_cylinders_msb;
    byte    number_of_cylinders_lsb;
    byte    reserved1[10];
    byte    motor_off_delay;
    byte    swp_swpp;
    byte    reserved2[6];
    byte    medium_rotation_rate_msb;
    byte    medium_rotation_rate_lsb;
    byte    reserved3[2];
    } HIMAWARI_FLEXIBLE_DISK_PAGE;
    
typedef struct  Himawari_defect_list_header
    {
    byte    reserved;
    byte    control_byte;
    byte    length_msb;
    byte    length_lsb;
    }   HIMAWARI_DEFECT_LIST_HEADER;
    
typedef struct  Himawari_formattable_capacity_descriptor
    {
    byte    number_of_blocks[4];                            /*Big Endian format*/
    byte    reserved;
    byte    block_length[3];                                /*Big Endian format*/
    }   HIMAWARI_FORMATTABLE_CAPACITY_DESCRIPTOR;       
    
typedef struct  Himawari_format_descriptor
    {
    HIMAWARI_DEFECT_LIST_HEADER                 dlheader;
    HIMAWARI_FORMATTABLE_CAPACITY_DESCRIPTOR    capacity_descriptor;
    }   HIMAWARI_FORMAT_DESCRIPTOR;
    
typedef struct  atapi_mode_sense_packet_desc
    {
    byte            op_code;
    byte            lun;
    byte            pc_code_page;
    byte            reserved1;
    byte            reserved2;
    byte            reserved3;
    byte            reserved4;
    TRANSFER_LENGTH transfer_length;                        /*Big Endian format*/
    byte            reserved5;
    byte            reserved6;
    byte            reserved7;
    }   ATAPI_MODE_SENSE_PACKET_DESC;                                               
                                                
typedef struct  atapi_format_unit_packet_desc
    {
    byte            op_code;
    byte            defect_list_format;
    byte            track_number;
    byte            interleave[2];
    byte            reserved[7];
    }   ATAPI_FORMAT_UNIT_PACKET_DESC;                                              

typedef struct  atapi_start_stop_packet_desc
    {
    byte            op_code;
    byte            lun;
    byte            reserved1;
    byte            reserved2;
    byte            eject;              /* Bit 1 is eject, 0 is start */
    byte            reserved[7];
    }   ATAPI_START_STOP_UNIT_PACKET_DESC;                                              
                                                    
typedef struct  atapi_old_format_unit_packet_desc
    {
    byte            op_code;
    byte            reserved1;
    byte            medium;
    byte            reserved2[3];
    byte            control_byte;
    byte            track_number;
    byte            reserved3[4];
    }   ATAPI_OLD_FORMAT_UNIT_PACKET_DESC;                                              
                                                
typedef struct  atapi_packet_desc
    {
    byte            op_code;
    byte            lun;
    dword           lba;
    byte            reserved1;
    TRANSFER_LENGTH transfer_length;                        /*Big Endian format*/
    byte            reserved2;
    byte            reserved3;
    byte            reserved4;
    }   ATAPI_PACKET_DESC;
    
typedef union   {
                ATAPI_PACKET_DESC                   generic;
                ATAPI_MODE_SENSE_PACKET_DESC        mode_sense;
                ATAPI_FORMAT_UNIT_PACKET_DESC       format;
                ATAPI_OLD_FORMAT_UNIT_PACKET_DESC   old_format;
                ATAPI_START_STOP_UNIT_PACKET_DESC start_stop;                                               
                }   ATAPI_PACKET;
    

/* ide_control structure - We use this abstraction to manage the IDE 
    driver. 
        Structure contents:
            .  drive description. logical drive structure (heads/secptrak/secpcyl)
            .  virtual registers: These aren't (can't be) mapped onto the
            the controller but we use virtual representation on the
            register file to drive the system.
            .  virtual output register file (to drive) - We load the registers
            and then ask lower level code to send the command block to the 
            controller.
            .  virtual input register file (from drive) - We offload the register
            file from the drive into these fields after a command complete.
            Note: We only offload the whole register file in certain cases.
                    The status register is always offloaded. 
*/

/* The control structure contains one of these per drive [2]. We set this
    up at init time after issueing SET_PARAMS. The values are used to convert
    block number to track:head:sector */
typedef struct ide_drive_desc
    {
    word                open_count;                 /*CDROM Support Jerry */
    byte                num_heads;
    byte                sec_p_track;
    word                sec_p_cyl;
    word                num_cylinders;
    byte                max_multiple;
    BOOLEAN                 supports_lba;
    dword               total_lba;
    BOOLEAN                 enable_mapping;
    BOOLEAN                 media_changed;
    dword               volume_start;
    dword               volume_end;
    byte                protocol;
    ATAPI_PACKET        atapi_packet;
    word                atapi_packet_size;
    byte                media_descriptor;
    byte                medium_type_code;
    byte                allocation_unit;
    byte                CMD_DRQ_type;               /*CDROM Alan */
    }   IDE_DRIVE_DESC;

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

typedef IDE_CONTROLLER * PIDE_CONTROLLER;


#define READING 1
#define WRITING 2
#define ERASING 3



#if (USE_IDE_MEMMODE)
#define ide_inbyte(X) *((byte KS_FAR *) (X))
#define ide_outbyte(X,Y) *((byte KS_FAR *) (X)) = (byte)(Y)
#else
#define ide_inbyte(X) ((byte) INBYTE((IOADDRESS) (X) ))
#define ide_outbyte(X,Y) OUTBYTE((IOADDRESS) (X), (byte)(Y))
#endif

#define ide_rd_status(X) ide_inbyte((X)->register_file_address + IDE_OFF_STATUS)
#define ide_rd_sector_count(X)   ide_inbyte((X)->register_file_address + IDE_OFF_SECTOR_COUNT)
#define ide_rd_alt_status(X)   ide_inbyte((X)->register_file_address + IDE_OFF_ALT_STATUS)
#define ide_rd_error(X)   ide_inbyte((X)->register_file_address + IDE_OFF_ERROR)
#define ide_rd_sector_number(X)   ide_inbyte((X)->register_file_address + IDE_OFF_SECTOR_NUMBER)
#define ide_rd_cyl_low(X)   ide_inbyte((X)->register_file_address + IDE_OFF_CYL_LOW)
#define ide_rd_cyl_high(X)   ide_inbyte((X)->register_file_address + IDE_OFF_CYL_HIGH)
#define ide_rd_drive_head(X)   ide_inbyte((X)->register_file_address + IDE_OFF_DRIVE_HEAD)
#define ide_rd_drive_address(X)   ide_inbyte((X)->register_file_address + IDE_OFF_DRIVE_ADDRESS)
#define ide_wr_dig_out(X, Y)   ide_outbyte((X)->register_file_address + IDE_OFF_DIG_OUTPUT, Y)
#define ide_wr_sector_count(X, Y)   ide_outbyte((X)->register_file_address + IDE_OFF_SECTOR_COUNT, Y)
#define ide_wr_sector_number(X, Y)   ide_outbyte((X)->register_file_address + IDE_OFF_SECTOR_NUMBER, Y)
#define ide_wr_cyl_low(X, Y)   ide_outbyte((X)->register_file_address + IDE_OFF_CYL_LOW, Y)
#define ide_wr_cyl_high(X, Y)   ide_outbyte((X)->register_file_address + IDE_OFF_CYL_HIGH, Y)
#define ide_wr_drive_head(X, Y)   ide_outbyte((X)->register_file_address + IDE_OFF_DRIVE_HEAD, Y)
#define ide_wr_command(X, Y)   ide_outbyte((X)->register_file_address + IDE_OFF_COMMAND, Y)
#define ide_wr_feature(X, Y)   ide_outbyte((X)->register_file_address + IDE_OFF_FEATURE, Y)

/* Function prototypes */
BOOLEAN ide_drive_open(int driveno);
BOOLEAN ide_open(int driveno);
BOOLEAN ide_partition_init(int driveno);
BOOLEAN ide_close(int driveno);
BOOLEAN ide_io(int driveno, dword sector, void *buffer, word count, int op, BOOLEAN raw);
BOOLEAN ide_erase(int driveno, dword sector, word count, BOOLEAN raw);
void ide_interrupt(int controller_no);
BOOLEAN ide_controller_open(int driveno);
BOOLEAN ide_command_identify(PIDE_CONTROLLER pc, PFBYTE address, int phys_drive);
void ide_interrupt(int controller_no);
BOOLEAN ide_wait_ready(PIDE_CONTROLLER pc,int ticks);
BOOLEAN ide_wait_not_busy(PIDE_CONTROLLER pc,int ticks);
BOOLEAN ide_wait_drq(PIDE_CONTROLLER pc, int ticks);
BOOLEAN ide_read_serial(int drive_no, char *pserialno);
dword ide_regs_to_block(PIDE_CONTROLLER pc, int phys_drive);
int drno_to_controller_no(int driveno);
PIDE_CONTROLLER drno_to_controller(int driveno);
int drno_to_phys(int driveno);

BOOLEAN atapi_command(byte command, PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks);

BOOLEAN ide_eject_media(int driveno);
BOOLEAN ide_chk_media_change(int driveno);
#endif /* #if (USE_PCMCIA_ATA || USE_TRUE_IDE) */

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/

