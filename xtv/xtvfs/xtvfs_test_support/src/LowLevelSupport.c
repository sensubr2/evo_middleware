/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#else
#include <linux/kernel.h>
#include <linux/string.h>
#endif

/* project include files */
#include "xtvtypes.h"
#include "xporting.h"
#include "xtvhd.h"
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"
#include "LowLevelSupport.h"
#include "nds_ATA_Wrapper.h"
#include "xtvfs_ATA_Wrapper_low.h"
#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
#include "xtvfs_internal_test_support.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("LowLevelSupport.c",XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int s_ECC_err_ena = 0;
static unsigned long s_ecc_interval = 1;
static unsigned long s_ecc_count = 1;
static unsigned long s_ecc_start_offset = 0;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XSTATUS InsertBadsectorsToRecording(char *dirName);
int XtvSpoilEnumcb(char *path,xtvfsStatusObject *pstat);
XSECTOR get_chunk_details(LPARTITION *plpart, unsigned long cluster);
XSTATUS ECCErrCreate(int driveno, XSECTOR lba, unsigned long count);
XSTATUS ECCErrCreateOne(int driveno, XSECTOR lba);
XSTATUS ECCErrSetOffset(int offset);
XSTATUS ECCErrSetInterval(int interval);
XSTATUS ECCErrSetCount(unsigned long count);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================
General comment to function in this file
1. drivno - a parameter used throughout this file to indicate low level hw related drive number. E.g. one of two IDE drives connected 
to same IDE interface.
2. Many assignment and reading of variables are done in beffuer read/write from/to HDD at offset defined by ATA standard.
3. Decoding of ATA information is done according to ATA7.
4. Some bad sector creation parameters (i.e. bad sector offset) are set by invidual functions to allow 
operation by simple command line with one operand i.e. R15 debug menu 

===========================================================================*/

/*===============================================================================================
 XHddTools_ECC_    API function that allow client programs to create bad sectors in lba, files and XTVFS rigons
==================================================================================================*/


/*===========================================================================*/
/* This function allows the caller to enable and disable the creation of bad sector.
	The enable mecinsm exist to prevent errounos creation of bad sectors.
	[in] enable    the new setting. Zero to disable, other wise enable.
*/
void XHddTools_ECC_Enable(int enable)
{
	s_ECC_err_ena = enable;
}

/*===========================================================================*/
/* This function allows the caller to create bad sector in a specofic sector.

	 [in] driveno drive number for which callback is sent  
	 [in] lba The address of the sector to make bad
	
	 return XSTATUS Completion ststus. Possiable error values:
	- XSTATUS_NOT_AVAILABLE ecc error creation is not enabled
*/
XSTATUS  XHddTools_ECC_Create(int driveno, XSECTOR lba)
{
	XSTATUS res;
    XI64 xlba;
	res = ECCErrCreateOne(driveno, lba);
	if (res) {
		return res;
	}
	/* check by read verify */
	XI64SetXsector(&xlba, lba);
	return ATA_PIO_RdWr(pc_getpprt(driveno,FALSE)->msd_dev_id, NULL, &xlba, 1, F_ATA_FLAGS_DATA_NONE | F_ATA_FLAGS_48BIT_CMD,  ATA_RV_SECTORS_EXT);
}

/*===========================================================================*/
/* This function allows the caller to create bad sectors in a specific disk area.

	[in] driveno drive number for which callback is sent  
	[in] lba The address of the first sector to make bad
	[in] count Number of bad sectors to make
	[in] interval Sector offset between bad sectors, If 1 then all will be make bad.
	
	return XSTATUS Completion ststus. Possiable error values:
	- XSTATUS_NOT_AVAILABLE ecc error creation is not enabled
*/
XSTATUS  XHddTools_ECC_CreateMany(int driveno, XSECTOR lba, unsigned long count, int interval)
{
	XSTATUS res;
	res = ECCErrSetInterval(interval);
	if (res != X_OK)
		return res;
	return ECCErrCreate(driveno, lba, count);
}

/*===========================================================================*/
/* This function allows the caller to create bad sectors in a specific file.

	[in] driveno drive number for which callback is sent  
	[in] name name of file  
	[in] start_offset The relative address (in the file)  of the first sector to make bad
	[in] count Number of bad sectors to make
	[in] interval Sector offset between bad sectors, If 1 then all will be make bad.
	
	return XSTATUS Completion ststus. Possiable error values:
	- XSTATUS_NOT_AVAILABLE ecc error creation is not enabled
*/
XSTATUS XHddTools_ECC_CreateInFile(int driveno, char *name, int start_offset, unsigned long count, int interval)
{
	XSTATUS res;
	XDBG_Printf("XHddTools_ECC_CreateInFile driveno=%d\n",driveno);	
	res = ECCErrSetOffset(start_offset);
	if (res != X_OK)
		return res;
	res = ECCErrSetInterval(interval);
	if (res != X_OK)
		return res;
	ECCErrSetCount(count);
	return InsertBadsectorsToRecording(name);
}

/*===========================================================================*/
/* This function allows the caller to create bad sectors in a specific XTVFS region

	[in] driveno drive number for which callback is sent  
	[in] region name of region . Valid region names are: DFAT1; DFAT2; VFAT1; VFAT2; ROOTDIR 
	[in] start_offset The relative address (in the region)  of the first sector to make bad
	[in] count Number of bad sectors to make
	[in] interval Sector offset between bad sectors, If 1 then all will be make bad.
	
	return XSTATUS Completion ststus. Possiable error values:
	- XSTATUS_NOT_AVAILABLE ecc error creation is not enabled
*/
XSTATUS  XHddTools_ECC_CreateInRegion(int driveno, XTVFS_DISK_REGION_TYPE region, int start_offset, unsigned long count, int interval)
{
	XDEBUG_DEFINE_FUNC(XHddTools_ECC_CreateInRegion) /* automatically added */ 
	XSECTOR 	RegionStartAddress;
	XSECTOR 	Regionsize;
	unsigned long 	next_chunk_start_cluster;
	XSTATUS			status;

	XITS_GetContiguousPartitionRegionRange(pc_getpprt(driveno,FALSE)->ppart_letter, region, NULL, 0, &RegionStartAddress, &Regionsize, &next_chunk_start_cluster);
	if (RegionStartAddress == ((unsigned long) -1) || Regionsize == ((unsigned long) -1)) {
		XDEBUG_ERROR_0(0u,"XHddTools_ECC_CreateInRegion: Region data is not avaiable !!!!!");
		return XSTATUS_NOT_AVAILABLE;	/* Region data not avaiable */
	}
	if ((count * ((unsigned long)interval)) > Regionsize) {
		XDEBUG_ERROR_0(0u,"XHddTools_ECC_CreateInRegion: Count * interval > region size !!!! ");
		return XSTATUS_PARAM_ERROR;
	}
	/* get abs adderss on the disk */
	status = MapLba(driveno, &RegionStartAddress, 0);
	if(status){
		return status;
	}
	XHddTools_ECC_CreateMany(driveno, RegionStartAddress+start_offset, count, interval);	
	return X_OK;
}

/*===========================================================================*/
/* This function will get Identify information from drive and will print details to the log
	[in] driveno drive number for which callback is sent  
	return XSTATUS Completion ststus
*/
XSTATUS XTVFS_Print_Ident(int driveno)
{
	XSTATUS status;
	char buff[600];
	XI64 xlba;
	char fs_buff[10];
	XULONG		end_time, start_time;
	
	XDBG_Printf("XTVFS_Print_Ident: get ident of driveno=%d\n",driveno);
	
	start_time = X_NDS_OS_Get_Time_In_Ticks();
	status = NAW_GetIdent(pc_getpprt(driveno,FALSE)->msd_dev_id, NULL);
	end_time = X_NDS_OS_Get_Time_In_Ticks();
	XDBG_Printf("XTVFS_Print_Ident: ident execution time is: %d ticks\n", end_time - start_time);
	if (status) {
		XDBG_Printf("XTVFS_Print_Ident: NAW_GetIdent failed. status = %d \n",status);
		return status;
	}
	status = NAW_PrintIdent(pc_getpprt(driveno,FALSE)->msd_dev_id);
    if (status) {
		XDBG_Printf("XTVFS_Print_Ident: NAW_PrintIdent failed. status = %d \n",status);
		return status;
	}

	XDBG_Printf("XTVFS_Print_Ident: Read sector 63 for testing \n");
	XI64SetLong(&xlba, 0,  63);
	memset(buff,0x55,512);
	start_time = X_NDS_OS_Get_Time_In_Ticks();
	status = ATA_PIO_RdWr(pc_getpprt(driveno,FALSE)->msd_dev_id, buff, &xlba,1, F_ATA_FLAGS_DATA_IN_CMD | F_ATA_FLAGS_48BIT_CMD, ATA_RD_SECTORS_EXT);
	end_time = X_NDS_OS_Get_Time_In_Ticks();
	XDBG_Printf("XTVFS_Print_Ident: read sector execution time is: %d ticks\n", end_time - start_time);
	if (status == XSTATUS_OK) {
		memcpy(fs_buff, buff+3, 6);
		fs_buff[6]=0;
		XDBG_Printf("\nFS: %s\n\n", fs_buff);
	}

	return status;
}

/*===========================================================================*/
/* Scan given dir. For each stream file, insert bad sectors according to offset and interval.
	in] dirName Directory name   (=recording name) to insert ecc errors
	return XSTATUS Completion ststus. Possiable error values:
*/
XSTATUS InsertBadsectorsToRecording(char *dirName)
{
	int context;

	XDBG_Printf("Make ECC errors in recording %s\n",dirName);
	context = GetUserContext();
	
	XTVFS_EnumerateEx("\\",  XTVFS_MATCH_FILES ,dirName, 0, context, XtvSpoilEnumcb);

	return XTVFS_SUCCEED;
}

/* Set the sectors interval (in a file or region) between bad sectors in a series */
/* Interval is set by invidual function to allow operation by simple command line with one operand i.e. R15 debug menu */
XSTATUS ECCErrSetInterval(int interval)
{
	XDEBUG_DEFINE_FUNC(ECCErrSetInterval) /* automatically added */ 
	if (interval > 0) {
		s_ecc_interval = interval;
		return (X_OK);
	}
	XDEBUG_ERROR_1(0u,"ECCErrSetInterval: wrong value (<0) =%d!!!!!",interval);
	return (XSTATUS_PARAM_ERROR);
}

/* Set the sectors offset (in a file or region) of the first bad sector  in a series */
/* Offset is set by invidual function to allow operation by simple command line with one operand i.e. R15 debug menu */
XSTATUS ECCErrSetOffset(int offset)
{
	XDEBUG_DEFINE_FUNC(ECCErrSetOffset) /* automatically added */ 
	if (offset >= 0) {
		s_ecc_start_offset = offset;
		return (X_OK);
	}
	XDEBUG_ERROR_1(0u,"ECCErrSetOffset: wrong value (<0) =%d !!!!!",offset);
	return (XSTATUS_PARAM_ERROR);
}

/* Set the bad sector count for next call for bad sectors in file or region */
/* Count is set by invidual function to allow operation by simple command line with one operand i.e. R15 debug menu */
XSTATUS ECCErrSetCount(unsigned long count)
{
	s_ecc_count = count;
	return (X_OK);
}

XSTATUS ECCErrCreate(int driveno, XSECTOR lba, unsigned long count)
{
	XSECTOR i, end_lba;
	XSTATUS stat = X_OK;
	
	end_lba = lba + (s_ecc_interval*count);
	for (i=lba; i<end_lba;i+=s_ecc_interval)
	{
		stat = ECCErrCreateOne(driveno, i);
		/* stop on error, continue if ECC creation is disabled */
		if (stat !=X_OK && s_ECC_err_ena) {
			break;
		}
	}
	if (s_ECC_err_ena) {
		return stat ;
	}
	else {
		return X_OK;
	}
}

XSTATUS ECCErrCreateOne(int driveno, XSECTOR lba)
{
	XI64 xlba;

	XDEBUG_DEFINE_FUNC(ECCErrCreateOne) /* automatically added */ 
	if (!s_ECC_err_ena) {
		XDEBUG_ERROR_1(0u,"ECCErrCreate: ECC error creation is disabled, sector =" XSECTOR_FORMAT_STRING " !!!!!",lba);
		return XSTATUS_NOT_AVAILABLE;
	}
	XDBG_Printf("ECCErrCreate: Creating ECC error at sector " XSECTOR_FORMAT_STRING "\n",lba);
	XI64SetXsector(&xlba, lba);

	return NAW_CreateBadSector(pc_getpprt(driveno,FALSE)->msd_dev_id, &xlba);
}

/*===========================================================================*/
/* Callback function. Called by XTVFS_EnumerateEx when file is mached. 
     Create ecc errors in the file according to 
	[in] path Pointer to file name+path string
	[in] pstat Pointer to xtvfsStatusObject structure assiciated with the file
	return XSTATUS Completion ststus. Possiable error values:
*/
int XtvSpoilEnumcb(char *path,xtvfsStatusObject *pstat)
{
	XDEBUG_DEFINE_FUNC(XtvSpoilEnumcb) /* automatically added */ 
	long			high;
	unsigned long	file_size;
	FINODE *pi;
	DROBJ *p;
	LPARTITION *plpart;
	CLUSTERTYPE cl;
	unsigned long chunk_len ;
	unsigned long cluster, previous_cluster;
	XSECTOR chunk_start_sector, chunk_end_sector, next_sector_for_ecc_creation;
	unsigned long count, current_size, total_count;
	unsigned long chunk_offset;
	XSTATUS res;

	/* get LSB and MSB of file size */
	XI64GetLong(&pstat->fsize, &high, &file_size);

	/* find the first cluster of the file */
	p = pstat->private_pobj;
	plpart = p->plpart;
	pi = p->finode;
	current_size = 0;
	total_count = 0;
	
	XDBG_Printf(" Analyzing File %s, size is %u, path is %s\n", pstat->lfname, file_size, path);
	cl= pc_finode_cluster(plpart, pi);
	if (cl < 2) {
		/* error -> abort this entry */
		XDEBUG_ERROR_3(0u,"XtvSpoilEnumcb: File %s, size is %lu, starting cluster is %lu !!!!!",
				pstat->lfname, file_size,cl);
		return XSTATUS_PARAM_ERROR;	
	}
	chunk_len = 1;	/* file size is at least one cluster */
	chunk_offset = s_ecc_start_offset;
	/* convert file size to sectors */
	high = 0;
	if (file_size%512) {
		high = 1;
	}
	file_size = file_size/512 + high;
	cluster = cl;
	previous_cluster = cluster;
	while( cluster != 0 ){
		current_size += plpart->secpalloc;
		/* find contiguous clusters */
		cluster = pc_clnext(plpart, cluster);
		if (cluster == previous_cluster+chunk_len) {
			chunk_len++;
		}
		else {
			/* not contiguous any more */
			chunk_start_sector = get_chunk_details(plpart,previous_cluster);
			if (chunk_start_sector == 0) {
				XDEBUG_ERROR_0(0u,"XtvSpoilEnumcb: problem in get_chunk_details!!!!!");
				return X_ERROR;	
			}
			chunk_end_sector = chunk_start_sector + ((unsigned long) plpart->secpalloc) * chunk_len - 1;
			/* print chunk information */
			XDBG_Printf("      chunk at cluster=%u, len=%u, sector = %u:%u\n",
					previous_cluster,chunk_len, chunk_start_sector, chunk_end_sector);
			/* make ecc error on this area */
			if (current_size > file_size) {
				/* last chunk */
				chunk_end_sector -= current_size - file_size;
			}
			next_sector_for_ecc_creation = chunk_start_sector + chunk_offset;
			if ( next_sector_for_ecc_creation <= chunk_end_sector) {
				/* next ECC error address in current chunk */
				/* find how many  in chunk */
				count = (unsigned long)((chunk_end_sector - next_sector_for_ecc_creation + 1) / s_ecc_interval);
				if ((chunk_end_sector - next_sector_for_ecc_creation + 1) % s_ecc_interval) {
					count++;
				}
				if (total_count + count > s_ecc_count) {
					count = s_ecc_count - total_count;
				}
				res = ECCErrCreate(plpart->phpart->pdrive->disk_number, next_sector_for_ecc_creation, count);
				if (res) {
					return res;
				}
				total_count += count;
				if (total_count>=s_ecc_count) {
					break;
				}
				next_sector_for_ecc_creation += s_ecc_interval*(count-1);
				/* next chunk offset */
				chunk_offset = (unsigned long)(s_ecc_interval - (chunk_end_sector - next_sector_for_ecc_creation + 1));
			}
			else {
				/* next location is behinde current chunk */
				chunk_offset = chunk_offset -(unsigned long)(chunk_end_sector-chunk_start_sector+1);
			}
			/* prepare for next chunk */
			chunk_len = 1;
			previous_cluster = cluster;
		}
	}
	return XTVFS_SUCCEED;
}

/*===========================================================================*/
/* get the first sector address of given cluster

	[in] plpart Pointer to LPARTITION structure of the data partition
	[in] cluster first Cluster of the file
	
	return XSTATUS Completion ststus. Possiable error values:
*/
XSECTOR get_chunk_details(LPARTITION *plpart, unsigned long cluster)
{
	unsigned long stat;
	XSECTOR sector;
	
	sector = pc_cl2sector(plpart, cluster);
	stat = MapLba(plpart->phpart->ppart_number, &sector, 0);
	if(stat){
			return 0;
	}
	return sector;
}





