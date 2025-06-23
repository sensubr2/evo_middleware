/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system.remoteaction						*
 *  File Name           :  RemoteActionStreamPlayData.java				        *
 *  Author              :  			                                    	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :        			                                    *
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.remoteaction;

import com.nds.core.content.Content;
import com.nds.epg.appbase.Locator;
import com.nds.epg.stream.PlaybackConfig;

/**
 * The <code>RemoteActionStreamPlaydata</code> which provides input data from
 * remote requests to do actions on stream Player. The actions can be start
 * play, stop or applying trick modes on stream.
 *
 */
public interface RemoteActionStreamPlayData {

	/**
	 * Gets stream type on which remote action is required. The possible values
	 * are {@link com.nds.epg.stream.StreamType}
	 *
	 */
	public int getStreamType();

	/**
	 * Gets remote action Locator object.<br>
	 * This Locator is the identifier for the stream on which action requested.
	 *
	 * Based on Stream types of {@link #getStreamType()} , the locator can be
	 * anyone of the following<br>
	 * 1. {@link com.nds.epg.si.service.DVBServiceLocator} for live tuning & RB
	 * playback. <br>
	 * 2. {@link com.nds.epg.xtvsi.XTVEventLocator} for Playback.
     *
	 * @return locator on which remoteaction has to be done
	 */
	public Locator getLocator();

	/**
	 * Gets remote action server UDN. This data will be available when the
	 * locator is from another server device. Ex. playing back of recorded content
	 * from MRDVR server.
	 *
	 * @return String that indicates UDN of the device.
	 */
	public String getServerUdn();

	/**
	 * Gets PlaybackConfig object to get play configuration parameters like
	 * speed, position for Play/TrickMode actions requested remotely from
	 * companion Devices.
     *
	 * @return PlaybackConfig which will have params to set on stream action
     *         while start
	 */
	public PlaybackConfig getPlayBackParams();

	/**
	 * Method to Retrieve Content(HND object) to provide attributes like URL,
	 * Title to EPG where Play is requested remotely from companion Devices.
	 *
	 * @return Content which will have params to set on stream action while
	 *         start
	 */
	public Content getPlayContent();
}
