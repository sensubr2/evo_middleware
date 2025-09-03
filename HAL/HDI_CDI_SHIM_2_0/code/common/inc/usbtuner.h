/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  Module to expose SHIM interfaces to MS to handle USB tuner calls
*  File Name           :  usbtuner.h
*  Author              :  Sivakumar Arumugam
*  Originated          :  11/01/2012
*
*  Description         :  USB Tuner Prototypes
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:   sivakumarar  $$Date:   Jan 11 2012 16:00:00  $
*
******************************************************************************/
/*CQ=>ULive01137969 - USB tuner support handling v3.06_CI_235*/
#ifndef __USB_TUNER_H__
#define __USB_TUNER_H__

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************
*Include files    
*****************************************************************************/
#include "nds/xusbtuner.h" /*usb tuner library  */ 
#include "xtvtypes.h" /*for XCONNECTION typedef  */

/*****************************************************************************
*Definitions    
******************************************************************************/

/** 
 * @brief A callback function to perform the data transfer operation.
 *
 * @param xcon the xcon that represents this USBTuner connection
 * @param chunkListId the 			ID of the incoming chunklist
 * @param numChunks number of chunks in the chunklist
 * @param chunkList pointer to an array of chunk descriptors of length numChunks
 */
typedef void  (*MS_USBTUNER_DATA_READY_CALLBACK)(XCONNECTION 		 xcon,
                                                                					    uint32_t 			 chunkListId,
                                                                					    uint32_t 			 numChunks,
                                                                					    XUSBTunerChunkDescriptor 	*chunkList);



/***************************************************************************** 
*Function prototypes    
*****************************************************************************/

/** 
 * @brief Get the ts buffer size. will be used to set the ts buffer size. 
 *
 * @param xcon the xcon that represents this USBTuner connection
 * @param tsBufferSize out param in which the buffersize will be set
 * 
 * @return 0 on success, -1 on failure with errno as specified in the USB tuner specification
 */
int USBTuner_GetBufferSize(XCONNECTION xcon, uint32_t *tsBufferSize);

/** 
 * @brief Configurs the USBTuner tuner library for data transfer
 *
 * @param xcon the xcon that represents this USBTuner connection
 * @param alignment memory alignment needed for destination device for each chunk
 * @param tsBuffer a pointer to the start of the ts buffer
 * @param dataReadyCallback a pointer to the MS callback that handles the data transfer
 * @param jitter maximum value in msec on the jitter present on the data
 * @return 0 on success, -1 on failure with errno as specified in the USB tuner specification
 */
int USBTuner_Configure(XCONNECTION 			xcon,
		  uint32_t                	alignment,
		  void*                   	tsBuffer,
		  MS_USBTUNER_DATA_READY_CALLBACK  	dataReadyCallback,
		  uint32_t*               	jitter);



/** 
 * @brief A callback function to perform the data transfer operation.
 *
 * @param fd the fd that represents this USBTuner connection
 * @param chunkListId the 			ID of the incoming chunklist
 * @param numChunks number of chunks in the chunklist
 * @param chunkList pointer to an array of chunk descriptors of length numChunks
 */
void USBTuner_data_ready(int fd,uint32_t chunkListID,uint32_t numChunks,XUSBTunerChunkDescriptor *chunkList);

/** 
 * @brief Release the resources associated with the specified chunk list
 *
 * @param xcon the xcon that represents this USBTuner connection
 * @param chunkListID The chunk list id identifying the chunklist that was consumed. 
 */
void USBTuner_TransferComplete(XCONNECTION 	xcon,
			  uint32_t  	chunkListID);

/** 
 * @brief Stop transferring data from the usb device
 *
 * @param xcon the xcon that represents this USBTuner connection
 */
void USBTuner_Stop(XCONNECTION xcon);

#ifdef __cplusplus
}
#endif


#endif /* __USB_TUNER_H__*/


