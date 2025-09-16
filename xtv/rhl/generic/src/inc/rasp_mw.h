/*===========================================================================*/
/** @mainpage  rasp_mw.h -- RASP High Level Component porting include file
 *
 * This file contains APIs from the RASP High Level component to the middleware.
 *
 * Copyright (C) 2000 NDS.  All rights reserved
 *
 * @author Stephane Khelifi
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/


#include "rasp_hil.h"

/******************** TYPE DEFINITIONS ****************************************/

#define DEVICE_DEMUX_REMUX              0
#define DEVICE_DEMUX_RASP               1

/** @defgroup enums  Enumerations
 *
 * @{
 */

/** @brief */
 
typedef enum _MW_NOTIFY_MSG
{
	INIT_FAILED,   /*!< @brief  */
	INIT_SUCCEED   /*!< @brief  */
}MW_NOTIFY_MSG;

 
/** @} 
    * End of group belonging
    */

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/******************************************************************************
 From the porting layer to Rasp High 
*******************************************************************************/

/*
	The MwRaspReqOwnership returns -1 in case of failure, otherwise it returns the device ID 
	which has been allocated.
*/

/*===========================================================================*/
/** @brief This function is called by the porting layer to inform the RASP high level
 *  that it got or not ownership of the requested device.
 *
 *  @param[in]  raspHighConHandle	rasp high context handle
 *
 *  @param[in]	device			    The device
 *
 *  @param[in]  allocatedDeviceId   
 *
 *  @return 	X_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS MwRaspReqOwnership (RASP_HIGH_CONTEXT	raspHighConHandle,
							int                 device,
						    XULONG              allocatedDeviceId);

/*===========================================================================*/
/** @brief This function is called by the porting layer to use the function of
 *  the RASP high level for debug printing.
 *
 *  @param[in]  notifyId            notification ID, indicating the severity level
 *
 *  @param[in]	raspHighConHandle	rasp high context handle
 *
 *  @param[in]	formatString		standard C formatting string
 *
 *  @param[in]  ...					arguments to be formatted
 *
 *  @return 	X_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS MwRaspPrint(RHI_NOTIFY_ID               notifyId,
					RASP_HIGH_CONTEXT	        raspHighConHandle,
					const char			        *formatString, ...);

/*===========================================================================*/
/** @brief This function is called by one of the wrapper to the device manager if
 *  something occured. For the moment the only use is to notify if the init
 *  process succeed or not.
 *
 *  @param[in]  raspHighConHandle	rasp high context handle
 *
 *  @param[in]	msg                 the notification
 *
 *  @return 	X_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS MwRaspNotify(RASP_HIGH_CONTEXT	    raspHighConHandle,
					 MW_NOTIFY_MSG			msg);


/*******************************************************************************
 From Rasp High to the porting layer
********************************************************************************/

/*===========================================================================*/
/** @brief Doesn't perform anything at init time.
 *
 *  @return 	X_OK if successful,
 *
 */
/*===========================================================================*/
XSTATUS RaspMwInit(void);

/*===========================================================================*/
/** @brief Request ownership of a device.
 *
 * Called by the Rasp high to request ownership of a specific device (up to now
 * it's rasp device only).
 *
 *  @param[in]  connectionHandle	XConnection
 *
 *  @param[in]	raspHighConHandle	rasp high context handle
 *
 *  @param[in]	device,				The device
 *				
 *  @param[in]	deviceId			The ID device
 *
 *  @return 	X_OK  if succeed. Otherwise, call to the callback of the Rasp high
 *				to notify on the failure 
 *
 */
/*===========================================================================*/
XSTATUS RaspMwGetDeviceOwnership (XCONNECTION			connectionHandle,
								  RASP_HIGH_CONTEXT	    raspHighConHandle,
								  int                   device,
								  XULONG                deviceId);

/*===========================================================================*/
/** @brief Request info about the specified device.
 *
 *  Called by the Rasp high to get information (device ID, device name) 
 *  about a specified device. 
 *
 *  @param[in]  connectionHandle	XConnection
 *
 *  @param[in]	raspHighConHandle	rasp high context handle
 *
 *  @param[in]	device,				The device
 *				
 *  @param[out]	pdeviceId			The device ID
 *				
 *  @param[out]	pdeviceName			The device name
 *
 *  @return 	if succeed X_OK, Otherwise X_ERROR. 
 *
 */
/*===========================================================================*/
XSTATUS RaspMwGetDeviceInfo      (XCONNECTION			connectionHandle,
								  RASP_HIGH_CONTEXT	    raspHighConHandle,
								  int                   device,
								  XULONG                *pdeviceId,
								  char                  *pdeviceName);

/*===========================================================================*/
/** @brief Release ownership of a device.
 *
 * Called by the Rasp high to release an ownership of a specific device (up to now
 * it's rasp device only).
 *
 *  @param[in]  connectionHandle	XConnection
 *
 *  @param[in]	raspHighConHandle	rasp high context handle
 *
 *  @param[in]	device,				The device
 *				
 *  @param[out]	deviceId			The ID device
 *
 *  @return 	 X_OK if succeed, X_ERROR Otherwise. 
 *
 */
/*===========================================================================*/
XSTATUS RaspMwReleaseDevice (XCONNECTION                 connectionHandle,
							 RASP_HIGH_CONTEXT			 raspHighConHandle,
							 int                         device,
							 XULONG                      deviceId);


/** @} 
    * End of group belonging
    */
