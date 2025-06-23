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
 *  File Name           :  PurchaseMode.java	   									*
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
 *  $Revision:   1.1  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:36:04  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * An interface listing the different purchase modes available. This is used
 * when making a purchase of an event, to identify if the purchase is made from
 * bonus points accrued, credit card or credit in the smart card.
 * 
 * @see com.nds.epg.videoguard.VideoGuardManager#purchase(int purchaseMode,
 *      PurchaseOption option)
 */
public interface PurchaseMode {
	/**
	 * Purchase from smart card account slot.
	 */
	public static final int PURCHASE_FROM_SUBSCRIBER_ACCOUNT = 0;

	/**
	 * Purchase from credit card.
	 */
	public static final int PURCHASE_FROM_CREDIT_CARD = 1;

	/**
	 * Purchase from the bonus points.
	 */
	public static final int PURCHASE_FROM_BONUS_ACCOUNT = 2;

}

