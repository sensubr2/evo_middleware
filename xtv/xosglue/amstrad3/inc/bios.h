/****************************************************************
* README:  This file is a basic template for the configuration
* options of the MMAC BIOS.  A copy should be made for each build
* and placed in the build directory under "mmac".
****************************************************************/
#ifndef _bios_config_h_
#define _bios_config_h_
/****************************************************************
*
* FILENAME 	
*           bios_config.h
*
* PURPOSE 
*           Configuration file for the MMAC API
*
* AUTHOR 
*			Tony Haines
*
* DATE 	 
*	        26/MARCH/2001
*
*****************************************************************
*
* Copyright 2001 NEC Electronics (UK) Ltd. 
*
* This file is the property of NEC Electronics (UK) Ltd. The 
* unauthorised use, copy and transfer of all or any part of this 
* file is forbidden.
*
****************************************************************/

/****************************************************************/
/*																*/
/* NOTE: Use this file to configure the MMAC BIOS.  It is		*/
/*       that each section is checked for the correct system	*/
/*       configuration BEFORE using the API						*/
/*																*/
/****************************************************************/
/****************************************************************/
/*																*/
/*			BIOS GENERAL SYSTEM SETUP							*/
/*																*/
/****************************************************************/

#define BIOS_YES (1)
#define BIOS_NO (0)

/* enable / disable parameter checking for all bios modules */
#define MMAC_BIOS_PARAMETER_CHECKING (BIOS_NO)

#define BIOS_DEMUX_USED (BIOS_YES)
#define BIOS_SCARD_USED	(BIOS_YES)
#define	BIOS_VIDENC_USED	(BIOS_YES)



/****************************************************************/
/*																*/
/*			MMAC DEMUX SETUP									*/
/*																*/
/****************************************************************/
#if (BIOS_DEMUX_USED == BIOS_YES)

/* Set Not Equal filtering */
#define EMMA_BIOS_DEMUX_NOT_EQUALFILTER_ON		(BIOS_NO)
/* enables multiple payload filters to be allocated to a single PID channel */ 
#define EMMA_BIOS_DEMUX_ENABLE_MULTI_FILTER_ALLOC	(BIOS_YES)
#if (EMMA_BIOS_DEMUX_ENABLE_MULTI_FILTER_ALLOC == BIOS_YES)
/* configure the filter sizes of the 4 groups:
 * NOTE: - since bios.h is included before bios_demux.h, we must used magic numbers based on the 
 *		   enum EMMA_BIOS_DEMUX_FILTER_CONFIGURATIONS, declared in bios_demux.h, eg,
 *
 *  typedef enum
 *  {
 *  	EMMA_BIOS_DEMUX_FILTER_CONFIGURE_NONE		  = 0,
 *  	EMMA_BIOS_DEMUX_FILTER_CONFIGURE_8BYTE		  = 1,
 *  	EMMA_BIOS_DEMUX_FILTER_CONFIGURE_16BYTE		  = 2,
 *  	EMMA_BIOS_DEMUX_FILTER_CONFIGURE_8_AND_16BYTE = 3,
 *  	EMMA_BIOS_DEMUX_FILTER_CONFIGURE_8_OR_16BYTE  = 4
 *  }EMMA_BIOS_DEMUX_FILTER_CONFIGURATIONS;
 */
#define EMMA_BIOS_DEMUX_GROUP_0_FILTER_CONFIGURE	(3) 	/* group 0 supports both 8 and 16 filters simultaneously */
#define EMMA_BIOS_DEMUX_GROUP_1_FILTER_CONFIGURE	(1)		/* group 1 supports 8 byte filters only */
#define EMMA_BIOS_DEMUX_GROUP_2_FILTER_CONFIGURE	(1)		/* group 2 supports 8 byte filters only */
#define EMMA_BIOS_DEMUX_GROUP_3_FILTER_CONFIGURE	(2)		/* group 3 supports 16 byte filters only */
/* set the start group number and the step size. In the BIOS code the filters are allocated from the highest group
 * first and then lower groups. There are 2 possible combinations that are usually supported, these being
 * 1 group of 16 byte filters (group 3) and 2 groups of 8 byte filters (groups 2 and 1), or
 * 1 group of 8 byte filters (group 3) and 2 groups of 16 byte filters (groups 2 and 1)
 * In both cases group 0 is configured so that individual filters can be configured as 8 or 16 byte
 * The single group must always have the EMMA_BIOS_DEMUX_x_BYTE_GROUP_START set to 3, and the 
 * EMMA_BIOS_DEMUX_x_BYTE_GROUP_STEP will always be 3, and
 * the double groups must always have the EMMA_BIOS_DEMUX_x_BYTE_GROUP_START set to 2, and the 
 * EMMA_BIOS_DEMUX_x_BYTE_GROUP_STEP will always be 1
 */
#define EMMA_BIOS_DEMUX_8_BYTE_GROUP_START			(2)	
#define EMMA_BIOS_DEMUX_8_BYTE_GROUP_STEP			(1)
#define EMMA_BIOS_DEMUX_16_BYTE_GROUP_START			(3)
#define EMMA_BIOS_DEMUX_16_BYTE_GROUP_STEP			(3)
#endif
/* Set the length of TAG Bytes */
/* **** This is available when EMMA_BIOS_DEMUX_NOT_EQUALFILTER_ON is set to BIOS_NO. *** */
/* **** If the above define is set to BIOS_YES, then 7 bytes TAG mode is automatically selected *** */
#define EMMA_BIOS_DEMUX_7BYTE_TAG				(BIOS_YES)

/* Set maximum number of PID filters that demux BIOS handles. */
/* There are 96 hardware PID filters in EMMA2, therefore the maximum value for this define is 96 */
#define EMMA_BIOS_DEMUX_MAX_PID_FILTER_NUM		(91)

/* Set MMAC_TRUE to enable internal sync and MMAC_FALSE to enable external sync*/
#define EMMA_BIOS_DEMUX_SYNC_MODE_INTERNAL_ENABLE	(0x0000)		/* internal case */
#define EMMA_BIOS_DEMUX_SYNC_MODE_INTERNAL_DISABLE	(0x1000)		/* external case */
#define EMMA_BIOS_DEMUX_SYNC_MODE_INTERNAL	(EMMA_BIOS_DEMUX_SYNC_MODE_INTERNAL_ENABLE)

/* Set MMAC_TRUE to enable noise tolerance and MMAC_FALSE to disable noise tolerance*/
#define EMMA_BIOS_DEMUX_NOISE_TOLERANCE_ENABLE		(0x80)		/* enable */
#define EMMA_BIOS_DEMUX_NOISE_TOLERANCE_DISABLE		(0x00)		/* enable */
#define EMMA_BIOS_DEMUX_NOISE_TOLERANCE		(EMMA_BIOS_DEMUX_NOISE_TOLERANCE_ENABLE)

/* Set MMAC_TRUE to state active high level MMAC_FALSE to state active low level*/
#define EMMA_BIOS_DEMUX_STREAM_PORT_ERR_ACTIVE_LEVEL_HIGH	(0x4000)	/* high active */
#define EMMA_BIOS_DEMUX_STREAM_PORT_ERR_ACTIVE_LEVEL_LOW	(0x0000)	/* low active */
#define EMMA_BIOS_DEMUX_STREAM_PORT_ERR_ACTIVE_LEVEL  (EMMA_BIOS_DEMUX_STREAM_PORT_ERR_ACTIVE_LEVEL_LOW)

/* These two value define the number of attempts before either sync lock or a sync 
	drop is established, These are only valid for internal sync mode*/
#define EMMA_BIOS_DEMUX_SYNC_LOCK_VALUE					(0x00000000)	/* Lock number :0x3 << 29 */
#define EMMA_BIOS_DEMUX_SYNC_DROP_VALUE					(0x00000000)	/* Drop number :0x3 << 24 */

/* High Speed Data Port Settings.  The individual PID filter outputs will need to 
enabled and disabled in real time by the use of the functions EMMA_BIOS_DEMUX_EnableHSDPIDSwap()
and EMMA_BIOS_DEMUX_HSDPIDSwap() repectively. */

/* The HSD output can be used for either HSD or External MPEG decoder, but not both.  
If HSD is required then set this statement to 0x00 if external MPEG output required then set to 0x01 */
#define EMMA_BIOS_DEMUX_HSD_PORT_HSD		(0x0000)			/* HSD Port */
#define EMMA_BIOS_DEMUX_HSD_PORT_MPEG		(0x0080)			/* External MPEG Port */
#define EMMA_BIOS_DEMUX_HSD_PORT			(EMMA_BIOS_DEMUX_HSD_PORT_HSD) /* HSD as default */


/* The following define statement defines the mode which is used to output the data.  
   The define can be set to be one of the three possible following values */
#define EMMA_BIOS_DEMUX_HSD_MODE_TYPE1	(0x00)	/* Standard Type 1 (default) */
#define EMMA_BIOS_DEMUX_HSD_MODE_TYPE2L	(0x08)	/* Type 2, and  Long Start Signal Output (the whole length of the packet) */
#define EMMA_BIOS_DEMUX_HSD_MODE_TYPE2	(0x28)	/* Type 2 */

#define EMMA_BIOS_DEMUX_HSD_MODE	(EMMA_BIOS_DEMUX_HSD_MODE_TYPE1) /* Normal default */

/* If the HSD output is set to be after the PID filtering or after the descrambling, the PID values
   of all packets that are output to the HSD port are basically swapped to 0x1fff(which would make
   them invalid).  Only the PID values of the packets that are passed the PID filtering which are
   disabled PID swapping are output with their original PID values.
   The following defines are available when the HSD output is set to be after the descrambling, and
   used to disable PID swap functionality for all packets.  When this is set to EMMA_BIOS_DEMUX_HSD_PID_
   SWAP_ENABLE, then the PID values are swapped as usual. I.e. the PID value of the packets that did not
   pass the PID filtering and of the packets that passed the PID filtering which are enabled PID
   swapping are changed to 0x1fff.
   When this is set to EMMA_BIOS_DEMUX_HSD_PID_SWAP_DISABLE, all packets are output with their
   original PID values. */
#define EMMA_BIOS_DEMUX_HSD_PID_SWAP_ENABLE (0x00000000)
#define EMMA_BIOS_DEMUX_HSD_PID_SWAP_DISABLE  (0x20000000)

#define EMMA_BIOS_DEMUX_HSD_PID_SWAP	(EMMA_BIOS_DEMUX_HSD_PID_SWAP_ENABLE) /* Normal default */

#endif

/****************************************************************/
/*																*/
/*			SCARD BIOS SETUP									*/
/*																*/
/****************************************************************/
#if (BIOS_SCARD_USED == BIOS_YES)

#define EMMA_BIOS_SCARD_INTERFACE_DRIVER (EMMA_BIOS_SCARD_DRIVER_TDA8004)

#endif


/****************************************************************/
/*                       END OF UNIT                            */
/****************************************************************/
#endif
