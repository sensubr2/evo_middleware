/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose:
  ===========================================================================
  1. Root directory will be backed up by file ROOT_DIR_CPY_NAME
  2. It's first cluster number will be saved in 2 additional sectors (for the case root 
      cannot be accessed).
  3. File interface is used only for allocation (po_extend_file).
	IO is done using a duplication table.
  4. Only MAX_ROOT_SIZE root clusters are backed.	

  For interface and use see root_dir_cpy.h 
\*****************************************************************************/
#ifndef _ROOT_DIR_CPY_PRIVATE_H_
#define _ROOT_DIR_CPY_PRIVATE_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvfs_config.h"	/* for account of possible platform dependent XTVFS_RF definition */ 
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Roll Forward number. Should be less then 10 */
/* (See ReleaseNotes for how to break this limitation if needed) */
#ifndef XTVFS_RF
#define XTVFS_RF 0
#endif

#if XTVFS_RF > 9
error: XTVFS_RF should be less then 10
#endif
#define ROOT_DIR_CPY_NAME_BASE "A:\\ROOT_DIR.CP0"
/* root directory backup file first cluster number containing sectors should not have any other information */
/* Define the 1st sector number which contains the backup of the first cluster of the Root dir backup file.
   The sector number is relative to the beginning of partition */ 
#ifndef ROOT_COPY_START_CLUSTER_SAVE_SECTOR 
#define ROOT_COPY_START_CLUSTER_SAVE_SECTOR (2)  
#endif

/* Define the 2nd sector number which contains the backup of the first cluster of the Root dir backup file.
   The sector number is relative to the beginning of partition */ 
#ifndef ROOT_COPY_START_CLUSTER_SAVE_SECTOR_BACKUP 
#define ROOT_COPY_START_CLUSTER_SAVE_SECTOR_BACKUP (ROOT_COPY_START_CLUSTER_SAVE_SECTOR+1)
#endif

#define ROOT_COPY_START_CLUSTER_SAVE_SECTOR_FOUR_K_BACKUP (ROOT_COPY_START_CLUSTER_SAVE_SECTOR+XTVFS_4K_LAYOUT_BACKUP_OFFSET)

/* Define the offsets within the above sectors to store the backup data.
   It was mainly done to allow merging this information in the XTVFS boot sectors to
   save sectors (i.e. sector 0 and sector 1 (all relative to the XTVFS partition) */
#define XTVFS_MAGIC_NUMBER_BASE "XFS0" 
#define ROOT_COPY_START_CLUSTER_DISC_OFFSET	100
#define ROOT_COPY_START_CLUSTER_DISC_OFFSET_BACKUP	sizeof(XTVFS_MAGIC_NUMBER_BASE)

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XSECTOR RootDirCpyGetCpySector(int ppartno, XSECTOR sector, word *pn_to_write);
int RootDirClusterSequentialNumber(int ppartno, XSECTOR sector);
void DuplicationTableZero(int ppartno);
DROBJ* RootDirCopyGet(LPARTITION *plpart);
XSTATUS root_dir_devio_read(int diskno, XSECTOR blockno, byte * buf, word n_to_read);
XSTATUS root_dir_devio_write(int diskno, XSECTOR blockno, byte * buf, word n_to_write);


#endif /*  _ROOT_DIR_CPY_PRIVATE_H_ */ 
