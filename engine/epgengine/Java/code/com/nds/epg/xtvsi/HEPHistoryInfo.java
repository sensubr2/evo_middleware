//[FEATURE_HEADEND_PURCHASE_HISTORY_START]// ||  //[FEATURE_GSA_PURCHASE_HISTORY_START]//
/* ******************************************************************************
 *           Copyright (c) 2011       : NDS                                     *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  HEPHistoryInfo.java                                  *
 *  Author              :  Gokulakrishnanr                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :                                                       *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.xtvsi;

/**
 * <p>
 * HEPHistoryInfo interface provides history information of individual events
 * purchased. <br>
 * <B>NOTE:</B> When HEP History Information is retrieved through GSA approach,
 * then the following API will not be valid as the server currently is not
 * providing these info</br>
 * <ol>
 * <li>public String getDeviceID();</li>
 * <li>public String getPurchaseID();</li>
 * <li>public String getStartDate();</li>
 * <li>public String getAuthorizationType();</li>
 * <li>public long getOfferID();</li>
 * <li>public int getIDType();</li>
 * <li>public int getPurchaseStatus();</li>
 * <li>public int getSmsID();</li>
 * <li>public int getPaymentType();</li>
 * </ol>
 * </p>
 */
public interface HEPHistoryInfo extends HistoryInfo {

	/** The Constant ID_TYPE_CARD. */
	public static final int ID_TYPE_CARD = 1;

	/** The Constant PURCHASE_COMPLETED. */
	public static final int PURCHASE_COMPLETED = 2;

	/**
	 * Gets the device id.
	 * 
	 * @return the device id
	 */
	public String getDeviceID();

	/**
	 * Gets the purchase id.
	 * 
	 * @return the purchase id.
	 */
	public String getPurchaseID();

	/**
	 * Get the start date of the purchase
	 * 
	 * @return the start date of purchase.
	 */
	public String getStartDate();

	/**
	 * Get the purchase date of the purchase. <br>
	 * <B>NOTE:</B> When HEP History Information is retrieved through GSA
	 * approach, then this API will not be valid as Purchase date is a Long
	 * value as of now. Please use API {@link HistoryInfo#getPurchaseDate()} to
	 * get the Purchase date </br>
	 * 
	 * @return the purchase date of purchase.
	 */
	public String getPurchaseDateEx();

	/**
	 * Get the expiration date of the purchase. <br>
	 * <B>NOTE:</B> When HEP History Information is retrieved through GSA
	 * approach, then this API will not be valid as Expiration date is a Long
	 * value as of now. Please use API {@link HistoryInfo#getExpirationDate()}
	 * to get the Expiration date </br>
	 * 
	 * @return the expiration date of purchase.
	 */
	public String getExpirationDateEx();

	/**
	 * Gets the authorization type.
	 * 
	 * @return the authorization type
	 */
	public String getAuthorizationType();

	/**
	 * Gets the offer id.
	 * 
	 * @return the offer id
	 */
	public long getOfferID();

	/**
	 * Gets the id type.
	 * 
	 * @return the id type. possible value will be
	 *         {@link HEPHistoryInfo#ID_TYPE_CARD}
	 */
	public int getIDType();

	/**
	 * Gets the purchase status.
	 * 
	 * @return the purchase status. possible value will be
	 *         {@link HEPHistoryInfo#PURCHASE_COMPLETED}
	 */
	public int getPurchaseStatus();

	/**
	 * Gets the SMS ID.
	 * 
	 * @return the sms id
	 */
	public int getSmsID();

	/**
	 * Gets the payment type.
	 * 
	 * @return the payment type
	 */
	public int getPaymentType();
}
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]// ||  //[FEATURE_GSA_PURCHASE_HISTORY_END]//

