/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  DRM                                                  *
 *  Task/Module Name    :  com.nds.epg.videoguard                            	*
 *  File Name           :  VideoGuardStatusEvent.java							*
 *  Author              :  Bharathi S                                        	*
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with VideoGuardStatus Event			*
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.videoguard;

/**
 * <code> VideoGuardStatusEvent </code> is notified to the application through
 * the {@link com.nds.epg.videoguard.VideoGuardStatusListener} when there is a
 * status update related to CA Card status, CA System status, SAC status,
 * Purchase status of future event. <br>
 * The status of current event purchase notification comes on player context.
 * 
 * <p>
 * The type of the event determines which status the notification has arrived.
 * The application needs to type cast this to the corresponding event to get
 * more information on the notification.
 * </p>
 * 
 * @see com.nds.epg.videoguard.CardStatusEvent
 * @see com.nds.epg.videoguard.CASystemStatusEvent
 * @see com.nds.epg.videoguard.SACStatusEvent <br>
 * @see com.nds.epg.videoguard.PurchaseStatusFutureEvent <br>
 * 
 *      The application can get the highest priority message through the
 *      VideoGuardMessage object that is contained in VideoGuardStatusEvent.
 * 
 */
public interface VideoGuardStatusEvent {

	/**
	 * Event status is of type Card
	 */
	public static final int EVENT_TYPE_CARD_STATUS = 0;

	/**
	 * Event status is of type CA
	 */
	public static final int EVENT_TYPE_CA_SYSTEM_STATUS = 1;

	/**
	 * Event status is of type SAC
	 */
	public static final int EVENT_TYPE_SAC_STATUS = 2;

	/**
	 * Event status is of type FUTURE PURCHASE. The Current Event purchase
	 * notification comes on player context.
	 * @see com.nds.epg.playercontext.PlayerContextStatusListener
	 */
	public static final int EVENT_TYPE_PURCHASE_STATUS = 3;

	/**
	 * Gets the type of event for which this notification has arrived.
	 * 
	 * @return type either one of the following types:
	 *         <p>
	 *         EVENT_TYPE_CA_SYSTEM_STATUS, EVENT_TYPE_CARD_STATUS,
	 *         EVENT_TYPE_SAC_STATUS or EVENT_TYPE_PURCHASE_STATUS
	 *         </p>
	 */
	public int getType();

	/**
	 * Gets the highest priority VideoGuard message in the system for which this
	 * notification has arrived.
	 * 
	 * @return VideoGuardMessage Object
	 * @see com.nds.epg.videoguard.VideoGuardMessage
	 */
	public VideoGuardMessage getMessage();

}
