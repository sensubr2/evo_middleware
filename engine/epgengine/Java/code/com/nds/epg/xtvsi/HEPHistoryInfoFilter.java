//[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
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
 *  File Name           :  HEPHistoryInfoFilter.java                            *
 *  Author              :  Gokulakrishnanr                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :                                                       *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.xtvsi;

import com.nds.core.epg.xtvsi.HEPHistoryInfoFilterImpl;

/**
 * <p>
 * The interface provides methods to set purchase history filters to
 * acquire history information. Application has to pass this object to
 * {@link com.nds.epg.xtvsi.XTVManager#requestHistory(HistoryInfoFilter)}
 * to get the history handle
 * </p>
 *
 * @see com.nds.epg.xtvsi.XTVManager#requestHistory(HistoryInfoFilter)
 */
public abstract class HEPHistoryInfoFilter extends HistoryInfoFilter {

	/**
	 * The Constant HISTORY_TYPE_DOMAIN. The constant allows user to
	 * get the histories which are purchased using PURCHASE_TYPE_DOMAIN.
	 */
	public static final int HISTORY_TYPE_DOMAIN = 0x00;

	/**
	 * The Constant HISTORY_TYPE_DEVICE. The constant allows user to
	 * get the histories which are purchased using PURCHASE_TYPE_DEVICE.
	 */
	public static final int HISTORY_TYPE_DEVICE = 0x01;

	public static HEPHistoryInfoFilter getHEPHistoryInfoFilter() {
		return new HEPHistoryInfoFilterImpl();
	}

	/**
	 * getPurchaseHistoryURI method returns the History query string.
	 *
	 * @return the purchase history query string.
	 */
	public abstract String getPurchaseHistoryURI();

	/**
	 * setPurchaseHistoryURI sets the purchase history query string. Application
	 * can create query string for different purchase history. For Example
	 * startDate=2011-09-01&endDate=2011-09-15 Shows all history between the
	 * dates specified sorted from oldest to newest.<br>
	 * startDate=2011-09-01&numDays=7 Shows all history for the week following
	 * the date specified sorted form oldest to newest. <br>
	 * numDays=7&sort=DESC&status=ACTIVE Shows the purchase history of the
	 * previous week. Only items that are still not expired will be shown.
	 * display will be sorted from newest to oldest.<br>
	 *
	 * @param historyQueryStr
	 *            the history query string
	 *
	 * @throws NullPointerException
	 *             if historyQueryStr is null
	 */
	public abstract void setPurchaseHistoryURI(String historyQueryStr);

	/**
	 * setHistoryType method allows to set the history type for which purchase
	 * history information will be requested.
	 *
	 * @param type
	 *            . history type's value should be one of
	 *            {@link HEPHistoryInfoFilter#HISTORY_TYPE_DEVICE} or
	 *            {@link HEPHistoryInfoFilter#HISTORY_TYPE_DOMAIN}
	 *
     * @throws IllegalArgumentException
	 *             the illegal argument exception incase of invalid type
	 */
	public abstract void setHistoryType(int type);

	/**
	 * Gets the history type.
	 *
	 * @return history type. history type's value will be one of
	 *         {@link HEPHistoryInfoFilter#HISTORY_TYPE_DEVICE} or
	 *         {@link HEPHistoryInfoFilter#HISTORY_TYPE_DOMAIN}
	 */
	public abstract int getHistoryType();

}
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
