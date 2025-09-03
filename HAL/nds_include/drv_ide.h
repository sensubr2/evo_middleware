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

#include "timeout.h"

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)

    /* Don't allow more then 128 blocks (64K) for fear of a segment wrap. */
#define MAX_BLOCKS  128


/* Function prototypes */

/* Error codes. One  will be in c_s.error_code if an ide function fails. */
#define IDE_ERC_DIAG        1   /* Drive diagnostic failed in initialize */
#define IDE_ERC_ARGS        2   /* User supplied invalid arguments */
#define IDE_ERC_BUS         3   /* DRQ should be asserted but it isn't
                                    or driver and controller are out of phase*/
#define IDE_ERC_TIMEOUT     4   /* Timeout during some operation */
#define IDE_ERC_STATUS      5   /* Controller reported an error look in the error register */ 
#define IDE_ERC_BAD_CMD     6   /* Drive does't support command */  

/* Register file address offsets */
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

#include "portide.h"

typedef IDE_CONTROLLER * PIDE_CONTROLLER;


#define READING 1
#define WRITING 2
#define ERASING 3



#if (USE_IDE_MEMMODE)
#define ide_inbyte(X)		ide_mem_inbyte(X)
#define ide_outbyte(X,Y)	ide_mem_outbyte(X,Y)
#else
#define ide_inbyte(X)		((byte) INBYTE((IOADDRESS) (X) ))
#define ide_outbyte(X,Y)	OUTBYTE((IOADDRESS) (X), (byte)(Y))
#endif


/* Function prototypes */
BOOLEAN ide_drive_open(int driveno);
BOOLEAN ide_open(int driveno);
BOOLEAN IdePartitionInit(int driveno);
/* szak
BOOLEAN IdePartitionInit(
						   int					driveno,			
						   XTV_PARTITION_INFO*	partitionInfo,		
						   void*				buf					
						   );
*/
BOOLEAN ide_close(int driveno);
BOOLEAN ide_io(int driveno, dword sector, void *buffer, word count, int op, BOOLEAN raw);
BOOLEAN ide_erase(int driveno, dword sector, word count, BOOLEAN raw);
void ide_interrupt(int controller_no);
BOOLEAN ide_controller_open(int driveno);
BOOLEAN ide_command_identify(PIDE_CONTROLLER pc, PFBYTE address, int phys_drive);
BOOLEAN ide_wait_ready(PIDE_CONTROLLER pc,int ticks);
BOOLEAN ide_wait_not_busy(PIDE_CONTROLLER pc,int ticks);
BOOLEAN ide_wait_drq(PIDE_CONTROLLER pc, int ticks);
BOOLEAN ide_read_serial(int drive_no, char *pserialno);
dword ide_regs_to_block(PIDE_CONTROLLER pc, int phys_drive);
/* int drno_to_controller_no(int driveno); */
PIDE_CONTROLLER drno_to_controller(int driveno);
int drno_to_phys(int driveno);

BOOLEAN atapi_command(byte command, PIDE_CONTROLLER pc, int phys_drive, dword blockno, word nblocks);

#endif /* #if (USE_PCMCIA_ATA || USE_TRUE_IDE) */


