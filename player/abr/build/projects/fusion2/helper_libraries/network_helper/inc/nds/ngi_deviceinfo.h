/**
 ******************************************************************
 *
 * @file ngi_deviceinfo.h
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#ifndef __NDS_NGI_DEVICEINFO_H__
#define __NDS_NGI_DEVICEINFO_H__

#ifdef __cplusplus
extern "C"
{
#endif

/**************************/
/*        Include         */
/**************************/

/* NGI headers */
#include <nds/ngi_common.h>

/***************************************************************************
 *			Defines
 ***************************************************************************/

#define NGI_DEVICEINFO_NAME_SIZE	(64U)


#define NGI_DEVICEINFO_STATUS		0xFB000000
/* #define NGI_DEVICEINFO_STATUS_*	(NGI_DEVICEINFO_STATUS | 0x01) */



typedef uint8_t	NGIDeviceInfoOUI[3];


typedef uint32_t NGIDeviceInfoUseStatus;

#define NGI_DEVICEINFO_USE_STATUS_IDLE			(0x00000001U)
#define NGI_DEVICEINFO_USE_STATUS_LAN_TRAFFIC		(0x00000002U)
#define NGI_DEVICEINFO_USE_STATUS_WAN_TRAFFIC		(0x00000004U)
#define NGI_DEVICEINFO_USE_STATUS_VOICE_CALL		(0x00000008U)


/***************************************************************************
 *			Enums
 ***************************************************************************/



/***************************************************************************
 *			Structures
 ***************************************************************************/


typedef struct 
{
	uint8_t		manufacturer[NGI_DEVICEINFO_NAME_SIZE];		/* The manufacturer of the CPE (human readable string). */
	NGIDeviceInfoOUI		manufacturerOUI;				/* Organizationally unique identifier of the device manufacturer on 24 bits. The value MUST be a valid OUI as defined in http://standards.ieee.org/faqs/OUI.html. */
	uint8_t		modelName[NGI_DEVICEINFO_NAME_SIZE];		/* Model name of the CPE (human readable string). */
	uint8_t		description[NGINAME_SIZE];					/* A full description of the CPE device (human readable string). */
	uint8_t		serialNumber[NGI_DEVICEINFO_NAME_SIZE];		/* Serial number of the CPE. */
	uint8_t		hardwareVersion[NGI_DEVICEINFO_NAME_SIZE];	/* A string identifying the particular CPE model and version. */
	uint8_t		softwareVersion[NGI_DEVICEINFO_NAME_SIZE];	/* A string identifying the software version currently installed in the CPE. To allow version comparisons, this element SHOULD be in the form of dot-delimited integers, where each successive integer represents a more minor category of variation. For example, 3.0.21 where the components mean: Major.Minor.Build. */
} NGIDeviceInfo;



/***************************************************************************
 *			Functions
 ***************************************************************************/
 
 
 
/* Retrieve the Device Information. */
typedef NGI_STATUS (*ngi_deviceinfo_get_info) (
							NGIDeviceInfo *const deviceInfo);

/* Read the time in seconds since the Network Gateway was last restarted. */
typedef NGI_STATUS (*ngi_deviceinfo_get_uptime) (
							NGITime *const uptime);

/* Read the current use status of the Network Gateway. */
typedef NGI_STATUS (*ngi_deviceinfo_get_use_status) (
							NGIDeviceInfoUseStatus *const useStatus);

typedef struct
{
	ngi_deviceinfo_get_info			get_info;
	ngi_deviceinfo_get_uptime		get_uptime;
	ngi_deviceinfo_get_use_status	get_use_status;
} NGIDeviceInfoVTable_v1;


#ifdef __cplusplus
};
#endif

#endif /* __NDS_NGI_DEVICEINFO_H__ */
