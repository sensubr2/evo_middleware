/*****************************************************************************\
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: API to msd high
\*****************************************************************************/


#ifndef _MSD_HIGH_H
#define _MSD_HIGH_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* TBD: remove path once this header file is linked into from nds/include */
#include "multiple_storage_device.h"
#include "xsector.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/** @brief If the driver to which the requested device is associated has registered
			the Open callback, than the call is delegated to the callback.
			Otherwise, the MSD calculates the information needed. 

     @param [in] deviceId Device Identifier. Has to be a registered device. 
     @param [out] pInfo Information on the device. 

	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
*/
PUBFUNC XSTATUS MSD_HIGH_Open(MSD_DEVICE_ID deviceId, XHddLow_DRIVE_INFO* pInfo);

/** @brief Directs a read call to the relevant driver. Returns an error if function is not registered.

     @param [in] deviceId Device Identifier
     @param [in] lba  See definition of #XHddLowRead.
     @param [in] buffer  See definition of #XHddLowRead.
     @param [in] count See definition of #XHddLowRead.
	
      @return XSTATUS (See definition of #XHddLowRead)
*/
PUBFUNC XSTATUS MSD_HIGH_Read(MSD_DEVICE_ID deviceId, XSECTOR lba, void *buffer, XUSHORT count);

/** @brief Directs a write call to the relevant driver. Returns an error if function is not registered.

     @param [in] deviceId Device Identifier
     @param [in] lba See definition of #XHddLowWrite.
     @param [in] buffer See definition of #XHddLowWrite.
     @param [in] count See definition of #XHddLowWrite.

      @return XSTATUS (See definition of #XHddLowWrite)
*/
PUBFUNC XSTATUS MSD_HIGH_Write(MSD_DEVICE_ID deviceId, XSECTOR lba, void *buffer, XUSHORT count);

/** @brief Directs a call to get serial number to the relevant driver. If the GetSerialNumber callback was 
not registered, the function returns X_OK without performing any operation.

	@param [in] deviceId Device Identifier
	@param [out] See definition of #XHddLowGetSerialNumber

	@return XSTATUS (See definition of #XHddLowGetSerialNumber)
*/
PUBFUNC XSTATUS MSD_HIGH_GetSerialNumber(MSD_DEVICE_ID deviceId, char * serialNumber);

/** @brief Directs a call to flush the data to the relevant driver. If the Flush callback was 
			not registered, the function returns X_OK without performing any operation.

	@param [in] deviceId Device Identifier

	@return XSTATUS (See definition of #XHddLowFlush)
*/
PUBFUNC XSTATUS MSD_HIGH_Flush(MSD_DEVICE_ID deviceId); 

/** @brief Converts a System Device Identifier (the identifier that was 
passed from the device manager) to a MSD_DEVICE_ID which is identified by the MSD.

     @param [in] strDeviceId String Device Identifier
     @param [out] pDeviceId Integer Device Identifier 

	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
*/
PUBFUNC XSTATUS MSD_HIGH_GetIdFromString(char *strDeviceId, MSD_DEVICE_ID *pDeviceId);

/*  @returns the name of the internal device in this system

	@param [out] deviceName the name of the internal device in the system
	@param [in]  buffer_size the size of the buffer of which to return the size.
*/
PUBFUNC	void MSD_HIGH_GetInternalDeviceName(char * deviceName, unsigned long buffer_size);


/*  @brief Directs a ExecATACommand call to the relevant driver. Returns an error if function is not registered.

    @param [in] deviceId Device Identifier
    @param [in,out] pATACmd See definition of #XHddLowExecATACommand
    @param [in] pBuf  See definition of #XHddLowExecATACommand
    @param [in] BufSize   See definition of #XHddLowExecATACommand
    @param [out] pResultSize See definition of #XHddLowExecATACommand
    @param [in] pcb See definition of #XHddLowExecATACommand

	@return XSTATUS  (See definition of #XHddLowExecATACommand)
*/
PUBFUNC	XSTATUS MSD_HIGH_ExecATACommand(MSD_DEVICE_ID deviceId, XHDDLOW_ATA_CMD *  pATACmd, 
                char * pBuf, unsigned int BufSize, unsigned int * pResultSize, XHddLow_ATA_finished_cb_ptr pcb);

#endif  /* _MSD_HIGH_H */
