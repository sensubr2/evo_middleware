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
#ifndef _H_XTVFS_ATA_WRAPPER_LOW
#define _H_XTVFS_ATA_WRAPPER_LOW


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* used for information about sector size the ratio between 
		physical and logical sector sizes */
typedef struct _SECTOR_SIZE_INFO
{
	unsigned long	bytesPerLogicalSector;
	unsigned long	bytesPerPhysicalSector;
	int				sectorAligment;	/* see ATA specification */
} SECTOR_SIZE_INFO;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define ATA_WRITE_UNC_EXT	0x45 /* Write pseudo uncorrectable error */

#define ATA_SMART			0xB0 /* self-monitoring and reporting */

/* ATA SMART opcode */
#define SMART_READ_DATA			0xD0
#define SMART_READ_THRESHOLDS	0xD1
#define SMART_AUTOSAVE			0xD2
#define SMART_SAVE				0xD3
#define SMART_IMMEDIATE_OFFLINE	0xD4
#define SMART_READ_LOG_SECTOR	0xD5
#define SMART_WRITE_LOG_SECTOR	0xD6
#define SMART_WRITE_THRESHOLDS	0xD7
#define SMART_ENABLE			0xD8
#define SMART_DISABLE			0xD9
#define SMART_STATUS			0xDA
#define SMART_AUTO_OFFLINE		0xDB

/* Value used in TF4 & TF5 executing SMART commands */
#define SMART_LCYL			0x4F
#define SMART_HCYL			0xC2

/* Value used for SMART_IMMEDIATE_OFFLINE commands */
#define SMART_SHORT_DST_CAPTIVE		0x81
#define SMART_SHORT_DST_INTERRUPTIVE	0x1
#define SMART_ABORT_DST				0x7f


/* Value used for SMART collection status byte (byte 262) */
#define DST_COLLECTION_STATUS_NEVER_STARTED 0
#define DST_COLLECTION_STATUS_FINISHED 2
#define DST_COLLECTION_STATUS_IN_PROGRESS 3

/* SCT opcodes */
#define ATA_SCT_WRITE_SUB_CMD 0xD6
#define ATA_SCT_READ_SUB_CMD 0xD5
#define ATA_SCT_SUB_CMD_PAGE 0xE0
#define ATA_SCT_SUB_DATA_PAGE 0xE1

/* ATA commands code attributes */
#define ATA_OPCODE_NORETRY 1
#define ATA_OPCODE_LONG 2

#define HDD_BLOCK_SIZE 512

/* internal flags */
#define ATA_FLAGS_USE_LBA               (0x100)

/* ============== ATA Identify related constatns ============== */
#define ATA_IDENTIFY_SIZE (512)

/* All offsets are in words, all length definitions are in bytes */

/* SCT support word in Identify */
#define ATA_IDENT_SCT_OFFSET 206
#define ATA_SCT_SUP 0x01
#define ATA_SCT_LONG_ACCESS 0x02
#define ATA_SCT_SEG_ACCESS 0x04
#define ATA_SCT_ERR_CONTROL 0x08
#define ATA_SCT_FEATURE_CONTROL 0x10
#define ATA_SCT_DATA_TABLES 0x20

/* Identify command locations and lengths */
#define MODEL_STR_OFFSET    (27)
#define MODEL_STR_LENGTH    (40)
#define SERIAL_STR_OFFSET    (10)
#define SERIAL_STR_LENGTH    (20)
#define FW_STR_OFFSET    (23)
#define FW_STR_LENGTH    (8)

#define  ATA_IDENT_TOTAL_LBA_L_OFFSET 100
#define  ATA_IDENT_TOTAL_LBA_M_OFFSET 102
#define  ATA_IDENT_LOG_PHYS_OFFSET 106
#define  ATA_IDENT_SECTOR_ALIGN_OFFSET 209
#define  ATA_IDENT_BLK_SIZE_LOW_OFFSET 117
#define  ATA_IDENT_BLK_SIZE_HIGH_OFFSET 118
#define  ATA_IDENT_FEAT_SUP_3_OFFSET 119
#define  ATA_IDENT_FEAT_SUP_3_UNC 0x4



/*  @brief Simply PIO based (and non-data)  commands usage
 wrapper to PIO based rd/wr command, to simplfy the usdage of such commands 
Can be used for non-data commands as well i.e. read verify, identify etc.

    @param [in] deviceId Device Identifier
    @param [in] pBuf  Pointer to the data buffer that will be used for ATA commands that requires transfer of data 
    @param [in] pLBA  Pointer to the value that is used to address desired start sector. The value will be filled into LBA low, mis and high registers 
    @param [in] bc  Number of block to transer or the value that will be copied to the sector count register.
    @param [in] flags Bit mask indication the command mode i.e read, write non-data etc.
    @param [in] opcode ATA command opcode

	@return XSTATUS  (See definition of #XHddLowExecATACommand)
*/
XSTATUS ATA_PIO_RdWr(MSD_DEVICE_ID msd_dev_id, char *pBuf, XI64 *pLBA, unsigned long bc, unsigned int flags, unsigned char opcode);

/*--------------------------------------------------------------------------------------*/
/*  @brief Simply simply SMART command usage
 wrapper to all SMART commands,

    @param [in] deviceId Device Identifier
    @param [in] pBuf  Pointer to the data buffer that will be used for SMART commands that requires transfer of data 
    @param [in] flags Bit mask indication the command mode i.e read, write non-data etc.
    @param [in] opcode SMART command sub-opcode. The value that will be copied to the feature register.
    @param [in] bc  Number of block to transer or the value that will be copied to the sector count register.
    @param [in] page  Page number when relevant. Value will be copied to sector register.
    @param [in] pLBA  Pointer to the value that is used to address desired start sector. The value will be filled into LBA low, mis and high registers 

	@return XSTATUS  (See definition of #XHddLowExecATACommand)
*/
XSTATUS ATA_EXEC_SMART(MSD_DEVICE_ID msd_dev_id, char *pBuf, F_ATA_CMD_MODE flags, unsigned char opcode, int bc, int page);

/*--------------------------------------------------------------------------------------*/
/*  @brief perform identify command and return Identify block in buffer

    @param [in] deviceId Device Identifier
    @param [in] pBuf  Pointer to the data buffer that will be used for Identify information

	@return XSTATUS  (See definition of #XHddLowExecATACommand)
*/
XSTATUS ATA_Identify_Device(MSD_DEVICE_ID msd_dev_id, char *data);

/*--------------------------------------------------------------------------------------*/
/*  @brief Use ATA_Identify_Device and return sector size information

    @param [in] deviceId Device Identifier
    @param [in] pinfo  Pointer to the structure that will be used for sector size information

	@return XSTATUS  (See definition of #XHddLowExecATACommand)
*/
XSTATUS ATA_GetDiskSectorInfo(MSD_DEVICE_ID msd_dev_id, SECTOR_SIZE_INFO *pinfo);

/*!<--------------------------------------------------------------------------------------*/
/* 
  	 @brief  Retrieve S.M.A.R.T Attributes

  	 @param [out] pBuf  buffer containing smart attributes after executing ATA Commands.
	 @return XSTATUS the status of the opertion
\*---------------------------------------------------------------------------*/

XSTATUS ATA_GetSMARTAttributes(char *pBuf);


#endif   /* _H_XTVFS_ATA_WRAPPER_LOW */

