/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS inc, 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* BSS Data declarations
*
*
*/
#ifdef FAT_SUPPORT

#include "mwpcdisk.h"
#if (defined(ERTFS_SA))
BOOLEAN resource_initialized;
#endif

/* BSS area used by the File System */
#define GLOBAL_INSTANCE

void bssdummy(void);

void bssdummy(void) {}

#if (defined(INCLUDE_ERTFS))
FINODE *inoroot;             /* Begining of inode pool */
DDRIVE  *mem_drives_structures;
BLKBUFF KS_FAR *mem_block_pool;
PC_FILE *mem_file_pool;
DROBJ   *mem_drobj_pool;
FINODE  *mem_finode_pool;
FINODE  *mem_finode_freelist;
DROBJ   *mem_drobj_freelist;

/* If it is cleaner to claim rtfs global data from the BSS instead of using
    malloc we declare place holders in the BSS for the various sections.
*/
DDRIVE  _mem_drives_structures[NDRIVES];
BLKBUFF  KS_FAR _mem_block_pool[NBLKBUFFS];
PC_FILE _mem_file_pool[NUSERFILES];
DROBJ   _mem_drobj_pool[NDROBJS];
FINODE  _mem_finode_pool[NFINODES];

/* Each mounted drive needs core to store either the whole FAT in core
    or to stor portions of it in core with swapping to disk.
    These declarations preallocate buffers in the BSS for this purpose.
    see the routiune pc_memory_fat_blocks_alloc() in this file for
    how these blocks are used.
*/

// Try to allign the buffers on dword boundaries for DMA operations
dword KS_FAR  ensure_fat_drives_dword_aligned;  // (word-align probably
                                                 //  sufficient)
BLOCK_ALLOC KS_FAR fat_drive_0[FAT_BUFFER_SIZE];
#if (NDRIVES>1)
BLOCK_ALLOC KS_FAR fat_drive_1[FAT_BUFFER_SIZE];
#endif
#if (NDRIVES>2)
BLOCK_ALLOC KS_FAR fat_drive_2[FAT_BUFFER_SIZE];
#endif
#if (NDRIVES>3)
BLOCK_ALLOC KS_FAR fat_drive_3[FAT_BUFFER_SIZE];
#endif
#if (NDRIVES>4)
BLOCK_ALLOC KS_FAR fat_drive_4[FAT_BUFFER_SIZE];
#endif
#if (NDRIVES>5)
#error Please add fat_drive_5
#endif

/* BSS area used by the IDE driver */
/* The control structure - without too much difficulty we could go to
    multiple controllers */
#if (USE_TRUE_IDE || USE_PCMCIA_ATA)
IDE_CONTROLLER controller_s[N_ATA_UNITS];
#endif
#endif  /* INCLUDE_ERTFS */

/* BSS area used by the pcmcia system */
BOOLEAN card_is_powered[2];
int card_device_type[2];

#if (defined(INCLUDE_ERTFS))
/* BSS area used by the block buffer pool system */
dword  useindex;
DDRIVE *scratch_pdrive;

#if (!defined(ERTFS_SA))
KS_RTIPSEM fs_drivesem[NDRIVES];
KS_RTIPSEM fs_iosem[NDRIVES];
KS_RTIPSEM fs_critsem;
#endif

#if (USE_FLOPPY)
#if (!defined(ERTFS_SA))
KS_RTIPSIG floppysig[N_FLOPPY_UNITS];
#endif
BOOLEAN change_checked[N_FLOPPY_UNITS];
byte shadow_dig_out;
word selected_floppy;
int fl_controller_open_count;
int shut_mo_off_in;
_FLOPPY floppy[2];

#if (USE_DMA)
#if !defined(PME)
unsigned char _dma_buffer[512];
DMAPTYPE dma_buffer;
#endif
#endif
#endif

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
#if (!defined(ERTFS_SA))
KS_RTIPSIG idesig[N_ATA_UNITS];
#endif
#endif

#endif  /* INCLUDE_ERTFS */

#if (USE_PCMCIA_ATA || USE_PCMCIA_SRAM || INCLUDE_PCMCIA)
/* Initialize this so that Microsoft will bring in this file at link time */
BOOLEAN pcmctrl_initted=FALSE;
#endif

#if (NORTELPPC)
BOOLEAN drive_write_disabled[2] = {FALSE, FALSE};
#endif /* NORTELPPC */

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
