/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef NSK2HDI_TEST_H_
#define NSK2HDI_TEST_H_

/**
* @mainpage NSK2 API - HDI CA TEST API for NSK2 Chips
*
* @author Reuben Sumner, Julia Rabinovich
* @date 28/06/2011
* @version 4.01
*
* @file nsk2hdi_test.h

* @brief NSK2 API - HDI Test API for NSK2 Chips

* This file contains the definitions and functions of the NSK2 Test supplement 
*
*/

#include "ndstypes.h"
#include "nsk2hdi.h"

/**
* @addtogroup NSK2HDI_TEST_COMMON Common definitions
* @{
*/
/**
* @addtogroup NSK2HDI_TEST_TYPEDEFS Typedefs
* @{
*/
/*!< @brief CmChannel Group Configuration */ 
typedef struct  
{
    NDS_UBYTE   *desc;         	/*!< @brief pointer to the list of descriptors carrying the CmChannel Group device information */ 
    NDS_ULONG   desc_size;      /*!< @brief size of the descriptor list */ 
}NSK2HDI_TEST_CM_CHANNEL_GROUP;

/** @}
* End of NSK2HDI_TEST_TYPEDEFS group belonging
*/
/**
* @addtogroup NSK2HDI_XCONNECTION_DESC X_connection descriptors
* @{
*/
#define NSK2HDI_TEST_SOURCE_DESC_TAG   0x01U /*!< @brief specifies the x-connection content source */
/** @}
* End of NSK2HDI_XCONNECTION_DESC group belonging
*/

/**
* @addtogroup NSK2HDI_XCONNETCION_SOURCES X_connection sources
* @{
*/
#define NSK2HDI_TEST_PACKET_SOURCE      0x01/*!< @brief manually injected packets */
#define NSK2HDI_TEST_DEFAULT_SOURCE     0x02/*!< @brief default source */
/** @}
* End of NSK2HDI_XCONNETCION_SOURCES group belonging
*/

/**
* @addtogroup NSK2HDI_PACKET_VALIDITY Output packet validity flags
* @{
*/
#define NSK2HDI_TEST_UPPERPACKET_VALID      0x01U /*!< @brief if set, the upper output packet is valid */
#define NSK2HDI_TEST_LOWERPACKET_VALID      0x02U /*!< @brief if set, the lower output packet is valid */
/** @}
* End of NSK2HDI_PACKET_VALIDITY group belonging
*/


/**
* @addtogroup NSK2HDI_STREAM_TYPES Elementary stream types
* @{
*/
#define NSK2HDI_TEST_AUDIO_STREAM_TYPE  0x01/*!< @brief audio elementary stream */
#define NSK2HDI_TEST_VIDEO_STREAM_TYPE  0x02/*!< @brief video elementary stream */
#define NSK2HDI_TEST_PCR_STREAM_TYPE    0x03/*!< @brief PCR elementary stream */
#define NSK2HDI_TEST_DATA_STREAM_TYPE   0x04/*!< @brief data elementary stream */
/** @}
* End of NSK2HDI_STREAM_TYPES group belonging
*/
/** @}
* End of NSK2HDI_TEST_COMMON group belonging
*/

/** 
** @addtogroup NSK2HDI_TEST_FUNC Test Functions
** @{
*/
/*===========================================================================*/
/** @brief Allocates  an x_connection.

@param[in] CmChannelTable_handle - a handle to the opened CmChannel Table device.
@param[in] desc_size - Size of the buffer carrying the descriptors. See \ref NSK2HDI_XCONNECTION_DESC for the list of the possible values.
@param[in] desc - Buffer carrying the descriptors. Should contain #NSK2HDI_TEST_SOURCE_DESC_TAG descriptor.
@param[out] xconn - pointer to the variable receiving the x_connection value

@retval #NSK2HDI_STATUS_OK if the request was completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/

NSK2HDI_STATUS NSK2HDI_Test_AllocateXConnection(
                                                NSK2HDI_HANDLE   	CmChannelTable_handle,
                                                NDS_ULONG	        desc_size,
                                                NDS_UBYTE	        *desc,
                                                NDS_ULONG           *xconn
                                                );


/*===========================================================================*/
/** @brief De-allocates previously allocated x_connection.
  
@param[in] xconn - the x_connection value

@retval #NSK2HDI_STATUS_OK if the request was completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/

NSK2HDI_STATUS NSK2HDI_Test_DeallocateXConnection(
                                                    NDS_ULONG        xconn
                                                 );



/*===========================================================================*/
/** @brief Request to add a stream for processing within the specified x-connection.

@param[in] xconn - the x_connection value
@param[in] es_pid - the elementary stream PID requested for processing within the selected x_connection
@param[in] es_type - the type of the elementary stream requested for processing within the selected x_connection. Can be set to one of the \ref NSK2HDI_STREAM_TYPES. 
                     The PCR stream should be added prior to any other streams.
@retval #NSK2HDI_STATUS_OK if the request was completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS NSK2HDI_Test_AddStreamToXConnection(
                                                   NDS_ULONG xconn, 
                                                   NDS_USHORT es_pid,
                                                   NDS_UBYTE  es_type
                                                   );

/*===========================================================================*/
/** @brief Request to remove an elementary stream from the x-connection.

@param[in] xconn - the x_connection value
@param[in] es_pid - the elementary stream PID that should be stopped processing within the selected x_connection

@retval #NSK2HDI_STATUS_OK if the request was completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/

NSK2HDI_STATUS NSK2HDI_Test_RemoveStreamFromXConnection(
                                                        NDS_ULONG xconn, 
                                                        NDS_USHORT es_pid
                                                        );


/*===========================================================================*/
/** @brief Request to process a single packet for the specified CmChannel.

@param[in] xconn - the x_connection value
@param[in] input_paket - pointer to the buffer containing the input packet
@param[out] output_lower_packet - pointer to the buffer receiving the lower output packet
@param[out] output_upper_packet - pointer to the buffer receiving the upper output packet
@param[out] output_packets_validity - a bitmap field signaling the validity of the output packets. See \ref NSK2HDI_PACKET_VALIDITY for possible values

@retval #NSK2HDI_STATUS_OK if the request was completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS NSK2HDI_Test_ProcessSinglePacket(
                                                    NDS_ULONG       xconn,
                                                    const NDS_UBYTE *input_paket,
                                                    NDS_UBYTE       *output_lower_packet,
                                                    NDS_UBYTE       *output_upper_packet,
                                                    NDS_ULONG       *output_packets_validity                                                        
                                                    );

/*===========================================================================*/
/** @brief Request to configure the division of the CmChannelTable into a number of the CmChannel Groups.

@param[in] CmChannelTable_handle - a handle to the opened CmChannel Table device.
@param[in] group_num - number of the requested CmChannel Groups
@param[in] group - array containing the configuration information for each of the requested CmChannel Groups

@retval #NSK2HDI_STATUS_OK if the request was completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS NSK2HDI_Test_CmChannelTable_SetProfile(
                                                NSK2HDI_HANDLE             CmChannelTable_handle,
                                                NDS_ULONG                  group_num,
                                                NSK2HDI_TEST_CM_CHANNEL_GROUP  *group
                                                );





/** @}
* End of NSK2HDI_TEST_FUNC group belonging
*/

#endif /*NSK2HDI_TEST_H_*/
