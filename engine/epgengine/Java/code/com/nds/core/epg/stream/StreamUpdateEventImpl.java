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
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  StreamUpdateEventImpl.java							*
 *  Author              :  Ajith J                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class holding stream state data, received through   *
 *						   StreamUpdateListener notification					* 	
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.stream;

import com.nds.epg.stream.StreamUpdateEvent;

/**
 * Implementation of StreamUpdateEvent interface.
 * 
 * @see StreamUpdateEvent
 * 
 */
public class StreamUpdateEventImpl implements StreamUpdateEvent {

	/*
	 * reason code variable
	 */
	private int reasonCode;

	/*
	 * stream type variable
	 */
	private int streamType;

	/*
	 * constructor with stream type and reason code params
	 */
	StreamUpdateEventImpl(final int streamType, final int reasonCode) {
		this.streamType = streamType;
		this.reasonCode = reasonCode;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.StreamUpdateEvent#getReasonCode()
	 */
	public int getReasonCode() {
		return reasonCode;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.StreamUpdateEvent#getStreamType()
	 */
	public int getStreamType() {
		return streamType;
	}
}
