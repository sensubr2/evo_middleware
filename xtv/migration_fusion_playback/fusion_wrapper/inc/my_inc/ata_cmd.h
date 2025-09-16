/*****************************************************************************\
  Copyright (C) 2007-2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  \*****************************************************************************/

  /* the following definitions and structures are used to pass ATA commands parameters */
/*! @addtogroup HD_ATA_PASS_THROUGH_COMMAND 


*/
/* @{ */

/*! @brief Some commonly used Constants used by ATA commands (this is not a complete list)
 */

#ifndef _H_ATA_CMD
#define _H_ATA_CMD
/* status register bits */
#define ATA_ERR_BIT 0x01
#define ATA_DRQ_BIT 0x08  /* data request */
#define ATA_DF_BIT 0x20	/* device fault */
#define ATA_DRDY_BIT 0x40	/* device ready */
#define ATA_BSY_BIT 0x80

/* error register bits */
#define ATA_ICRC_BIT 0x80
#define ATA_UNC_BIT 0x40
#define ATA_ABRT_BIT 0x4
#define ATA_IDNF_BIT 0x10

/* command codes */
#define ATA_RD_SECTORS 0x20
#define ATA_RD_SECTORS_EXT 0x24
#define ATA_WR_SECTORS 0x30
#define ATA_WR_SECTORS_EXT 0x34
#define ATA_RD_DMA 0xc8
#define ATA_RD_DMA_EXT 0x25
#define ATA_WR_DMA_EXT 0x35
#define ATA_IDENTIFY 0xec
#define ATA_RD_STREAM_DMA_EXT 0x2a
#define ATA_RD_STREAM_EXT 0x2b
#define ATA_RV_SECTORS 0x40
#define ATA_RV_SECTORS_EXT 0x42

/* streaming command flags */
#define ATA_URG_BIT 0x80
#define ATA_RC_BIT 0x40
#define ATA_NS_BIT 0x20
#define ATA_HSE_BIT 0x10

/* command status bits */
#define ATA_SE_BIT 0x20
#define ATA_DWE_BIT 0x10



/*! @brief Structure that contains ATA task file registers values
	This structure can be used as input to ATA pass through command. In such case it contains the values to be written to ATA task file.
	This structure can also be used as output from ATA pass through command. In such case it will contains the values read from ATA task file after command complition.
	The description below is the basic function of the each register. Function can be changed per command as specified in the ATA standard.
 */
  typedef struct xhddlow_ata_regs
{
    unsigned char  FeaturesErr;		/*!< @brief in: ATA feature out: error register value */
    unsigned char  SectorCount;		/*!< @brief Sector count */
    unsigned char  Sector;			/*!< @brief Sector number or LBA low */
    unsigned char  CylinderLow;		/*!< @brief CylinderLow or LBA mid */
    unsigned char  CylinderHigh;	/*!< @brief CylinderHigh or LBA high */
    unsigned char  Head;			/*!< @brief Head register */
    unsigned char  CmdStat;			/*!< @brief in: ATA command code out: return status */
} XHDDLOW_ATA_REGS;

/*! @brief ATA pass through command flags */
typedef enum f_ata_cmd_mode_flags{
	F_ATA_FLAGS_DATA_NONE 		= 0,
	F_ATA_FLAGS_DATA_IN_CMD		= 1,	/*!< @brief   Command reads data from drive */
	F_ATA_FLAGS_DATA_OUT_CMD	= 2,	/*!< @brief   Command writes data to drive */
	F_ATA_FLAGS_48BIT_CMD		= 4,	/*!< @brief   Command is of extended type (48 bits address). Other wise 28 bits should be assumed */
	F_ATA_FLAGS_DMA_CMD			= 8,	/*!< @brief   Command uses DMA transfer */
	F_ATA_FLAGS_STREAM_CMD		= 16	/*!< @brief   Command is one of streaming commands */
} F_ATA_CMD_MODE_FLAGS;                     

/*! @brief Typedef for variable to carry ATA pass through command flags
 */
typedef unsigned long F_ATA_CMD_MODE;

/*! @brief Structure to carry ATA command parameters to driver and register value upon completion
 */
typedef struct XHddLow_ATA_Cmd_
{
    F_ATA_CMD_MODE		ata_cmd_mode;	/*!< @brief Command flags as defined in f_flag */
	XHDDLOW_ATA_REGS	*pATARegs;		/*!< @brief Primary (current) registers set */
	XHDDLOW_ATA_REGS	*pATARegsExt;	/*!< @brief Extended (previous) registers set. Used for for extended ATA commands. 
										Currently, the Head and CmdStat in the extended registers set are not used. Therefore, there is no need to set them. */
} XHDDLOW_ATA_CMD;

/*! @brief Structure used by callback function to return registers value upon completion
 */
typedef struct xhddlow_ata_stat
{
	XHDDLOW_ATA_REGS  *pATARegs;	/*!< @brief Primary (current) registers set */
	XHDDLOW_ATA_REGS  *pATARegsExt;	/*!< @brief Extended (previous) registers set Used for extended ATA commands.  */
	unsigned long ulResultSize;		/*!< @brief Actual bytes transferred */
} XHDDLOW_ATA_STAT;


/*===========================================================================*/
/** @brief This function allows the caller to specify ATA command to the driver to be sent to the HDD.
	The command can be executed synchronously or asynchronously, depending on the value of pcb.
	If pcb is NULL, then it is a synchronous call. Otherwise it is an asynchronous call.
	When using a synchronous call, results are returned in the XHDDLOW_ATA_CMD structure. 
	When using an asynchronous call, the results will be returned in XHddLow_ATA_Stat via the callback function.
	It is expected that data transfer and ATA interrupts will be handled by a lower level. 
	The callback should be called only upon command completion (final interrupt) or in case of a fatal error. Please note that
	the disk may still be locked when the callback is executed, so it can be assumed that the caller will not access the disk
	in th econtext of the callback function.

    @param [in] The drive number for which the callback is sent  
    @param [in] status Asynchronous operation completion result (see @ref suberr); can be used to get a more detailed reason.@n
 	@note ATA error is not an operation failure and should be checked in ATA status registers in pATAStat.
    @param [in] pATAStat  Pointer to the structure containing the register values at the end of command 

*/
typedef 	void (*XHddLow_ATA_finished_cb_ptr)(int driveno,
				XSTATUS status, XHDDLOW_ATA_STAT *pATAStat);
#endif
/* @} */
/* end of HD_ATA_PASS_THROUGH_COMMAND group */

