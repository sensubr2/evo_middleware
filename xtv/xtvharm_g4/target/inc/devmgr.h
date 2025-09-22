/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  XtvLite Driver Interface should be implemented by STB manufacturer
  to provide possibility to check STB compatibility with XTV system of NDS.
  It is simple, but provides basic XTV functionality.

  Created by Shlomi Rosenberg Jul 2003
  Changed by Peter Yastrebenetsky Jan 2005, ver G4

\*****************************************************************************/
#ifndef _DEVMGR_H_
#define _DEVMGR_H_


#include "lowleveltests.h"
#include "xt_t048.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#define NUM_DECODERS    (2)
#define NUM_TUNERS		(10)
#define NUM_XCONS		(NUM_DECODERS+NUM_TUNERS)

#define NUM_DEMUXES		(6)
#define INVALID_VAL		0xffff

/* Maximum number of allowed XConnections */
/*#define MAX_XCONNECTION_COUNT (NUM_DECODERS * NUM_TUNERS * NUM_DEMUXES)*/

/* Possible device manager actions */
typedef enum
{
	DEVMGR_ACTION_PLAYBACK,
	DEVMGR_ACTION_RECORD,
	DEVMGR_ACTION_LIVE
} DEVMGR_ACTION;

/* Possible device manager device types */
typedef enum
{
	DEVMGR_TYPE_DEMUX,
	DEVMGR_TYPE_SOURCE,
	DEVMGR_TYPE_DESTINATION
} DEVMGR_TYPE;

/* DEVMGR_DEVICE will be #define'd from the XTVLITE definition */
#define DEVMGR_DEVICE XL_DEV_TYPE

/* XConnection settings structure */
typedef struct _devmgr_xcon_settings{
    XCONNECTION xCon;
    XL_STREAM_CONFIG streamConfig;                   /* Stream configuration data */
    DEVMGR_ACTION actionType;                        /* Action to be performed by the XConnection */
    XL_XCON_DEVICE_CONFIG deviceConfig;              /* Devices confuguration */
    XH_PROGRAM_DESCRIPTOR programDescriptor;         /* Program Descriptor */
	LLT_CONNECTION_TYPE   lltConnectionType;         /* LLT_CONNECTION_TYPE */
} DEVMGR_XCON_SETTINGS;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS DEVMGR_Init		( void );
/*!<
	\Description:
  		Initialize the Device manager.

  	\Parameters:
		None.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS DEVMGR_AllocateXcon (XCONNECTION xCon, DEVMGR_ACTION actionType, XL_STREAM_CONFIG *xconSettings,
        XH_PROGRAM_DESCRIPTOR *progDescriptor,LLT_CONNECTION_TYPE  lltConnectionType);
/*!<
	\Description:
		Allocates a new xConnection resource in the device manager.

  	\Parameters:
        xCon        : Xconnection                              (IN)
        actionType  : Action to be performed                   (IN)
        xconSettings: Structure containing all the settings for the XConnection,
                      including demux, source device, target device, transport
                      type, transport mode and tuning parameters. (IN)
            If the source device is XL_DEVICE_FILE then the tuning parameters are not required.
        progDescriptor : Program SCIDs descriptor (IN)
		lltConnectionType:LLT_CONNECTION_TYPE asociated to this xCon

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS DEVMGR_FreeXcon		( 	XCONNECTION  	xCon );
/*!<
	\Description:
		Frees an allocated xConnection resource in the device manager.

  	\Parameters:
		xCon	  	: xConnection to free.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS DEVMGR_AttachDevice ( 	XCONNECTION  	xCon,
								DEVMGR_TYPE  	type,
								DEVMGR_DEVICE	device,
								XULONG		 	deviceNum
); /*!<
	\Description:
		Attaches a device to a xConnection in the device manager.

  	\Parameters:
		xCon	  	: xConnection to attach the device to.
		type	  	: type of device to attach.
		device	  	: device to attach.
		deviceNum  	: device number to attach.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS DEVMGR_DetachDevice ( 	XCONNECTION  	xCon,
								DEVMGR_TYPE  	type
); /*!<
	\Description:
		Attaches a device to a xConnection in the device manager.

  	\Parameters:
		xCon	  	: xConnection to detach the device from.
		type	  	: type of device to detach.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

XSTATUS DEVMGR_ValidateDemux(XULONG     demuxToUse );
/*!<
	\Description:
		returns a demux device to be used for an xConnection.

  	\Parameters:
		xCon	  	: xConnection to to get a demux for.
		demuxToUse 	: the demux to validate.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS DEVMGR_Display( void );
/*!<
	\Description:
		Displays the current device manager status.

  	\Parameters:
		None.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS DEVMGR_GetXConProgramDescriptor (XCONNECTION xCon, XH_PROGRAM_DESCRIPTOR *progDescriptor);
/*!<
	\Description:
        This function transfers the XH_PROGRAM_DESCRIPTOR structure associated with the XConnection.

  	\Parameters:
        xCon           - XConnection
        progDescriptor - Program descriptor containing information regarding the program under test.
	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
void DevMgrPrintVer( void );
/*!<
	\Description:
		Print the device manager version.

  	\Parameters:
		None.

	\Returns:
		None.
\*===========================================================================*/

XSTATUS DEVMGR_GetLLTConnectionType(XCONNECTION xCon,LLT_CONNECTION_TYPE* lltConnectionType);
/*!<
	\Description:
		finds the LLT_CONNECTION_TYPE   associated to xCon.

  	\Parameters:
		XCONNECTION xCon.
		LLT_CONNECTION_TYPE* lltConnectionType 
		LLT_CONNECTION_TYPE found associated to xCon will be assigned to * lltConnectionType

	\Returns:
		X_OK if able to find the LLT_CONNECTION_TYPE   associated to xCon 
		X_ERROR if not able to find the LLT_CONNECTION_TYPE   associated to xCon(xcon does not exist in the array of active xconnections)
\*===========================================================================*/



#endif
