/** @mainpage  raspldi.h Header file for RASP Low - Level driver interface.
 *
 * COPYRIGHT (C) NDS Technologies Ltd 2000
 *
 * @ref		1)  NDS Document  XT-T067 "RASP High-Level to Low-level i/f" 
 * @ref		2)  NDS Document  XT-T057 "RASP Specification"	
 *
 * Copyright (C) 2000 NDS.  All rights reserved
 *
 * @image html nds_color.jpg
 *
 *******************************************************************************/


#ifndef _H_RASPLDI_LRT
#define _H_RASPLDI_LRT

#include "raspldi.h"	/* Use standard XTV types. */


/********************************************************************************************************************/

/** @brief Rasp event callback function {ASYNC}
 *	      
 *
 *	  @param[in] connectionHandle		The handle for the recording's XCONNECTION
 *    @param[in] NumEvents														
 *    @param[in] RaspEvents				{SIZEPARAM(NumEvents) SIZECONST(UNDEFINED)}
 *
 **********************************************************************************************************************/

typedef XSTATUS (*RASP_EVENT_NOTIFY_FUNCTION)(XCONNECTION	 connectionHandle,
											  XUSHORT		 NumEvents,
											  RASP_EVENT	 RaspEvents[]);

/********************************************************************************************************************/

/** @brief Rasp overflow callback function {ASYNC}     
 *
 *	  @param[in] connectionHandle		The handle for the recording's XCONNECTION
 *
 **********************************************************************************************************************/

typedef XSTATUS (*RASP_OVERFLOW_NOTIFY_FUNCTION)(XCONNECTION connectionHandle);

/*************************************************************************************************/
/** @defgroup funcs Functions
 *
 * @{
 */

/********************************************************************************************************************/

/** @brief Clear the RASP hardware and prepares it for the receiving new configuration seetings 
 *
 *	  @param[in] connectionHandle		The handle for the recording's XCONNECTION
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 ************************************************************************************/

XSTATUS RASPLDI_LRT_Reset(XCONNECTION connectionHandle);

/********************************************************************************************************************/

/** @brief Configure the RASP driver, including setting  the watermark for the RASP event FIFO
 *
 *	  @param[in] connectionHandle		The handle for the recording's XCONNECTION
 *
 *	  @param[in] triggerExecutor		Indicate whether the trigger is called by events or time
 *										F_TRIGGER_BY_EVENT  the event threshold will cause the trigger
 *										F_TRIGGER_BY_TIME   the time threshold will cause the trigger
 *
 *	  @param[in] eventHighWatermark		Indicate the threshold number of events before the trigger will be issued.
 *										This paramater is only relevant if the threshold is triggered by events. If the value
 *										is zero, the function should be called for every event	
 *
 *	  @param[in] timeHighWatermark		Indicate the threshold time at which the trigger will be issued.
 *										This paramater is only relevant if the threshold is triggered by time.The value of the parameter are:
 *										1~50 ms
 *										2~200 ms
 *										3~300 ms
 *
 *	  @param[in] pidIndependentEvents   An event mask showing events that should be reportaed that are not related to any particular PID
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *    @sa Rasp Engine
 *
 ************************************************************************************/

XSTATUS RASPLDI_LRT_Configure(XCONNECTION		connectionHandle,
							  TRIGGER_EXECUTOR	triggerExecutor,
							  XUSHORT			eventHighWatermark,
							  XUSHORT			timeHighWatermark,
							  F_RASP_EV_MASK	pidIndependentEvents);

/********************************************************************************************************************/

/** @brief Set up the RASP hardware to filter a special , including setting  the watermark for the RASP event FIFO
 *
 *	  @param[in] connectionHandle		The handle for the recording's XCONNECTION
 *
 *	  @param[in] filterNum					Identifier of the software filter to be used for trapping the specified events on the specified pid. 
 *										The software filter number does not necessarily refer to a particular hardware filter. It is for reference purposes only, such as calls to RASPLDI_GetEventMask . The RASP Driver should use a hardware filter that is appropriate for the specific pid.
 *										Each software filter will be for a different pid, and all events to trap for a particular pid should be included in the same software filter.
 *
 *	  @param[in] pid					The pid that will be filtered for the specified events.
 *
 *	  @param[in] eventMask				Bit mask of flags indicating the events to trap 
 *										If the entire bit mask is zero, no events will be trapped by this software filter.
 *
 *	  @param[in] payloadMask			A bit mask identifying whether the transport stream (TS) payload should be saved by the RASP Driver in its internal buffers for the event that occurred. If a bit is set in the PayloadMask, the same bit should be set in the EventMask as well.
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *
 ************************************************************************************/

XSTATUS RASPLDI_LRT_SetEventMask(XCONNECTION		connectionHandle,
								 XUCHAR				filterNum,
								 XUSHORT			pid,
								 F_RASP_EV_MASK		eventMask,
								 F_RASP_EV_MASK		payloadMask);

/********************************************************************************************************************/

/** @brief Queries the RASP hardware for events it is set to filter
 *
 *	  @param[in]  connectionHandle		The handle for the recording's XCONNECTION
 *
 *	  @param[in]  filterNum				Identifier of the software filter for which event trapping has been set up in RASPLDI_SetEventMask.
 *
 *	  @param[out] pid					The pid that will be filtered for the specified events.
 *
 *	  @param[out] eventMask				Bit mask of flags indicating the events to trap 
 *										If the entire bit mask is zero, no events will be trapped by this software filter.
 *
 *	  @param[out] payloadMask			A bit mask identifying whether the transport stream (TS) payload should be saved by the RASP Driver in its internal buffers for the event that occurred. If a bit is set in the PayloadMask, the same bit should be set in the EventMask as well.
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *
 ************************************************************************************/

XSTATUS RASPLDI_LRT_GetEventMask(XCONNECTION		 connectionHandle,
								 XUCHAR				 filterNum,
								 XUSHORT			 *pid,
								 F_RASP_EV_MASK		 *eventMask,
								 F_RASP_EV_MASK		 *payloadMask);

/********************************************************************************************************************/

/** @brief Informs the RASP Driver which function to call to report events to the RASP Engine. 
 *
 *	  @param[in]  connectionHandle			The handle for the recording's XCONNECTION
 *
 *	  @param[in]  RaspEventNotifyFunction	A pointer to the event notification function 
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *
 ************************************************************************************/

XSTATUS RASPLDI_LRT_SetEventNotifyFunction( XCONNECTION						connectionHandle,
										RASP_EVENT_NOTIFY_FUNCTION		RaspEventNotifyFunction);


/********************************************************************************************************************/

/** @brief Informs the RASP Driver which function to call when the RASP event FIFO overflows.
 *
 *	  @param[in]  connectionHandle			    The handle for the recording's XCONNECTION
 *
 *	  @param[in]  RaspOverflowNotifyFunction	A pointer to the overflow notification function 
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *
 ************************************************************************************/

XSTATUS RASPLDI_LRT_SetOverflowNotifyFunction(	XCONNECTION						connectionHandle,
											RASP_OVERFLOW_NOTIFY_FUNCTION	RaspOverflowNotifyFunction);

/********************************************************************************************************************/

/** @brief Requests information about the capabilities of the RASP hardware and the RASP Driver.
 *
 *	  @param[out]  RaspCaps				A structure containing parameters indicating the RASP capabilities.
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *    @sa RASP Engine
 *
 ************************************************************************************/

XSTATUS RASPLDI_LRT_GetCapabilities(RASP_CAPS *RaspCaps);

/********************************************************************************************************************/

/** @brief Tells the RASP Driver to activate the RASP hardware
 *
 *	  @param[in]  connectionHandle			The handle for the recording's XCONNECTION
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *
 ************************************************************************************/

XSTATUS RASPLDI_LRT_Start(XCONNECTION connectionHandle);

/********************************************************************************************************************/

/** @brief Returns the current local clock and the current packet number of the RASP as they would be stamped in the Event Log. 
 *
 *	  @param[in]   connectionHandle			The handle for the recording's XCONNECTION
 *
 *	  @param[out]  time						Current value of the local RASP clock
 *
 *	  @param[out]  PacketNumber				Current value of the local packet counter
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *
 ************************************************************************************/

XSTATUS RASPLDI_LRT_GetTimerAndPacketNumber( XCONNECTION	connectionHandle,
										 XULONG			*time,
										 XULONG			*PacketNumber);

/********************************************************************************************************************/

/** @brief Copies a specified packet from the RASP Driver internal buffer into a given buffer.
 *
 *	  @param[in]   connectionHandle			The handle for the recording's XCONNECTION
 *
 *	  @param[in]   PacketNumber				Packet number of the desired packet in the internal buffer
 *
 *	  @param[out]  Buffer[188]			    Location of the 130-byte buffer into which the packet will be copied {SIZECONST(188)}
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *
 ************************************************************************************/
XSTATUS RASPLDI_LRT_GetTSPayload(	XCONNECTION		connectionHandle,
								XULONG			PacketNumber,
								XUCHAR			Buffer[188]);

/********************************************************************************************************************/
/** @brief Replaces part or all of a packet when one of a specified pid is encountered.
 *
 *	  @param[in]   connectionHandle			The handle for the recording's XCONNECTION
 *
 *	  @param[in]   pid						The pid of the packet whose arrival triggers the packet replacement action. The PID has to match one of the pids that was set in the RASP hardware filters, though not necessarily one in the software filters.
 *
 *	  @param[in]   FromByte					The byte from which to start replacing the packet
 *
 *	  @param[in]   NumBytes					The number of bytes in the packet to be replaced starting from the FromByte
 *
 *	  @param[in]  ReplaceData				A pointer to a buffer of NumBytes bytes that contains the replacement data
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *
 ************************************************************************************/
XSTATUS RASPLDI_LRT_ReplacePackets( XCONNECTION		connectionHandle,
								XUSHORT			pid,
								XUCHAR			FromByte,
								XUCHAR			NumBytes,
								XUCHAR			*ReplaceData);
/** @} 
    * End of group belonging
    */

#endif /* _H_RASPLDI_LRT */
