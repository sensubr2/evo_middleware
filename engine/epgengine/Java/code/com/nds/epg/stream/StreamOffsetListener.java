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
 *  Task/Module Name    :  com.nds.epg.stream
 *  File Name           :  ContentOffsetInfo.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *  Description         :  Interface to deal with content offsets
 *************************************************************************************/

package com.nds.epg.stream;

/**
 * The StreamOffsetListener provides the application with a listener for
 * receiving notifications about the offset reached.
 *
 * Application shall register the listener via
 * StreamManager.registerListener(StreamListener.STREAM_OFFSET_LISTENER,
 *                  StreamOffsetListener) to get the offset reached notification.
 *
 * @see StreamOffsetReachedEvent
 * @see ContentOffsetInfo
 */
public interface StreamOffsetListener extends StreamListener {
	/**
	 * Notification whenever the playback reaches the offset present on DiskEvent.getOffsetInfo().
	 *
	 * @param event
	 *            StreamOffsetReachedEvent object holding information related to
	 *            offset.
	 */
	public void streamOffsetReached(StreamOffsetReachedEvent event);
}

