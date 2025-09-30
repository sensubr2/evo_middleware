/*****************************************************************************
*Filename: PCCONF.H - RTFS tuning constants
*
*
* EBS - RTFS (Real Time File Manager)
*
* Copyright Peter Van Oudenaren, 1993
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*
* Description: 
*   This file contains tuning constants for configuring RTFS. 
*   It is included by pcdisk.h. 
*
****************************************************************************/

#ifndef __PCCONF__
#define __PCCONF__ 1

#if (defined(INCLUDE_ERTFS))

/* The following five constants when set to 0 selectively exclude portions
   of RTFS to save executable image size  */

/* Note: After we implemented VFAT we learned that Microsoft patented
   the Win95 VFS implementation. US PATENT # 5,758,352.
   Leaving VFAT set to zero will exclude potential patent infringment 
   problems.
   3-19-99
*/

#define VFAT              1  /* Set to 1 to support long filenames */
#define FAT32             1  /* Set to 1 to support 32 bit FATs */
#define RTFS_SHARE        0  /* Set to 0 to disable file share modes saves ~0.5 K */
#define RTFS_SUBDIRS      1  /* Set to 0 to disable subdir support saves 2.5 K */
#define RTFS_WRITE        1  /* Set to 0 to disable write support saves 5.5 K */


#if (VFAT)
typedef unsigned short int UNICODE;
#define FILENAMESIZE    256
#else
#define FILENAMESIZE      9
#endif

#define NUM_USERS         10  /* Maximum # of tasks that may use the file
                                system */

#define NBLKBUFFS        100  /* Number of blocks in the buffer pool. Uses 532
                                bytes per block. Impacts performance during
                                directory traversals Since disk Reads on
                                Sandisk is very fast we can keep this low
                                (must be at least 1) */

#define NUSERFILES       50  /* Maximum Number of open Files */

/* NEC, increase size of FAT in memory to 64K */
#define FAT_BUFFER_SIZE  64  /* Size of the internal FAT buffer in 512 byte
                                chunks (ie 12 = 12 * 512 bytes. We statically
                                allocate arrays based on this in pc_memry.c
                                Small values should be OK in the Sandisk
                                environment since IO is fast. Note that
                                reducing the Buffer size will increase the
                                amount of fat flushing. Must be at least 1. */

#if (VFAT)
#define EMAXPATH        260  /* Maximum path length. Change if you like */
#else
#define EMAXPATH        148  /* Maximum path length. Change if you like */
#endif

/* ***************************************************** */
/* Set to  1 to include CDFS                             */
/* ***************************************************** */
/* NEC. Should never be 1. We don't have a CD drive */
#define USE_CDFS 0

/* ***************************************************** */
/* DEVICES                                               */
/* ***************************************************** */

#define USE_FLOPPY              0  /* If 1 use the floppy interface */
#define USE_TRUE_IDE            1  /* If 1 use the trueide interface */
#define USE_IDE_MODE2			0 /* if 1 uses asynch mode 2 transfers */
#define USE_PCMCIA_ATA          0  /* If 1 use the pcmcia interface */
#define USE_PCMCIA_SRAM         0  /* If 1 use the pcmcia SRAM card interface */
                                   /* (see ramdisk.c) */
#define USE_RAMDISK             0  /* If 1 incude a ram disk */
#define USE_ROMDISK             0  /* If 1 incude a rom disk */

#define USE_HOSTDISK            0  /* If 1 include code in ramdisk.c
                                      that simulates a disk using the host
                                      file system */

/* Note: USE_HOSTDISK is provided to  support the MKROM tool. It is
   specific to DOS/WIN95/NT. It could be tweaked to other OS's
   Also we disable the following if using HOSTDISK with some tweaking we
   could get by without this next step.
*/
#if (USE_HOSTDISK)

#undef USE_CDFS
#undef USE_FLOPPY
#undef USE_TRUE_IDE
#undef USE_PCMCIA_ATA
#undef USE_PCMCIA_SRAM
#undef USE_RAMDISK

#define USE_CDFS                0
#define USE_FLOPPY              0  /* If 1 use the floppy interface */
#define USE_TRUE_IDE            1  /* If 1 use the trueide interface */
#define USE_PCMCIA_ATA          0  /* If 1 use the pcmcia interface */
#define USE_PCMCIA_SRAM         0  /* If 1 use the pcmcia SRAM card interface */
                                   /* (see ramdisk.c) */
#define USE_RAMDISK             1  /* If 1 incude a ram disk */
#endif

// NOTE: 8-10-99 PMNFS is not implemented yet
#define USE_PMNFS               0  /* If 1 incude code in ramdisk.c
                                      that simulates a disk using a 
                                      TCP connection to a server 
                                      running the PMNFS server */

/* If both host disk and poor man's nfs use the RAMDISK interface so 
   we must turn on ramdisk support (true ramdisk is not available 
   while the others are in use. (to be fixed for nfs)  */
#if (USE_PMNFS)
#undef USE_RAMDISK
#define USE_RAMDISK             0
#endif

#define USE_PCMCIA_INTERRUPTS   0  /* If 1 support management interrupts. #
                                      set to zero to get a system up fast
                                      set back to 1 to use mgmt interrupts */
#define USE_CONTIG_IO           0  /* if one use pcmcia contiguous io */
#define USE_IDE_INTERRUPTS      1  /* if one use ide interrupt. Else poll */
#define USE_IDE_MEMMODE         1  /* if one use memory mapped mode Else IO */
/* The IDE_USE_ATAPI switch has been removed from the ide driver. ATAPI not */
/* supported in Mode 2 on MSM */
#define IDE_USE_ATAPI           0  /* if one enable ATAPI support (for CD, LS-120, etc) */
/* The IDE_USE_MULTI switch has been removed from the ide driver. Multiple */
/* sector transfers not supported in Mode 2 on MSM */
#define IDE_USE_MULTI           0  /* if one enable multiblock reads and 
                                      writes (per interrupt) in IDE
                                      (note Sandisk set max xfer
                                      to 1 anyway so there is no gain) */
/* The IDE_USE_ONLY_LBA switch should always be set for MSM */
#define IDE_USE_ONLY_LBA        1  /* if one use only LBA, NO HCN */
#define IDE_USE_SET_FEATURES    0  /* if one use the Sandisk proprietary 
                                      set performance/features call */
/* NEC: Set this to 2 so we can pretetnd we have a partition */
#define IDE_DRIVESPERCONTROLLER 2  /* Number of drives per controller */


/* ***************************************************** */
/* DEVICES -- NUMBER OF UNITS                            */
/* ***************************************************** */

#define N_FLOPPY_UNITS        2  /* If USE_FLOPPY is 1 this is the number of units */
#define N_TRUE_IDE_ATA_UNITS  2
#define N_PCMCIA_ATA_UNITS    1
#define N_PCMCIA_SRAM_UNITS   1
#define N_RAMDISK_UNITS       1
#define N_ROMDISK_UNITS       1  /* must be 1 */

/* Related Settings */

#define NUM_RAMDISK_PAGES    16  /* 16*2 512-byte blocks is a 16K ram disk */
#define RAMDISK_PAGE_SIZE     2

/* Adjust Values. If device type not enabled, set number of units to 0. */

#if (!USE_FLOPPY)
#undef  N_FLOPPY_UNITS
#define N_FLOPPY_UNITS 0
#endif

#if (!USE_TRUE_IDE)
#undef  N_TRUE_IDE_ATA_UNITS
#define N_TRUE_IDE_ATA_UNITS 0
#endif

#if (!USE_PCMCIA_ATA)
#undef  N_PCMCIA_ATA_UNITS
#define N_PCMCIA_ATA_UNITS 0
#endif

#if (!USE_PCMCIA_SRAM)
#undef  N_PCMCIA_SRAM_UNITS
#define N_PCMCIA_SRAM_UNITS 0
#endif

#if (!USE_RAMDISK)
#undef  N_RAMDISK_UNITS
#define N_RAMDISK_UNITS 0
#endif

#if (!USE_ROMDISK)
#undef  N_ROMDISK_UNITS
#define N_ROMDISK_UNITS 0
#endif


/* ***************************************************** */
/* PREERASE                                              */
/* ***************************************************** */
#define PREERASE_ON_DELETE    0  /* If 1. pre-erase when files are deleted */
#define PREERASE_ON_ALLOC     0  /* If 1. pre-erase when files are extended
                                    with alloc_contiguous_clusters and 
                                    the pre-erase option is selected */
#define PREERASE_ON_FORMAT    0  /* If 1. pre-erase when volume is formatted */
#define USE_PREERASE_SECTORS  (PREERASE_ON_DELETE|PREERASE_ON_ALLOC|PREERASE_ON_FORMAT)


/* ***************************************************** */
/* DERIVED CONSTANTS                                     */
/* ***************************************************** */

#define N_ATA_UNITS  (N_TRUE_IDE_ATA_UNITS + N_PCMCIA_ATA_UNITS)

/* Order in which driver letters are assigned */
#define FIRST_FLOPPY_UNIT        0  /* First logical unit # (0 == A: etc) */
#define FIRST_TRUE_IDE_ATA_UNIT  (FIRST_FLOPPY_UNIT + N_FLOPPY_UNITS)
/* First CDROM unit if CDFS is included. 
Note:  This must be greater than or equal to FIRST_TRUE_IDE_ATA_UNIT and
less than or equal to (FIRST_TRUE_IDE_ATA_UNIT + N_TRUE_IDE_ATA_UNITS).
*/
#define FIRST_CDROM_UNIT         (FIRST_TRUE_IDE_ATA_UNIT+1)
#define FIRST_PCMCIA_ATA_UNIT    (FIRST_TRUE_IDE_ATA_UNIT + N_TRUE_IDE_ATA_UNITS)
#define FIRST_PCMCIA_SRAM_UNIT   (FIRST_PCMCIA_ATA_UNIT + N_PCMCIA_ATA_UNITS)
#define FIRST_RAMDISK_UNIT       (FIRST_PCMCIA_SRAM_UNIT + N_PCMCIA_SRAM_UNITS)
#define FIRST_ROMDISK_UNIT       (FIRST_RAMDISK_UNIT + N_RAMDISK_UNITS)

/* Number of drives to support A:,B:,C: .... */
#define NDRIVES    (N_FLOPPY_UNITS + N_TRUE_IDE_ATA_UNITS + N_PCMCIA_ATA_UNITS + N_PCMCIA_SRAM_UNITS + N_RAMDISK_UNITS + N_ROMDISK_UNITS)

#if (!NDRIVES)
#error No drives enabled in PCCONF.H (e.g. USE_FLOPPY, etc)
#endif

/* Directory Object Needs. Conservative guess is One CWD per user per drive +
   One per file + one per User for directory traversal */
/* This is calculated... do not change */
#define NFINODES   (32 + NUM_USERS*NDRIVES + NUM_USERS + NUSERFILES)
#define NDROBJS    (32 + NUM_USERS*NDRIVES + NUM_USERS + NUSERFILES)

/* Must be in contigous mode for memory mapped mode */
#if (USE_IDE_MEMMODE)
#undef  USE_CONTIG_IO
#define USE_CONTIG_IO         1  /* if one use pcmcia contiguous io */
#endif

#define FLIPIT 0


/* ***************************************************** */
/* CONFIGURE DRIVES (INTERRUPT, IO ADDRESS etc)          */
/* ***************************************************** */

#if (USE_TRUE_IDE)
/* If USE_TRUE_IDE is turned on we assume that the First controller is at
   The normal primary address and the second is at the normal secondary 
   controller address. If PCMCIA is enabled we will access the pcmcia 
   card at the secondary address. 
*/

/* Good for native IDE controller */
#define ATA_PRIMARY_IO_ADDRESS   0x1f0
#define ATA_SECONDARY_IO_ADDRESS 0x170

#if (USE_IDE_INTERRUPTS)
#define ATA_PRIMARY_INTERRUPT    14
#define ATA_SECONDARY_INTERRUPT  15 
#else
#define ATA_PRIMARY_INTERRUPT    -1
#define ATA_SECONDARY_INTERRUPT  -1 
#endif

/* ***************************************************** */
/* NOT IDE                                               */
#else  /* USE_TRUEIDE */
/* If USE_TRUE_IDE is turned off we assume that the First controller we manage
   is at the secondary address. This allows us to access pcmcia devices
   on a pc without getting IO conflicts with the primary controller 
*/

/* Good for pcmcia demo environment */
#if (!USE_CONTIG_IO)
   #define ATA_PRIMARY_IO_ADDRESS   0x170

#if (NORTELTREECOPY)
   /* In this mode we are sharing the primary address for both cards and 
      using the pcmcia controller to swap the mapping */
   #define ATA_SECONDARY_IO_ADDRESS 0x170
#else
   #define ATA_SECONDARY_IO_ADDRESS 0x1f0
#endif
#if (USE_IDE_INTERRUPTS)
#if (JMRTX3904)
   #define ATA_PRIMARY_INTERRUPT     JMRTX3904_ISA_ATA_PRIMARY_IRQ
#else
   #define ATA_PRIMARY_INTERRUPT    15 
#endif
   #define ATA_SECONDARY_INTERRUPT  14 
#else
   #define ATA_PRIMARY_INTERRUPT    -1
   #define ATA_SECONDARY_INTERRUPT  -1 
#endif

#else
   /* Contigous io region */
   /* Good for pcmcia demo environment when primary & secondary are in use */
   #define ATA_PRIMARY_IO_ADDRESS   0x330
   #define ATA_SECONDARY_IO_ADDRESS 0x350
#if (USE_IDE_INTERRUPTS)
   #define ATA_PRIMARY_INTERRUPT    15 
   #define ATA_SECONDARY_INTERRUPT  14 
#else
   #define ATA_PRIMARY_INTERRUPT    -1
   #define ATA_SECONDARY_INTERRUPT  -1 
#endif
#endif

#endif  /* USE TRUE_IDE */

#if (!USE_CONTIG_IO)
/* Configuration option register values for PCMCIA */
#define ATA_PRIMARY_CFGOPT    0x43 /* Use secondary address */
#if (NORTELTREECOPY)
   /* In this mode we are sharing the primary address for both cards and 
      using the pcmcia controller to swap the mapping */
#define ATA_SECONDARY_CFGOPT  0x43 /* Use primary address */
#else
#define ATA_SECONDARY_CFGOPT  0x42 /* Use primary address */
#endif
#else
#define ATA_PRIMARY_CFGOPT    0x41
#define ATA_SECONDARY_CFGOPT  0x41
#endif

#endif  /* INCLUDE_ERTFS */


/* ***************************************************** */
/* PCMCIA                                                */
/* ***************************************************** */

/* Addresses particular to this implementation */
#if (JMRTX3904)
/* Address of the PCMCIA controller in JMRTX3904 memory mapped space */
#define ADDR_INDEX  0xB10003E0   /* PD67XX Index register in io space. */
#define ADDR_DATA   0xB10003E1   /* PD67XX Data register in io space. */
#else
#define ADDR_INDEX       0x3E0   /* PD67XX Index register in io space. */
#define ADDR_DATA        0x3E1   /* PD67XX Data register in io space. */
#endif
#define PCMCIA_CIS_SPACE   0x0L  /* Address of CIS in PCMCIA cards */
#define CIS_WINDOW           4   /* memory window we use for the CIS */
#define _8BIT_WINDOW         3   /* memory window we use for 8 bit accesses in memory mapped mode */
#define _16BIT_WINDOW        2   /* memory window we use for 8 bit accesses in memory mapped mode */
#define IO_WINDOW_0          0   /* Io windows we use */
#define IO_WINDOW_1          1


/* Constants used by pcmctrl.c */

/* WINDOW_0 - Used to access the CIS of slot 0 */

#define ISA_MEM_WINDOW_0   0xC8000L     /* ISA 24 bit physical address */ 
#if (FLAT_ADDRESSING || IS_BCC_PM || IS_MS_PM || IS_WC_PM || IS_HC_PM)
#define ISA_MEM_ADDRESS_0  0xC8000L     /* ISA 24 bit physical address */ 
#elif (JMRTX3904)
#define ISA_MEM_ADDRESS_0  0xB00C8000L  /* ISA 24 bit physical address */ 
#else
#define ISA_MEM_ADDRESS_0  0xC8000000L  /* ISA 24 bit physical address */
#endif


/* WINDOW_1 - Used for 8 bit access to the card in slot 0 if in
              memory mapped mode */

#define ISA_MEM_WINDOW_1   0xCC000L     /* ISA 24 bit physical address */ 
#if (FLAT_ADDRESSING || IS_BCC_PM || IS_MS_PM || IS_WC_PM || IS_HC_PM)
#define ISA_MEM_ADDRESS_1  0xCC000L     /* ISA 24 bit physical address */ 
#elif (JMRTX3904)
#define ISA_MEM_ADDRESS_1  0xB00CC000L  /* ISA 24 bit physical address */ 
#else
#define ISA_MEM_ADDRESS_1  0xCC000000L  /* ISA 24 bit physical address */
#endif


/* WINDOW_2 - Used for 16 bit access to the card in slot 0 if in
              memory mapped mode */

/* Note: The memory address is offset 0x400 bytes. We do this so we can see
   the data register at 0x400. The card is desgigned to let us post increment 
   in this region and see the data register each time. This allows us to 
   use the 8086 rep movsw intruction */

#define ISA_MEM_WINDOW_2   0xD0000L     /* ISA 24 bit physical address */ 
#if (FLAT_ADDRESSING || IS_BCC_PM || IS_MS_PM || IS_WC_PM || IS_HC_PM)
#define ISA_MEM_ADDRESS_2  0xD0400L     /* ISA 24 bit physical address */ 
#elif (JMRTX3904)
#define ISA_MEM_ADDRESS_2  0xB00D0400L  /* ISA 24 bit physical address */ 
#else
#define ISA_MEM_ADDRESS_2  0xD0000400L  /* ISA 24 bit physical address */
#endif


/* WINDOW_3 - Used to access the CIS of slot 1 */

#define ISA_MEM_WINDOW_3   0xD4000L     /* ISA 24 bit physical address */ 
#if (FLAT_ADDRESSING || IS_BCC_PM || IS_MS_PM || IS_WC_PM || IS_HC_PM)
#define ISA_MEM_ADDRESS_3  0xD4000L     /* ISA 24 bit physical address */ 
#elif (JMRTX3904)
#define ISA_MEM_ADDRESS_3  0xB00D4000L  /* ISA 24 bit physical address */ 
#else
#define ISA_MEM_ADDRESS_3  0xD4000000L  /* ISA 24 bit physical address */
#endif


/* WINDOW_4 - Used for 8 bit access to the card in slot 1 if in
              memory mapped mode */

#define ISA_MEM_WINDOW_4   0xD8000L     /* ISA 24 bit physical address */ 
#if (FLAT_ADDRESSING || IS_BCC_PM || IS_MS_PM || IS_WC_PM || IS_HC_PM)
#define ISA_MEM_ADDRESS_4  0xD8000L     /* ISA 24 bit physical address */ 
#elif (JMRTX3904)
#define ISA_MEM_ADDRESS_4  0xB00D8000L  /* ISA 24 bit physical address */ 
#else
#define ISA_MEM_ADDRESS_4  0xD8000000L  /* ISA 24 bit physical address */
#endif


/* WINDOW_5 - Used for 16 bit access to the card in slot 1 if in
              memory mapped mode */

/* Note: The memory address is offset 0x400 bytes. We do this so we can see
   the data register at 0x400. The card is desgigned to let us post increment 
   in this region and see the data register each time. This allows us to 
   use the 8086 rep movsw intruction */

#define ISA_MEM_WINDOW_5   0xDC000L     /* ISA 24 bit physical address */ 
#if (FLAT_ADDRESSING || IS_BCC_PM || IS_MS_PM || IS_WC_PM || IS_HC_PM)
#define ISA_MEM_ADDRESS_5  0xDC400L     /* ISA 24 bit physical address */ 
#elif (JMRTX3904)
#define ISA_MEM_ADDRESS_5  0xB00DC400L  /* ISA 24 bit physical address */ 
#else
#define ISA_MEM_ADDRESS_5  0xDC000400L  /* ISA 24 bit physical address */
#endif


#define MGMT_INTERRUPT 10

#define NSOCKET 1


#if (NORTELPPC)

/* In the Nortel environment Undefine values from above and redefine the
   for the Nortel Power PC environent */
#undef MGMT_INTERRUPT
#undef ATA_PRIMARY_IO_ADDRESS
#undef ATA_SECONDARY_IO_ADDRESS
#undef ATA_PRIMARY_INTERRUPT
#undef ATA_SECONDARY_INTERRUPT

/* Mgmt int. must agree with code in nortel.c */
#define MGMT_INTERRUPT           5

/* Slot interrupts these initialize the array ata_interrupts[2]
   in pcconst.c NOTE: These are used to program the pcmcia
   controller. The interrupt hooking is done in nortel.c
   and must agree with these values */

/* Slot 1 int. must agree with code in nortel.c */
#define ATA_PRIMARY_INTERRUPT    3
/* Slot 2 int. must agree with code in nortel.c */
#define ATA_SECONDARY_INTERRUPT  4

/* These are the configuration option register values we will use 
   for slots one and zero respectively. Note: Primary and Secondary
   are misnomers. Primary means slot 0 Secondary means slot 1 */
#undef  ATA_PRIMARY_CFGOPT
#undef  ATA_SECONDARY_CFGOPT
#define ATA_PRIMARY_CFGOPT         0x43
#define ATA_SECONDARY_CFGOPT       0x43

/* These are the offsets into the IO window for the slots configured
   with the preceeding CFGOPT values 
   See the routine nortel_register_file_address() in nortel.c
*/
#define ATA_SOCKET0_IO_OFFSET     0x170
#define ATA_SOCKET1_IO_OFFSET     0x170


/* IO addresses for slot 0 and slot 1. These are passed in to 
   the IO mapping registers in pcmctrl.c through  the array 
   ata_io_addresses[2] which is in pcconst.c  */

#define ATA_PRIMARY_IO_ADDRESS   0x1000
#define ATA_SECONDARY_IO_ADDRESS 0x2000

#undef ATA_IO_WINDOW_SIZE
/* IO window size used to access the ATA registers. Only 16 are needed */
#define ATA_IO_WINDOW_SIZE        0x800

#undef  NSOCKET
#define NSOCKET 2
                           
#endif  /* NORTELPPC */


#if (!defined(INCLUDE_ERTFS))
/* ***************************************************** */
/* DEFINES USED WHEN ERTFS IS TURNED OFF                 */
/* ***************************************************** */
#define USE_FLOPPY 0 /* DO NOT CHANGE */
#endif


#endif  /* __PCCONF__ */

