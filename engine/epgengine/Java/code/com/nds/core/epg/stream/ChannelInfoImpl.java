/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.core.epg.stream				*
 *  File Name           :  ChannelInfoImpl.java             			*
 *  Author              :  TusharP                                       		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get the decoding component information  *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   tusharp  $$Date:   21 Nov 2008 02:17:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.stream;

import com.nds.epg.stream.ChannelInfo;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.JNI;

public class ChannelInfoImpl implements ChannelInfo {

	/**
	 * Stores the video PID.
	 */
	private int videoPID;

	/**
	 * Stores the audio PID.
	 */
	private int audioPID;

	/**
	 * Stores the subtitle PID.
	 */
	private int subtitlePID;

	/**
	 * Stores the PCR PID.
	 */
	private int pcrPID;

	/**
	 *
	 *
	 */
	public ChannelInfoImpl() throws StreamException {

		videoPID     = -1;
		audioPID  	 = -1;
		subtitlePID  = -1;
		pcrPID       = -1;

	}

	/**
	 * @see com.nds.epg.system.transportstream.ChannelInfo
	 */
	public int getVideoPID() {
		return this.videoPID;
	}

	/**
	 * @see com.nds.epg.system.transportstream.ChannelInfo
	 */
	public int getAudioPID() {
		return this.audioPID;
	}

	/**
	 * @see com.nds.epg.system.transportstream.ChannelInfo
	 */
	public int getSubTitlePID() {
		return this.subtitlePID;
	}

	/**
	 * @see com.nds.epg.system.transportstream.ChannelInfo
	 */
	public int getPCRPID() {
		return this.pcrPID;
	}

    public int getInfo() throws StreamException {

		int retVal = JNI.ERROR;
		retVal = natGetChannelInfo(this);
		if( retVal == JNI.ERROR) {
			throw new StreamException(StreamException.GET_FAILED);
		}
		return retVal;
    }

	/**
	 *
	 */
	private static native int natGetChannelInfo(
			ChannelInfoImpl channelInfo);

}
