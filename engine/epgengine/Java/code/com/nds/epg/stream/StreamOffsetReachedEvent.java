/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  StreamOffsetReachedEvent.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.stream;

/**
 * The StreamOffsetReachedEvent provides the updates in the current stream when the
 * offset reached on playing back which was set via BookingOptions.setOffsetInfo(ContentOffsetInfo[]).
 * StreamOffsetReachedEvent object can obtained only through streamOffsetReached notification.
 * StreamOffsetReachedEvent will provide the following information: stream type (LIVE or PLAYBACK or
 * RB_PLAYBACK), offset type and offset value (in seconds).
 *
 * @see StreamOffsetListener
 */

public interface StreamOffsetReachedEvent {

	/**
	 * Get the stream type of current stream.
	 *
	 * @return stream type
	 * @see StreamType.LIVE
	 * @see StreamType.PLAYBACK
	 * @see StreamType.RB_PLAYBACK
	 */
	public int getStreamType();

	/**
	 * Get the offset type.
	 *
	 * @return offset type.
	 *
	 * @see ContentOffsetInfo
	 */
	public int getOffsetType();

	/**
	 * Get the offset value on which this event arrives.
	 *
	 * @return offset value in seconds.
	 */
	public int getOffsetValue();
}

