#ifndef METACA_LRT_H
#define METACA_LRT_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_rpl.h"
#include "ndstypes.h"
#include "ca_meta.h"


/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief This is a general-purpose function for the Metadata Indexer request
 * to the Verifier. Additional request types may be added in the future.
 *
 *	  @param[in]  context_handle	Metadata context handle
 *	  @param[in]  request_type		Identifies the nature of the request. 
 *							Possible values:
 *							METACA_CONVERT_CP
 *							This value requests conversion of a control
 *							packet by the Verifier for long-term storage. 
 *
 *	  @param[in]  request_params	The structure of the request parameters
 *
 *    @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
/*===========================================================================*/
int METACA_ControlFunction_Lrt (NDS_ULONG					  context_handle,
								NDS_ULONG					  request_type,
								const CAMETA_REQUEST_PARAMS  *request_params);

/*===========================================================================*/
/** @brief This routine is an acknowledgement function for the control packet
 * (PECM) retrieval function. The Metadata Indexer calls this routine when data
 * required by CAMETA_GetControlPacket is ready.
 *
 *	 @param[in]  context_handle		Metadata context handle
 *	 @param[in]  request_id    		Identifier of this request as
 *										used in acknowledgement.
 *	 @param[in]  request_status		Status of the request.
 *   Possible values are: CAMETA_OK	Required data is ready.
 *						(all other values)	No data is available. 
 *						For a list of possible values of this parameter,
 *						see return values of function CAMETA_GetControlPacket 
 *	 @param[in]  control_packet				Pointer to buffer containing
 *    the PECM to be processed (up to 1024 bytes)
 *	  {SIZEPARAM(control_packet_length) SIZECONST(UNDEFINED)}
 *	 @param[in]  control_packet_length	   Length of the retrieved data
 *	 @param[in]  ecm_pid				   The identifier of the current
 *										   ECM stream to be processed
 *	 @param[in]  ecm_polarity			   Indicates whether the packet
 *										   is an odd or even control packet
 *	 @param[in]  tag					   Pointer to the byte array containing
 *	the tag of the packet. The tag is information that defines the position of
 *	the packet in the recorded stream.The tag was assigned by the driver when
 *  the packet arrived.{SIZEPARAM(tag_length) SIZECONST(8)}
 *	 @param[in]  tag_length					Length of the tag in bytes
 *	 @param[in]  index_info				   	Pointer to the byte array
 *  containing indexing information {SIZEPARAM(index_info_length) SIZECONST(8)}
 *	  @param[in]  index_info_length				Length of the indexing data
 *
 *    @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
/*===========================================================================*/
int METACA_ControlPacketReady_Lrt (	NDS_ULONG	context_handle,
									NDS_ULONG	request_id,
									NDS_ULONG	request_status,
									NDS_BYTE   *control_packet,
									int			control_packet_length,
									NDS_USHORT  ecm_pid,
									NDS_BYTE	ecm_polarity,
									NDS_BYTE   *tag,
									int			tag_length,
									NDS_BYTE   *index_info,
									int			index_info_length);

/*===========================================================================*/
/** @brief This routine requests the Verifier to process a control packet and
 * prepare the control word.
 *
 *	@param[in]  context_handle				Metadata context handle
 *	@param[in]  control_packet				Pointer to buffer containing
 *	the PECM to be processed (up to 1024 bytes)
 *  {SIZEPARAM(control_packet_length) SIZECONST(UNDEFINED)}
 *	@param[in]  control_packet_length		Length of the retrieved data
 *	@param[in]  ecm_pid						The identifier of the current
 *											ECM stream to be processed
 *	@param[in]  ecm_polarity				Indicates whether the packet is
 *											an odd or even control packet
 *	@param[in]  tag							Pointer to the byte array
 *  containing the tag of the packet. The tag is information that defines the
 *  position of the packet in the recorded stream. The tag was assigned by the
 *  driver when the packet arrived.{SIZEPARAM(tag_length) SIZECONST(8)}
 *	@param[in]  tag_length					Length of the tag in bytes
 *	@param[in]  index_info				   	Pointer to the byte array
 *	containing indexing information {SIZEPARAM(index_info_length) SIZECONST(8)}
 *	@param[in]  index_info_length				Length of the indexing data
 *
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
/*===========================================================================*/
int METACA_PrepareCW_Lrt (	NDS_ULONG	context_handle,
							NDS_BYTE   *control_packet,
							int			control_packet_length,
							NDS_USHORT	ecm_pid,
							NDS_BYTE	ecm_polarity,
							NDS_BYTE   *tag, 
							int			tag_length,
							NDS_BYTE   *index_info, 
							int			index_info_length);

/*===========================================================================*/
/** @brief The Metadata Indexer calls this routine to request the Verifier to process a control packet, and to use the resulting control word for descrambling.
 *	This function is generally called after the function METACA_PrepareCW .
 *  If the function returns a value of CAMETA_NO_CW, the Metadata Indexer sends no more control packets for this context
 *	until the Verifier calls the function CAMETA_SendControlPackets (section 8.4), or there is a change in playback speed or direction.
 *	
 *
 *	  @param[in]  context_handle				Metadata context handle
 *	  @param[in]  control_packet				Pointer to buffer containing the PECM to be processed (up to 1024 bytes){SIZEPARAM(control_packet_length) SIZECONST(UNDEFINED)}
 *	  @param[in]  control_packet_length			Length of the retrieved data
 *	  @param[in]  ecm_pid						The identifier of the current ECM stream to be processed
 *	  @param[in]  ecm_polarity					Indicates whether the packet is an odd or even control packet
 *	  @param[in]  tag							Pointer to the byte array containing the tag of the packet. The tag is information that defines the position of the packet in the recorded stream. 
 *												The tag was assigned by the driver when the packet arrived.{SIZEPARAM(tag_length) SIZECONST(8)}
 *	  @param[in]  tag_length					Length of the tag in bytes
 *	  @param[in]  index_info				   	Pointer to the byte array containing indexing information {SIZEPARAM(index_info_length) SIZECONST(8)}
 *	  @param[in]  index_info_length				Length of the indexing data
 *	  @param[in]  process_if_not_ready			This flag controls the processing of the control packet. If the flag is not set (=0), the Verifier returns an error code if control packet
 *												has not yet been processed. If the flag is set (=1) and the control packet has not yet been processed, the Verifier will process 
 *												the control packet and produce and send the CW as necessary.
 *    @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
/*===========================================================================*/

int METACA_ApplyCW_Lrt (	NDS_ULONG	context_handle,
							NDS_BYTE   *control_packet,
							int			control_packet_length,
							NDS_USHORT	ecm_pid,
							NDS_BYTE	ecm_polarity,
							NDS_BYTE   *tag,
							int			tag_length,
							NDS_BYTE   *index_info,
							int			index_info_length,
							int			process_if_not_ready);

/*===========================================================================*/
/** @brief The Metadata Indexer calls this routine at the start of every
 * recording,regardless of whether the Verifier will be processing CA
 * information in the stream being recorded.The Verifier returns
 * recording-related data that it will need at playback time.
 * This data is stored by the Metadata Indexer. 
 *
 * @param[in]  x_connection		The identifier of the data stream
 *								containing CA related packets	
 * @param[in]  context_handle	Metadata context handle
 * @param[out]  data		 Buffer for the recording-related data to be stored 
 *							 by the Metadata Indexer{SIZECONST(UNDEFINED)}
 * @param[out]  data_length		Length in bytes of the recording-related data,
 *								or value = 0 if no data is to be stored.
 * @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
/*===========================================================================*/

int METACA_RecordGetFixedData_Lrt  (NDS_ULONG    x_connection,
									NDS_ULONG	 context_handle,
									NDS_BYTE    *data,
									int			*data_length);

/*===========================================================================*/
/** @brief The Metadata Indexer calls this routine at the start of every 
 *  playback, passing the recording-related data that was saved at the
 *	time of recording 
 *
 * @param[in]  x_connection	    The identifier of the data stream containing
 *								CA related packets
 * @param[in]  context_handle	Metadata context handle
 * @param[in]  data				Buffer for the recording-related data to be
 * stored by the Metadata Indexer{SIZEPARAM(data_length) SIZECONST(UNDEFINED)}
 * @param[in]  data_length		Length in bytes of the recording-related data,
 * or value = 0 if no data is to be stored.
 * @param[in]  tag				Pointer to the byte array containing the tag
 * of the data. The tag is information that defines the position in the
 * recorded stream for which the data was saved.
 *{SIZEPARAM(tag_length) SIZECONST(UNDEFINED)}
 * @param[in]  tag_length		Length of the tag in bytes
 *
 *    @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
/*===========================================================================*/
int METACA_PlayGiveFixedData_Lrt (	NDS_ULONG	x_connection,
									NDS_ULONG	context_handle,
									NDS_BYTE   *data,
									int			data_length,
									NDS_BYTE   *tag,
									int			tag_length);

/*===========================================================================*/
/** @brief CAMETA_ExtendedControlFunction
*	Called By: Verifier
*	Description: A response to METACA_ExtendedControlFunction, returning the PECM.
*	In Parameter:
* @param[in]	context_handle - Unique handle of metadata context.
* @param[in]	request_type - Identifies the nature of the request.
* @param[in]	request_params {SIZEPARAM(request_params_length) SIZECONST(UNDEFINED)}
* @param[in]	request_params_length
* @param[in]	additional_descriptors {SIZEPARAM(additional_descriptors_length) SIZECONST(UNDEFINED)}
* @param[in]	additional_descriptors_length - The length of additional_descriptors
*
*    @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
*
/*===========================================================================*/
int METACA_ExtendedControlFunction_Lrt(unsigned long			context_handle, 
								       unsigned long			request_type,
								       void						*request_params,
								       NDS_ULONG				request_params_length,
								       unsigned char			*additional_descriptors,
								       unsigned long			additional_descriptors_length);

/** @} 
    * End of group belonging
    */
#endif /*H_METACA_LRT*/
