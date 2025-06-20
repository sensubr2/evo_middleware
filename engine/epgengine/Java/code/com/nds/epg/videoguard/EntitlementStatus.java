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
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  EntitlementStatus.java	   							*
 *  Author              :  Latish Gianchandani                                 	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:35:50  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * The CA system sends Entitlement Management Messages for the currently tuned
 * service. These messages contain authorization information of the subscriber.
 * 
 * <p>
 * This interface gives information on the entitlement status of PPV events.
 * </p>
 * 
 * @see com.nds.epg.videoguard.PurchaseOption#getEntitlmentStatus()
 * 
 */
public interface EntitlementStatus {
	/**
	 * This entitlement status indicates that the event has been viewed.
	 */
	public static final int VIEWED_MASK = 0x01;

	/**
	 * This entitlement status indicates that the event purchase has been
	 * cancelled.
	 */
	public static final int CANCELLED_MASK = 0x02;

	/**
	 * This entitlement status indicates that the event purchase has been
	 * reported.
	 */
	public static final int REPORTED_MASK = 0x04;

	/**
	 * This entitlement status indicates that the viewer is authorized to view
	 * the event.
	 */
	public static final int AUTHORISED_MASK = 0x10;

	/**
	 * This entitlement status indicates that the event has been purchased for
	 * viewing.
	 */
	public static final int PURCHASED_FOR_VIEWING_MASK = 0x20;

	/**
	 * This entitlement status indicates that the event has been purchased for
	 * recording.
	 */
	public static final int PURCHASED_FOR_TAPING_MASK = 0x40;

	/**
	 * This entitlement status indicates that the event can be purchased.
	 */
	public static final int PURCHASE_POSSIBLE_MASK = 0x80;
}