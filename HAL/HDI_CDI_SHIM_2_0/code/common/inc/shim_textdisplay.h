/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name             :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name                  :  shim_textdisplay.h
 *  Author                      :  
 *  Originated                 :  20/July/2009
 *
 *  Description                :  Support for Front Panel Text Display Device (VFD/LCD)
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Sridhar Gaddam  $$Date:   July 20 2009 12:00:00  $
 *******************************************************************************/

/******************************************************************************
 *  Variable declaration - SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
 *******************************************************************************/
/*CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=>ULive00893247 - Compilation Error seen in FP_TEXT_DISPLAY_CLEAR Ioctl call, when compiled in debug mode -v1.90 */

#ifndef _SHIM_TEXTDISPLAY_H
#define _SHIM_TEXTDISPLAY_H 

#include "hdidebug.h"

#include <stdio.h>    /* for CDI debugging */
#include <string.h>   /* memset() */

#include <errno.h>    /* allow access to the errno variable */
#include <fcntl.h>    /* OPEN() O_RDONLY etc */
#include <unistd.h>   /* CLOSE() */
#include <stropts.h>  /* IOCTL() */
#include <stdint.h>   /* uint32_t typedefs etc */
#include <stdbool.h>  /* bool_t */
#include <poll.h>

#include "type.h"
#include "hditype.h"
#include "hdisys.h"

#include "hdiusrio.h"
#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
#include "fptextdisplay.h"


#define TEXT_DISPLAY_HARDWARE_VERSION 1
#define MAX_FP_TEXTDISPLAY_PANELS 1

typedef struct 
{
    HDI_CHARSET hdiCharSet;
    UBYTE cdiDeviceCharMap;
    UBYTE blankCharacter;
    UBYTE valueInmap[256];
}MAPPING;

typedef struct char_map
{
	MAPPING map;
	struct char_map *next;
}CHAR_MAP;

typedef enum fp_text_display_state
{
	FP_TEXTDISPLAY_CLOSED=0,
		FP_TEXTDISPLAY_OPENED,
		FP_TEXTDISPLAY_CONFIGURED
}FP_TEXTDISPLAY_STATE;

typedef struct _shim_userio_fptextdisplay_device
{
	int fd;                                                                        /* fd returned on opening the device */
      FPTextDisplayCapsV0 caps;                                         /* Device Capabilities */
	FP_TEXTDISPLAY_STATE      state;                               /* Current state of the device */
	UBYTE                     configuredCharacterMap;   /* The character map to which the device is configured */
	BOOLEAN                   bIsDisabled;                     /* If the device is disabled or not */
	CHAR_MAP                 *pCharMapHead;               /* The list of character mappings available for the device */
	FPTextDisplayRow         *rows;
} SHIM_USERIO_FPTEXTDISPLAY_DEVICE;

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
CHAR_MAP *AllocateAndAppendNewCharacterMapNode();
HDI_STATUS SHIMCreateCharMapDatabase(FILE *fd,HDI_CHARSET hdiCharSet,int cdiCharMap, CHAR_MAP *pMap);
HDI_STATUS SHIMReadCharacterMapConfiguration(void);
HDI_STATUS SHIMReturnSupportedCharacterSets(ULONG *supportedCharSets);
HDI_STATUS SHIMOpenTextDisplayDevice(void);
HDI_STATUS SHIMCloseTextDisplayDevice(void);
HDI_STATUS SHIMControlTextDisplayDevice(BOOLEAN bDisable);
HDI_STATUS SHIMReturnCharacterMapOfHDICharset(HDI_CHARSET charset,MAPPING **map);
HDI_STATUS SHIMMapStdCharsToDeviceSupportedChars(FP_TEXT *fp_text_p, MAPPING *map);
HDI_STATUS FreeCharacterMapList(void);

#endif /* SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT */

#endif /* _SHIM_TEXTDISPLAY_H */

