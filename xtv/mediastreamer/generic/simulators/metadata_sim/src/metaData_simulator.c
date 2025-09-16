/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/
/* system include files */

#include <stdio.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <netdb.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

/* project include files */
#include "ms_xdebug.h"
#include "meta_def.h"
#include "meta_rpl.h" /* for SYSTEMOBJECT_STATUS_NOT_OK */

/*****************************************************************************\
\Definitions
\*****************************************************************************/


/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/



/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*****************************************************************************/
/** @name Simulated API Functions                                            */
/* @{                                                                        */
/*****************************************************************************/
/*
typedef void (*META_FN_STOP_PACKET_NOTIFY) (META_CONTEXT		contextHandle,
											META_PACKET_NUM		stopPacketNumber,
											META_STATUS			status);
*/

META_STATUS MetaSetPlaybackTime	(META_CONTEXT			contextHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber)
{
    XI64SetLong(pNewTime, 0, 0);
    XI64SetLong(pPacketNumber, 0, 0);
    return META_SUCCESS;
}

META_STATUS MetaMstConvertTime	(META_CONTEXT		    contextHandle,
				 int			    timeOrigin,
				 META_TIME		    timeOffset,
				 META_TIME    	           *pNewTime,
				 META_PACKET_NUM	   *pPacketNumber)
{
    long          time_offset_high; 
    unsigned long time_offset_low;

    long          new_time_high; 
    unsigned long new_time_low;

    long          new_packet_high; 
    unsigned long new_packet_low;

    META_STATUS   meta_stat;
    XI64GetLong(&timeOffset, &time_offset_high, &time_offset_low); 

	meta_stat = MockAssignMetaFile(contextHandle);
    meta_stat = MockMetaMstConvertTime(contextHandle,
				       timeOrigin, 
				       time_offset_high, 
				       time_offset_low, 
				       &new_time_high,
				       &new_time_low,
				       &new_packet_high,
				       &new_packet_low);

    XI64SetLong(pNewTime, new_time_high, new_time_low);
    XI64SetLong(pPacketNumber, new_packet_high, new_packet_low);
    return meta_stat;
}



META_STATUS MetaMstCoordinateFirstAvailablePacket (	_in_  	META_CONTEXT 	   	contextHandle,
													_in_  	META_PACKET_NUM	   	*pSuggestedPacket,
													_in_  	XULONG 				pktInterval,
													_out_	META_PACKET_NUM 	*pFinalPacket)
{
    XI64SetLong(pFinalPacket, 0, 0);
    return META_SUCCESS;
}


META_STATUS MetaMstStopRecAtLastRaspEvent ( _in_	META_CONTEXT				contextHandle,
											_in_	META_FN_STOP_PACKET_NOTIFY	fnStopPacketNotify)
{
	META_PACKET_NUM l_StopPacketNumber;
	XI64SetLong(&l_StopPacketNumber, 0, 0);
	fnStopPacketNotify(contextHandle, l_StopPacketNumber, META_SUCCESS);
	return META_SUCCESS;
}

META_STATUS MetaMstGetLastRecordedPacketAndTime ( _in_ 	META_CONTEXT		contextHandle,
												  _out_ 	META_PACKET_NUM		*pLastPacket,
												  _out_ 	META_TIME			*pLastTime)
{
	long             new_time_high; 
    unsigned long    new_time_low;

    long             new_packet_high; 
    unsigned long    new_packet_low;

    META_STATUS      meta_stat;
    
    XDEBUG_TRACE1_1("MetaMstGetLastRecordedPacketAndTime Handle = %d",contextHandle);
    meta_stat = MockAssignMetaFile(87654321);
    meta_stat = MockMetaMstGetLastPacketAndTime(87654321,
				      &new_time_high,
				      &new_time_low,
				      &new_packet_high,
				      &new_packet_low);

    XI64SetLong(pLastTime, new_time_high, new_time_low);
    XI64SetLong(pLastPacket, new_packet_high, new_packet_low);

    return META_SUCCESS;
}

META_STATUS MetaMstTruncateByPacket ( _in_ 	META_CONTEXT		contextHandle,
				      _in_	META_PACKET_NUM		LastPacket,
				      _out_ 	META_TIME		*pLastTime)
{
    long          new_time_high; 
    unsigned long new_time_low;

    long          packet_number_high; 
    unsigned long packet_number_low;

    long             new_packet_high; 
    unsigned long    new_packet_low;
    META_STATUS   meta_stat;
   
    
    XDEBUG_TRACE1_1("MetaMstTruncateByPacket Handle = %d",contextHandle);
    XI64GetLong(&LastPacket, &packet_number_high, &packet_number_low);
    meta_stat = MockAssignMetaFile(87654321);
    meta_stat = MockMetaConvertPacket(87654321,
				      packet_number_high, 
				      packet_number_low, 
				      &new_time_high,
				      &new_time_low,
				      &new_packet_high,
				      &new_packet_low);

    XI64SetLong(pLastTime, new_time_high, new_time_low);

    return META_SUCCESS;
}



META_STATUS MetaConvertPacket (META_CONTEXT        contextHandle,
                               META_PACKET_NUM     packetNumber,
                               META_TIME          *pNewTime,
                               META_PACKET_NUM    *pNewPacketNumber)
{
    long             packet_number_high; 
    unsigned long    packet_number_low;

    long             new_time_high; 
    unsigned long    new_time_low;

    long             new_packet_high; 
    unsigned long    new_packet_low;

    META_STATUS      meta_stat;

    XI64GetLong(&packetNumber, &packet_number_high, &packet_number_low); 

	meta_stat = MockAssignMetaFile(contextHandle);
    meta_stat = MockMetaConvertPacket(contextHandle,
				      packet_number_high, 
				      packet_number_low, 
				      &new_time_high,
				      &new_time_low,
				      &new_packet_high,
				      &new_packet_low);

    XI64SetLong(pNewTime, new_time_high, new_time_low);
    XI64SetLong(pNewPacketNumber, new_packet_high, new_packet_low);
    return meta_stat;
}


META_STATUS MetaSetPlaybackPacketNumber	(META_CONTEXT			contextHandle,
					 META_PACKET_NUM		packetNumber)
{
    return META_SUCCESS; 
}