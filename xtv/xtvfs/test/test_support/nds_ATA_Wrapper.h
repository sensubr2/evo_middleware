/*****************************************************************************\
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/  
/*****************************************************************************/


#ifndef _H_NDS_ATA_WRAPPER
#define _H_NDS_ATA_WRAPPER

#include "multiple_storage_device.h"


typedef struct NAW_Smart_Attributes_ {
    XULONG      Temperature;			/* current teamperature in celsios */
    XULONG      MaxTemperature;			/* maximum recoreded temperature in celsios */
    XULONG      MinTemperature;    		/* minimum recoreded temperature in celsios */
    XULONG      NumReallocatedSectors;	/* number of reallocatted sectors */
    XULONG      PowerOnHours;			/* acumolate number of hours that the disk was powered on */
    XULONG      NumPowerCycles;        	/* Number of power on cycles */
    XULONG      NumSpinUp; 				/* number of sipn up spind down cycles */
} NAW_Smart_Attributes;

/*===========================================================================*/
/** @brief This function creates a  bad sector in a specofic sector.

	@param [in] msd_dev_id device identifier  
	@param [in] lba The address of the sector to make bad
	
	@return XSTATUS Completion ststus
*/
XSTATUS NAW_CreateBadSector(MSD_DEVICE_ID msd_dev_id, XI64 *lba);

/*===========================================================================*/
/** @brief This function will get Identify information from drive and will print details to the standard output

	@param [in] msd_dev_id device identifier  
	
	@return XSTATUS Completion ststus
*/

XSTATUS NAW_PrintIdent(MSD_DEVICE_ID msd_dev_id);


/*===========================================================================*/
/** @brief This function will get Identify information from drive to the specified buffer

	@param [in] msd_dev_id device identifier  
	@param [out] buffer optional pointer for 512 bytes buffer for Identify information, may be NULL if not needed
	
	@return XSTATUS Completion ststus

	@post The information retrieved is stored by the NAW and can be retrived using specialized functions.
	See:  NAW_GetDiskNumBlocks and 	NAW_GetDiskBlockSize

*/
XSTATUS NAW_GetIdent(MSD_DEVICE_ID msd_dev_id, char * buffer);

/*===========================================================================*/
/** @brief Read data from drive using PIO method

	@param [in] msd_dev_id device identifier  
	@param [out] buffer pointer for read operation
	@param [in] lba The address of the sector to start reading
	@param [in] count number of sectors to read
	
	@return XSTATUS Completion ststus
*/
XSTATUS NAW_PIO_Read(MSD_DEVICE_ID msd_dev_id, char * buffer, XI64 * lba, unsigned long count);

/*===========================================================================*/
/** @brief Write data to drive using PIO method

	@param [in] msd_dev_id device identifier  
	@param [in] buffer pointer for write operation
	@param [in] lba The address of the sector start writing
	@param [in] count number of sectors to write
	
	@return XSTATUS Completion ststus
*/
XSTATUS NAW_PIO_Write(MSD_DEVICE_ID msd_dev_id, char * buffer, XI64 * lba, unsigned long count);

/*===========================================================================*/
/** @brief This function will return the SMART attributes defined in NAW_Smart_Attributes

	@param [in] msd_dev_id device identifier  
	@param [out] attribs pointer to NAW_Smart_Attributes
	
	@return XSTATUS Completion ststus
*/
XSTATUS NAW_GetSMART_Attributes(MSD_DEVICE_ID msd_dev_id, NAW_Smart_Attributes * attribs);

/*===========================================================================*/

/*===========================================================================*/
/** @brief This function is a wrapper for sending ReadVerify (extended) command to disk drive
@param [in] msd_dev_id device identifier 
@param [in] lba sector address on the disk
@param [in] count number of sectors to verify. Must be smaller or equal 32*1024*1024. 
@param [out] address_of_bad_sector if the read verify operation encountered bad sectors in the specified chunk, 
holds the address of the bad sector.
 @param [out] was_bad_sector_found If there was no bad sector, this variable will set to 1. Otherwise 0.
 
@return XSTATUS X_ERROR upon error. XSTATUS_OK otherwise. Note that if a bad sector was found, XSTATUS_OK will
be returned and the address of the bad sector will be in address_of_bad_sector. 
*/
XSTATUS NAW_ReadVerify(MSD_DEVICE_ID msd_dev_id, XI64 * lba, unsigned long count, XI64* address_of_bad_sector, int * was_bad_sector_found);
/*===========================================================================*/
/** @brief This function will return the number of sectors in the drive

	@param [in] msd_dev_id device identifier  
	@param [out] numNlocks pointer num of blocks variable
	
*/
void NAW_GetDiskNumBlocks(MSD_DEVICE_ID msd_dev_id, XI64 *numNlocks);

/*===========================================================================*/
/** @brief This function will return the sector size in the drive

	@param [in] msd_dev_id device identifier  
	
	@return int the sector size
*/
int NAW_GetDiskBlockSize(MSD_DEVICE_ID msd_dev_id);


/*===========================================================================*/
/** @brief This function checks if the bad sector was created by the NDS ATA Wrapper. 
@param [in] msd_dev_id device identifier 
@param [in] lba sector address on the disk
@param [out] was_bad_sector_created_by_NAW TRUE if the bad sector at the given address was created by NAW,
FALSE otherwise. 
@return XSTATUS X_ERROR upon error. XSTATUS_OK otherwise. 
*/
XSTATUS NAW_CheckBadSectorOrigin(MSD_DEVICE_ID msd_dev_id, XI64 * lba, int * was_bad_sector_created_by_NAW); 

/*===========================================================================*/
/** @brief This function checks if the bad sector was created by the NDS ATA Wrapper. 
@param [in] msd_dev_id device identifier 
@param [in] address_of_bad_sector sector address on the disk

@return XSTATUS X_ERROR upon error. XSTATUS_OK otherwise. 
*/
XSTATUS NAW_FixBadSector(MSD_DEVICE_ID msd_dev_id, XI64 * address_of_bad_sector); 

/*===========================================================================*/
/** @brief This function returns the value of sectors per tracks from disk by using Identify command.
		Although the value is obsolete it is still supported by all drives for compatability resonas.
		It can also be used for XTVFS testing purpose 
@param [in] msd_dev_id device identifier 

@return Sectors per track. Return -1 in case of errorOtherwise. 
*/
int NAW_get_spt_from_disk(MSD_DEVICE_ID msd_dev_id);

#endif   /* _H_NDS_ATA_WRAPPER */

