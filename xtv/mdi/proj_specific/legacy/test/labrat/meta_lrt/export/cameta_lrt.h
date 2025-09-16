/*===========================================================================*/
/** @mainpage cameta_lrt.h 
*
* @note This file contain functions which we'll call  instead of the function
*  of the mdi to solve the problem of accord with labarat as far as one is
*  concerned the verifier functions
*
*/
/*===========================================================================*/

#ifndef CAMETA_LRT_H
#define CAMETA_LRT_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "meta_def.h"
#include "ndstypes.h"
#include "ca_meta.h"
#include "meta_utl.h"
#include "meta_rpl.h"


/******************** GLOBAL FUNCTION PROTOTYPES *****************************/

/** @defgroup funcs Functions
 *
 * @{

 */

/*===========================================================================*/
/** @brief Init Verifier parameters
 *
 *  Define the method to be used for the ECMs in the recorded stream
 *
 *	@param[out]  MaxTagLen		    the maximum possible length for an ECM tag			
 *	@param[out]  MaxIndexLength		the maximum possible length for an ECM 
 *									indexing information
 *
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_GetIndexingScheme_Lrt (int *MaxTagLen,
                                  int *MaxIndexLength);

/*===========================================================================*/
/** @brief Request the Context Handle for a CA Component
 *
 *  The verifier calls this routine to obtain the Metadata context handle to
 *  be used in a subsequent call to CAMETA_AddCaComponent 
 *
 *	@param[in]   x_connection		The identifer of a data stream 
 *	@param[in]   operation			The type of CA operations with this context
 *	@param[in]   ecm_pid			The identifier of the current ECM stream 
 *									to be processed
 *
 *	@param[out]  context_handle		Metadata context handle 
 *
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_ReqCaComponentHandle_Lrt (NDS_ULONG	x_connection,
									 NDS_ULONG	operation,
									 NDS_USHORT ecm_pid,
									 NDS_ULONG *context_handle);

/*===========================================================================*/
/** @brief Announce an ECM Stream for a Context
 *
 *  The verifier calls this routine to inform the Metadata Indexer that
 * the verifier start processing a scrambled elementary stream using a specified
 *
 *	@param[in]  context_handle		Metadata context handle
 *	@param[in]  operation			The type of CA operations with this context
 *	@param[in]  ecm_pid				The identifier of the current ECM stream to
 *									be processed
 *
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_AddCaComponent_Lrt (	NDS_ULONG	context_handle,
								NDS_ULONG	operation,
								NDS_USHORT	ecm_pid);

/*===========================================================================*/
/** @brief Announce an Elementary Stream for a Context
 *
 *  The verifier calls this routine to inform the Metadata Indexer that
 *  the verifier start processing CA-related data.
 *
 *	@param[in]  context_handle		Metadata context handle
 *	@param[in]  es_pid				The identifier of the elementary stream
 *									that is scrambled using ecm_pid
 *	@param[in]  ecm_pid				The identifier of the current ECM stream
 *									to be processed
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_AddStreamComponent_Lrt (	NDS_ULONG	context_handle,
									NDS_USHORT	es_pid,
									NDS_USHORT	ecm_pid);

/*===========================================================================*/
/** @brief Remove an Elementary Stream for a Context
 *
 *  The verifier calls this routine to inform the Metadata Indexer that the
 *	verifier removed the scambled  elementary stream for processing
 *
 *	@param[in]  context_handle		Metadata context handle
 *	@param[in]  es_pid				The identifier of the elementary stream
 *									that is scrambled using ecm_pid
 *	@param[in]  ecm_pid				The identifier of the current ECM stream
 *									to be processed
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_RemoveStreamComponent_Lrt (	NDS_ULONG	context_handle,
										NDS_USHORT	es_pid,
										NDS_USHORT	ecm_pid);

/*===========================================================================*/
/** @brief Remove an ECM Stream for a Context
 *
 *  The Verifier calls this routine to instruct the Metadata Indexer that the
 *  Verifier has finished processing CA packets for the specified ECM stream.
 *
 *  @param[in]  context_handle	  Metadata context handle
 *	@param[in]  ecm_pid		The identifier of the ECM stream being processed
 *
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_RemoveCaComponent_Lrt(NDS_ULONG context_handle, NDS_USHORT ecm_pid);

/*===========================================================================*/
/** @brief Perform Control Function
 *
 *  This is a general-purpose function for the Verifier request to the
 *  Metadata Indexer. Additional request types may be added in the future
 *
 *	@param[in]  context_handle	Metadata context handle
 *	@param[in]  request_type	Identifies the nature of the request.
 *								Possible values:CAMETA_RET_CONVERTED
 *								This value returns a converted control packet.
 *
 *	@param[in]  request_params		The structure of the request parameters
 *
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_ControlFunction_Lrt (NDS_ULONG					 context_handle,
								NDS_ULONG					 request_type,
								const CAMETA_REQUEST_PARAMS *request_params);


/* obsolete functions, to be superceded by xxxxxx_ControlFunction above */
/*===========================================================================*/
/** @brief Store a Control Packet
 *
 *  Sends a control packet (PECM) to the Metadata Indexer to store for
 *  future use in playback.
 *
 *	@param[in]  context_handle				Metadata context handle
 *	@param[in]  control_packet				Pointer to buffer containing the
 *						data to be stored (up to 1024 bytes)
 *						{SIZEPARAM(control_packet_length) SIZECONST(UNDEFINED)}
 *	@param[in]  control_packet_length		Length of the data to be stored
 *	@param[in]  ecm_pid						The identifier of the current ECM
 *											stream to be processed
 *	@param[in]  ecm_polarity			    Indicates whether the packet is an
 *											odd or even control packet.
 *											Possible values for Bit 0:
 *											Bit 0	= 0	Even polarity
 *													= 1	Odd polarity
 *
 *	@param[in]  tag				Pointer to the byte array containing
 *	the tag of the packet. The tag is information that defines the position
 *  of the packet in the recorded stream. The tag was assigned by the driver
 *	when the packet arrived.{SIZEPARAM(tag_length) SIZECONST(8)}
 *
 *	@param[in]  tag_length		Length of the tag in bytes
 *	@param[in]  index_info		Pointer to the byte array containing indexing
 *								information. To retrieve this control packet,
 * the Verifier calls the function CAMETA_GetControlPacket with
 * the same indexing information.{SIZEPARAM(index_info_length) SIZECONST(8)}
 *	@param[in]  index_info_length				Length of the indexing data
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_StoreControlPacket_Lrt (	NDS_ULONG		context_handle,
									NDS_BYTE	   *control_packet,
									int				control_packet_length,
									NDS_USHORT		ecm_pid,
									NDS_BYTE		ecm_polarity,
									NDS_BYTE	   *tag,
									int				tag_length,
									NDS_BYTE	   *index_info,
									int				index_info_length);

/*===========================================================================*/
/** @brief Get a Control Packet
 *
 *  This routine retrieves a control packet (PECM) from the Metadata Indexer 
 *  during playback.
 *
 *	@param[in]  context_handle			Metadata context handle
 *	@param[in]  request_id				Identifier of this request as used in
 *										acknowledgement.
 *	@param[in]  ecm_pid					The identifier of the current ECM
 *										stream to be processed
 *	@param[in]  tag						Pointer to the byte array containing
 *  the tag of the packet. The tag is information that defines the position of
 *	the packet in the recorded stream. The tag was assigned by the driver when
 *	the packet arrived.{SIZEPARAM(tag_length) SIZECONST(8)}
 *	@param[in]  tag_length				Length of the tag in bytes
 *	@param[in]  index_info				Pointer to the byte array containing
 *	indexing information. To retrieve this control packet, the Verifier calls
 *	the function CAMETA_GetControlPacket with the same indexing information.
 *	{SIZEPARAM(index_info_length) SIZECONST(8)}
 *	@param[in]  index_info_length		Length of the indexing data
 *	@param[in]  request_type			Identifies the nature of the request.
 *						Possible values:	CAMETA_GET_FIRST
 *											CAMETA_GET_NEXT
 *											CAMETA_GET_PREVIOUS
 *											CAMETA_GET_BY_TAG
 *											CAMETA_GET_BY_INDEX
 *
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_GetControlPacket_Lrt (NDS_ULONG context_handle, NDS_ULONG request_id,
                             NDS_USHORT ecm_pid,
                             NDS_BYTE *tag, int tag_length,
                             NDS_BYTE *index_info, int index_info_length,
                             int request_type);

/*===========================================================================*/
/** @brief Informs the Metadata Indexer that the referenced control packet has
 *	 been processed by the CA system.
 *
 *	@param[in]  context_handle			 Metadata context handle
 *	@param[in]  ecm_pid					 The identifier of the current ECM
 *										 stream to be processed
 *	@param[in]  ecm_polarity			 Indicates whether the packet is an
 *										 odd or even control packet
 *	@param[in]  tag						 Pointer to the byte array containing
 *  the tag of the packet. The tag is information that defines the position of
 *  the packet in the recorded stream. The tag was assigned by the driver when
 *  the packet arrived.{SIZEPARAM(tag_length) SIZECONST(8)}
 *	@param[in]  tag_length				Length of the tag in bytes
 *	@param[in]  index_info				Pointer to the byte array containing
 *	indexing information {SIZEPARAM(index_info_length) SIZECONST(8)}
 *	@param[in]  index_info_length		Length of the indexing data
 *	@param[in]  cw_status				Status of the produced CW.
 *										Bit values represent the following:
 *										Bit 0	= 0	CW is invalid
 *												= 1	CW is valid 
 *										Bit 1-7	 	Reserved
 *
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_ControlPacketProcessed_Lrt (	NDS_ULONG		context_handle,
										NDS_USHORT		ecm_pid,
										NDS_BYTE		ecm_polarity,
										NDS_BYTE	   *tag,
										int				tag_length,
										NDS_BYTE	   *index_info,
										int				index_info_length,
										int				cw_status);

/* end of obsolete functions */

/*===========================================================================*/
/** @brief Resume sending Control Packets
 *  
 *  The Verifier calls this function to notify the Metadata Indexer that CA
 *	conditions have changed,such that the Metadata Indexer may resume
 *	sending control packets.This is necessary after the value CAMETA_NO_CW
 *	has been returned by the function METACA_ApplyCW
 *
 *	@param[in]  context_handle				Metadata context handle
 *
 *  @return CAMETA_OK , CAMETA_INVALID_PARAM if the request cannot be carried
 *
 */
/*===========================================================================*/
int CAMETA_SendControlPackets_Lrt (NDS_ULONG context_handle);


/** @} 
    * End of group belonging
    */
#endif /*H_CAMETA*/
