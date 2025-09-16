/*===========================================================================*/
/** @mainpage meta_lrt.h 
*
* @note This file contain functions which we'll call  instead of the function
* of the mdi to solve the problem of accord with labarat
*/
/*===========================================================================*/

#ifndef META_LRT_H
#define META_LRT_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_rpl.h"


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*===========================================================================*/
/** @defgroup funcs Functions
 *
 * @{

 */

/*===========================================================================*/


/** @defgroup funcs Functions
 *
 * @{
 */


/*===========================================================================*/
/** @brief This function iterate the packet number according to bite rate
 * 5Mb/sec. We use it to iterate only PECM events.
 *  
 *
 *  @param[in]  hopPacket				    time to hop to synchronize
 *
 *  @param[in]  lastPacket				    The last packet before update
 *
 *  @param[in]  lastTime				    The last time before update
 *
 *  @param[out]  updatedLastPacket			The updated packet
 *
 *  @param[out]  updatedTime				The updated time
 *
 *  @param[out] pPacketNumber				packet number {SIZECONST(8)}
 *
 *  @return none
 */
/*===========================================================================*/
void MetaLrtPacketNumberPlusOffsetForPECM   (META_PACKET_NUM  hopPacket,
											 XULONG           lastPacket,
											 XULONG           lastTime,											 
											 XULONG           *updatedLastPacket,
											 XULONG           *updatedTime,
											 NDS_BYTE   	 *pPacketNumber);

/*===========================================================================*/
/** @brief This function  the packet number to NDS_BYTE type.
 *  
 *
 *  @param[in]  packetNumberToConvert		packet number before
 *  @param[out] pPacketNumber				packet number after {SIZECONST(8)}
 *
 *  @return none
 */
/*===========================================================================*/
void MetaLrtConvertIntToMSB	(META_PACKET_NUM  packetNumberToConvert,
							 NDS_BYTE   	 *pPacketNumber);

/*===========================================================================*/
/** @brief This function reset packet number and the time of the iterator.
 *
 *  @return none
 */
/*===========================================================================*/
void MetaLrtResetIterator ();

/*===========================================================================*/
/** @brief Performs consecutive calls to MetaSetPlaybackPacketNumber
 *  
 *  @param[in]  contextHandle		The contextHandle
 *  
 *  @param[in]  hopPacket			packet to add between the calls to
 *									MetaSetPlaybackPacketNumber
 *  
 *  @param[in]  stopLimitPkt		Number of calls to MetaSetPlaybackPacketNumber
 *
 *  @param[in]  pktNumer            packet number before the update
 *
 *  @param[in]  direction			The direction pf the playing 1 is positive else negative
 *
 *  @param[in]  stopItPkt			flag that say stop at stopLimitPkt exactly
 *
 *  @param[out] pUpdatedPkt			The new updated packet number at playback  
 *
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaLrtCallMetaSetPlaybackPacketNumber(META_CONTEXT		contextHandle,
											META_PACKET_NUM     hopPacket,
										    XULONG              stopLimitPkt,
											META_PACKET_NUM     pktNumer,
											int					direction,
											int					stopItPkt,	
											META_PACKET_NUM		*pUpdatedPkt);
												   

/** @} 
    * End of group belonging
    */
#endif /*META_LRT_H*/
