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
 *  Project Name        :  DRM                                            	*
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  VideoGuardStatusListener      						*
 *  Author              :  Bharathi S                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with notification about VideoGuardStatus change*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.videoguard;

/**
 * <code> VideoGuardStatusListener </code> is the interface to the application
 * to listen to changes related to CA Card status, CA System status, SAC status
 * and Purchase status of future events.
 * 
 */
public interface VideoGuardStatusListener {
	/**
	 * This method needs to be implemented by the application in order to be
	 * notified of the changes in CA Card status, CA System status, SAC status
	 * and Purchase status of future events.
	 * 
	 * @param VideoGuardStatusEvent
	 * 
	 * @see com.nds.epg.videoguard.VideoGuardStatusEvent
	 */
	public void notifyVideoGuardStatusChanged(
			VideoGuardStatusEvent videoGuardStatusEvent);

}
