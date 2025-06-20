/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.core.epg.stream								*
 *  File Name           :  StreamStateEventImpl.java							*
 *  Author              :  Ajith J				                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class holding stream state data, received through    *
 *						   StreamStateListenerEx notification					* 	
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.stream;

import com.nds.epg.stream.StreamStateEvent;

/**
 * Implementation of StreamStateEvent interface.
 * 
 * @see StreamStateEvent
 * 
 */
public class StreamStateEventImpl implements StreamStateEvent {

	/*
	 * reason code variable
	 */
	private int reasonCode;

	/*
	 * stream state variable
	 */
	private int streamState;

	/*
	 * stream type variable
	 */
	private int streamType;

	/*
	 * constructor with stream type, stream state and reason code params
	 */
	StreamStateEventImpl(final int streamType, final int streamState,
			final int reasonCode) {
		this.streamType = streamType;
		this.streamState = streamState;
		this.reasonCode = reasonCode;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.StreamStateEvent#getReasonCode()
	 */
	public int getReasonCode() {
		return reasonCode;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.StreamStateEvent#getStreamState()
	 */
	public int getStreamState() {
		return streamState;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.StreamStateEvent#getStreamType()
	 */
	public int getStreamType() {
		return streamType;
	}

}
