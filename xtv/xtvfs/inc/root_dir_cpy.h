/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:
  ===========================================================================

!!!!! IMPORTANT !!!!
1. Currently root dir copy component uses extent manger RAM buffer for cluster
buffers (via Infrastructure/ClusterBuffer), so the cluster buffers could be used
only on init time.
2. Only MAX_ROOT_SIZE root clusters are backed.	

\*****************************************************************************/
#ifndef _ROOT_DIR_CPY_H_
#define _ROOT_DIR_CPY_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xsector.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum root_dir_cpy_STATUS
{
	ROOT_DIR_CPY_STATUS_OK				= 0,
	ROOT_DIR_CPY_STATUS_BAD_SECTOR		= 0x1,	/* Not fixable bad sector, fatal */
	ROOT_DIR_CPY_STATUS_TIMEOUT			= 0x2,	/* Need more time then allocated, fatal */
	ROOT_DIR_CPY_STATUS_NO_COPY			= 0x4,	/* Copy file doesn't exist */
	ROOT_DIR_CPY_STATUS_NOT_ROOT		= 0x8,	/* the requested sector is not part of root dir(used only in run time) */
	ROOT_DIR_CPY_STATUS_NO_RAM			= 0x10,	/* the duplication table is full */
	ROOT_DIR_CPY_STATUS_NO_CLUSTER_RAM	= 0x20,	/* no free cluster size buffers */
	ROOT_DIR_CPY_STATUS_NO_DISC_SPACE	= 0x40,	/* No Disk space in Data Partition */
	ROOT_DIR_CPY_STATUS_NOT_SUPPORTED	= 0x80,	/* Root Copy is not supported for the driver(disk) */
	ROOT_DIR_CPY_STATUS_ERROR			= 0x100	/* Undefined error, possibly bug */
}ROOT_DIR_CPY_STATUS;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
/*!<
  \Description: Register Adding Cluster to root directory and add cluster to copy.
				Should be called from pc_insert_inode after root directory extention:
				line 1150:
				if(pmom->isroot)
					RootDirCpyAddCluster(...)
  \Parameters: 
      \- ppartno : 
      \- cluster :		new root cluster number
      \- copyCluster :  new copy cluster number, if 0, RootDirCpyAddCluster should allocate it 
  \Returns: ROOT_DIR_CPY_STATUS_OK on success
			ROOT_DIR_CPY_STATUS_NO_RAM if the duplication table is full
			ROOT_DIR_CPY_STATUS_NO_DISC_SPACE if (the data partition of) the disc is full
\*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS RootDirCpyAddCluster(int ppartno, unsigned long cluster, unsigned long copyCluster);

/*---------------------------------------------------------------------------*/
/*!<
  \Description:  Check if the block buffer is from root. 
			  If yes, write buff to root dir copy.

			  To be called from pc_write_blk before return.		
  \Parameters: 
      \- ppartno 	: ppart number
      \- sector	 	: sector to write to
      \- buf 	  	: pointer to buffer - the content to write
      \- n_to_write  : num sectors to write

  \Returns: ROOT_DIR_CPY_STATUS
	ROOT_DIR_CPY_STATUS_BAD_SECTOR write failed 
	ROOT_DIR_CPY_STATUS_NOT_ROOT the sector is not from root
\*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS RootDirCpyUpdateCopy(int ppartno, XSECTOR sector, unsigned char * buf, dword n_to_write);


/*---------------------------------------------------------------------------*/
/*!<
  \Description:  Check if the block buffer is from root. 
                     If yes, read the copy and write to original (repaire).
                     
  			  called in case MSD_HIGH_Read failed (in devio_read). 	  	   
  \Parameters: 
      \- ppartno 	: ppart number
      \- sector	 	: sector to read from
      \- buf 	  	: pointer to buffer - to set the read content 
      \- n_to_write  : num sectors to read
  \Returns:   	
     ROOT_DIR_CPY_STATUS_OK - if we succeeded to read the copy. (ignore failure of recovery write )
\*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS RootDirCpyReadFixBlk(int ppartno, XSECTOR sector, unsigned char * buf, dword n_to_read);

/*---------------------------------------------------------------------------*/
/*!<
  \Description:  Check if the block buffer is from root. 
                     If yes, recover root 4k block with 4k block of copy (repaire), then write the new data. 

  			  called in case MSD_HIGH_Write failed (in devio_write). 
  			  recover 4k block only if we 4k layout!!!
  			  
  background - in FUSION, if we are 4k layout, write might fail:
		      assuming there a bad sector  - a whole 4k block is bad.
		      write to one of the block's sector will fail (due to pre-read of 4k in bda).
		      therefore, we need overwrite the whole 4k block.
		      for more info see CQ1067862.	   
  \Parameters: 
      \- ppartno 	: ppart number
      \- sector	 	: sector to write to
      \- buf 	  	: pointer to buffer - the content to write
      \- n_to_write  : num sectors to write
  \Returns: 
    ROOT_DIR_CPY_STATUS_OK if manage to recovery and write to root sector,
  								   else error. if its not 4k layout return error.
\*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS RootDirCpyWriteFix4kBlk(int ppartno, XSECTOR sector, unsigned char * buf, dword n_to_write);

/*---------------------------------------------------------------------------*/
/*!<
  \Description: Initialize RootDirCpy subsystem:
Check, if the Root copy is supported for the ppartno 
	Yes.Check if copy exist (copy exists is either to find its inode in the root itself or if it is corrupted in the backup sectors). 
		Yes: check consistency of root and copy and mark bad sectors. Are they consistent? 
			Yes. Do they have bad sectors in the same location? 
				No, fix bad sectors in both root and copy, and continue to run. 
					If there are IO errors during fix
						If it is read error
							fail XTVFS init
						No.
							if there are bad sectors in the root cluster
								fail XTVFS init
							No. Delete all copy traces and Run without copy.
				Yes, fix the other bad sectors, and fail XTVFS init. 
			No: copies are not consistent, copy cannot be used to recover. Delete it and continue with No copy brunch
		No: Are there bad sectors in root? 
			Yes. Fail XTVFS init. 
			No. Try to create the copy. Succeeded ? 
				Yes - continue to run. 
				No - continue to run without copy.
		Create the duplication table. 
			Loop over all root clusters 
				Add to duplication table the respective clusters start of root and its copy
		Update Sectors: write the first copy cluster number.
	No. Delete copy if exists and zero up sectors.

Note:   1. Maximum MAX_ROOT_SIZE root clusters are backed.	
		2. Could be run only in Init time. 

  \Parameters: 
      \- ppartno : ppart number
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK - could continue to work, possibly without root copy
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - Not fixable bad sector in the root.
	ROOT_DIR_CPY_STATUS_TIMEOUT    - Need more time then allocated
	ROOT_DIR_CPY_STATUS_NOT_SUPPORTED - bad ppartno;
\*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS RootDirCpyInit(int ppartno);

/*===========================================================================*/
void RootDirCpyStartSectorsGet(int ppartno, XSECTOR startSectors[2], int offsets[2]);
/*!<
  \Description: Returns Numbers of sectors, where the first cluster number of
				Root directory copy is written.
  \Parameters:
      \- startSectors : out : Numbers of sectors, where the first cluster number of
								Root directory copy is written
	  \- offsets : out : Offsets in sectors of cluster numbers,
\*===========================================================================*/

ROOT_DIR_CPY_STATUS ClusterBufferAllocate(int ppartno,unsigned char** clusterBuffer, int bufCount);
void ClusterBufferFree(int ppartno,unsigned char** clusterBuffer, int bufCount);


#endif /*  _ROOT_DIR_CPY_H_ */
