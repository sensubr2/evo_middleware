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
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  CAAccountInfo.java  									*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   latishg  $$Date:   Oct 16 2006 15:41:44  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * Interface to get information about the Subscriber's CA accounts. This gives
 * information about credit limits, and amount already purchased. A subscriber
 * can have multiple CA accounts.
 * 
 * @see com.nds.epg.videoguard.VideoGuardManager#getCASubscriberAccount(int)
 * @see com.nds.epg.videoguard.CASubscriberAccountId
 */

public interface CASubscriberAccount {
	/**
	 * Method returns the limit for Maximum credit available for purchasing
	 * programs in the CA system.
	 * 
	 * @return String representing the maximum limit of credit available for
	 *         purchases.
	 */
	public abstract String getMaxCreditLimit();

	/**
	 * This method returns credit limit currently available to the subscriber.
	 * 
	 * @return String representing the current credit limit available for
	 *         purchases.
	 */
	public abstract String getCurrentCreditLimit();

	/**
	 * Method returns the amount of purchase that has been done so far.
	 * 
	 * @return String representing the amount of purchases done.
	 */
	public abstract String getCurrentPurchasedAmount();

	/**
	 * Method returns the Bonus credit limit if the subscriber has earned it.
	 * 
	 * @return String representing the bonus credit available.
	 */
	public abstract String getBonusCreditLimit();

}