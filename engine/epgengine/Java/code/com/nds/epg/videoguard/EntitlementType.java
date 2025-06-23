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
 *  File Name           :  EntitlementType.java	   								*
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
 *  $Revision:   1.3  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:36:04  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * The CA system sends Entitlement Management Messages for the currently tuned
 * service. These messages contain authorization information of the subscriber.
 * The subscriber can be authorized at various levels, like subscription,
 * pay-per-view, or record for a particular service at a given time. These
 * authorization levels are known as entitlement types.
 * 
 * <p>
 * This interface defines the entitlement types of PPV events.
 * </p>
 * 
 * @see com.nds.epg.videoguard.PurchaseOption#getEntitlementType()
 */
public interface EntitlementType {
	/**
	 * Entitlement type subscription.
	 */
	public static final int ENTITLEMENT_SUBSCRIPTION_MASK = 0x01;

	/**
	 * Entitlement type Pay-per-View.
	 */
	public static final int ENTITLEMENT_IPPV_MASK = 0x02;

	/**
	 * Entitlement type free preview. The corresponding event is in free preview
	 * mode where a portion of the PPV event is broadcast free to entice the
	 * subscriber to buy it.
	 */
	public static final int ENTITLEMENT_FREE_PREVIEW_MASK = 0x04;

	/**
	 * Entitlement type XTV rent. The corresponding event can be recorded as
	 * well as viewed.
	 */
	public static final int ENTITLEMENT_XTV_RENT_MASK = 0x08;

	/**
	 * Entitlement type Order Pay-Per-View.
	 */
	public static final int ENTITLEMENT_OPPV_MASK = 0x10;
	
	/**
	 * Entitlement type individual free preview, 
	 * user is allowed to free preview broadcast services for predefined period
	 */
	public static final int ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW = 0x20;

	/**
	 * Entitlement type not defined.
	 */
	public static final int ENTITLEMENT_TYPE_NOT_AVAILABLE_MASK = 0xFF;
}