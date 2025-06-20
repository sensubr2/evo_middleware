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
 *  Task/Module Name    :  com.nds.core.epg.stream
 *  File Name           :  StreamOffsetReachedEventImpl.java
 *  Author              :  Loganathan Ramdass
 *  Originated          :
 *
 *************************************************************************************/

package com.nds.core.epg.stream;

import com.nds.epg.stream.StreamOffsetReachedEvent;

/**
 * Implementation of StreamOffsetReachedEvent interface.
 *
 * @see StreamOffsetReachedEvent
 *
 */
public class StreamOffsetReachedEventImpl implements StreamOffsetReachedEvent {

	/*
	 * stream type variable
	 */
	private int streamType;

	/*
	 * offset type variable
	 */
	private int offsetType;

	/*
	 * offset type variable
	 */
	private int offsetValue;

	/*
	 * constructor with stream type, offset type and offset value params
	 */
	protected StreamOffsetReachedEventImpl(final int streamType,
			final int offsetType, final int offsetValue) {
		this.streamType = streamType;
		this.offsetType = offsetType;
		this.offsetValue = offsetValue;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.stream.StreamOffsetReachedEventt#getStreamType()
	 */
	public int getStreamType() {
		return streamType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.stream.StreamOffsetReachedEvent#getOffsetType()
	 */
	public int getOffsetType() {
		return offsetType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.stream.StreamOffsetReachedEvent#getOffsetValue()
	 */
	public int getOffsetValue() {
		return offsetValue;
	}
}
