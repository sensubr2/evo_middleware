/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  vod over Cable
 *  Task/Module Name    :  com.nds.core.vod.TSTVInfo class
 *  File Name           :  TSTVInfo.java
 *  Author              :  Ruchi D
 *  Originated          :  Time Shift TV Viewing Information
 *
 ******************************************************************************/

package com.nds.core.vod;

/**
 *
 * <code> TSTVInfo</code> class supports the info regarding the Time shift TV
 * viewing using VOD infrastucture.This enables the user to perform a rewind on
 * LIVE TV services and watch time-shifted content. This is analogous to the
 * review buffer feature on PVR STB, the difference being that the recording of
 * the broadcasted live TV service is performed by the VOD server in the
 * head-end. The time-shifting of the LIVE TV is accomplished by performing a
 * VOD playback of the time-shifted content from the VOD server.
 */
public class TSTVInfo {

	private long windowStartTime;
	private long windowEndTime;

	protected TSTVInfo() {
		windowStartTime = 0;
		windowEndTime = 0;
	}

	/**
	 * Method is used to get the start time of the current TSTV window in EPOCH
	 * time i.e seconds since Jan 1st 1970.The event information(i.e.the event
	 * title, start-time, end-time)from the server can be acquired which is
	 * after the start time.This information is used to calculate the TSTV
	 * playback window duration.
	 *
	 * @return long epoch time
	 */
	public long getStartTime() {
		return this.windowStartTime;
	}

	/**
	 * Method is used to get the End time of the current TSTV window in EPOCH
	 * time i.e seconds since Jan 1st 1970..The event information(i.e.the event
	 * title, start-time, end-time)from the server can be acquired which is
	 * before the end time.This information is used to calculate the TSTV
	 * playback window duration.
	 *
	 * @return long epoch time
	 */
	public long getEndTime() {
		return this.windowEndTime;
	}
}

