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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  StreamPositionListener.java    							*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.stream;

/**
 * The StreamPositionListener provides the application with a listener for
 * recieving notifications related to the changes in the position of the playback stream
 * 
 */
public interface StreamPositionListener extends StreamListener {

	/**
	 * Notification to state that the stream position has been changed
	 * 
	 * @param positionOrigin
	 *            The point from which the positionOffset is derived
	 * @see com.nds.epg.stream.StreamPositionOrigin for different possible positions
	 * @param positionOffset
	 *            The new position in millisecs for the playback from
	 *            positionOrigin
	 */
	public void streamPositionChanged(int positionOrigin, int positionOffset);
}
