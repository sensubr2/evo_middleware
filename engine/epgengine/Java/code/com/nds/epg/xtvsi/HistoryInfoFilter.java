/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  HistoryInfoFilter.java              					*
 *  Author              :  SHIV KEDIA                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various filter for PPV History*
 *                         from NVRAM                                           *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.core.epg.xtvsi.HistoryInfoFilterImpl;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * <code>HistoryInfoFilter</code> provides an interface for the History info
 * Filter that is to be set while retrieving the PPV History info from NVRAM.
 */
public abstract class HistoryInfoFilter {

	/**
	 * Below three Constants are mask i.e application can say
	 * CONTENT_TYPE_VOD_MASK | CONTENT_TYPE_PDL_MASK in setFilterType() to get
	 * the History Info for both PDL/VOD.same hold good for other combination
	 * also.
	 */

	/**
	 * Use the below filter to get the History info of the VOD PPV events.
	 */
	public static final int CONTENT_TYPE_VOD_MASK = 0x01;

	/**
	 * Use the below filter to get the History info of the PDL PPV events.
	 */
	public static final int CONTENT_TYPE_PDL_MASK = 0x02;

	/**
	 * Use the below filter to get the History info of the DSAT/XTV PPV events.
	 */
	public static final int CONTENT_TYPE_PPV_MASK = 0x04;

	/**
	 * Use the below filter to get the History info of the Group events.
	 */
	public static final int CONTENT_TYPE_GROUP_MASK = 0x08;

	/**
	 * Use the below filter to get the History info of the Buy to own events.
	 */
	public static final int CONTENT_TYPE_BUY_TO_OWN_MASK = 0x10;

	/**
	 * Use the below filter to get the History info of the Group Buy to own
	 * entries.
	 */
	public static final int CONTENT_TYPE_GROUP_BUY_TO_OWN_MASK = 0x20;
	
	/**
	 * Use the below filter to get the History info of the Group Buy to own
	 * entries.
	 */
	public static final int CONTENT_TYPE_GROUP_ISU_MASK = 0x40;

	/**
	 * Use the below constant is to get the History info of for all viewed PPV
	 * events.
	 */
	public static final int VIEW_TYPE_VIEWED = 0x01;

	/**
	 * Use the below constant is to get the History info of for all not viewed
	 * PPV events.
	 */
	public static final int VIEW_TYPE_NOT_VIEWED = 0x02;

	/**
	 * Use the below constant is to get the History info of for all viewed and
	 * not viewed PPV events.
	 */
	public static final int VIEW_TYPE_ALL = 0x03;
	
	/**
	 * Use the below constant to get the History info for all not expired
	 * PPV events
	 */
	public static final int EXPIRATION_STATUS_NOT_EXPIRED = 0x01;

	/**
	 * Use the below constant to get the History info for all expired PPV
	 * events
	 */
	public static final int EXPIRATION_STATUS_EXPIRED = 0x02;

	/**
	 * Use the below constant to get the History info for all expired and
	 * not expired PPV events
	 */
	public static final int EXPIRATION_STATUS_ALL = 0x03;
	
	static public HistoryInfoFilter getHistoryInfoFilter() {
		return new HistoryInfoFilterImpl();
	}

	/**
	 * Method returns the content type set to the HistoryInfoFilter. It could be
	 * one of CONTENT_TYPE_VOD_MASK/CONTENT_TYPE_PDL_MASK/CONTENT_TYPE_PPV_MASK/
	 * CONTENT_TYPE_GROUP_MASK/CONTENT_TYPE_BUY_TO_OWN_MASK or it could be OR of
	 * above i.e MASK of any of above.
	 *
	 * @return the contentType
	 */
	public abstract int getContentType();

	/**
	 * Method sets the contentType for HistoryInfoList. it could be
	 * CONTENT_TYPE_VOD_MASK/CONTENT_TYPE_PDL_MASK/ CONTENT_TYPE_PPV_MASK
	 * CONTENT_TYPE_GROUP_MASK/CONTENT_TYPE_BUY_TO_OWN_MASK or MASK of all.
	 *
	 * @param contentType
	 *            content type for HistoryInfoFilter i.e. VOD/PDL/DSAT/GROUP
	 */
	public abstract void setContentType(int contentType)
			throws InvalidParameterException;

	/**
	 * Method returns the view type set in the History Info Filter. It could be
	 * VIEW_TYPE_VIEWED/VIEW_TYPE_NOT_VIEWED/VIEW_TYPE_ALL
	 *
	 * @return view type seted for HistoryInfoFilter
	 */
	public abstract int getViewType();

	/**
	 * Method sets the filter to retrieve HistoryInfo for PPV event those are
	 * Viewed / Not viewed / Both
	 *
	 * @param viewType
	 *            view type ::It could be
	 *            VIEW_TYPE_VIEWED/VIEW_TYPE_NOT_VIEWED/VIEW_TYPE_ALL
	 * @throws InvalidParameterException
	 */
	public abstract void setViewType(int viewType)
			throws InvalidParameterException;

	/**
	 * Sets the maximum record count that need to be fetched.
	 *
	 * @param recordCount
	 *			max record count
	 *
	 * @throws IllegalArgumentException
	 *             if recordCount is less than 1
	 */
	public abstract void setMaxRecordCount(int recordCount);

	/**
	 * Gets the max record count.
	 *
	 * @return the max record count
	 */
	public abstract int getMaxRecordCount();

	/**
	 * Method sets the entitlementType for HistoryInfoList.
	 * 
	 * <p>
	 * It could be {@link EntitlementType#ENTITLEMENT_SUBSCRIPTION_MASK}/
	 * {@link EntitlementType#ENTITLEMENT_IPPV_MASK} or could be both.
	 * </p>
	 * 
	 * @param entitlementType
	 *            filter out the history list based on the item's entitlement
	 *            type.
	 * 
	 * @throws IllegalArgumentException
	 *             If input passed is other than
	 *             {@link EntitlementType#ENTITLEMENT_SUBSCRIPTION_MASK}/
	 *             {@link EntitlementType#ENTITLEMENT_IPPV_MASK} or could be
	 *             both.
	 */
	public abstract void setEntitlementType(int entitlementType);

	/**
	 * Method returns the entitlement type set to the HistoryInfoFilter
	 * previously using {@link #setEntitlementType(int)}.
	 * 
	 * <p>
	 * It could be {@link EntitlementType#ENTITLEMENT_SUBSCRIPTION_MASK}/
	 * {@link EntitlementType#ENTITLEMENT_IPPV_MASK} or could be both or none.
	 * </p>
	 * 
	 * @return the entitlementType
	 */
	public abstract int getEntitlementType();

	/**
	 * Method returns the expiration status set to the HistoryInfoFilter
	 * previously using setExpirationStatus(int).
	 * 
	 * @return the expirationStatus
	 */
	public abstract int getExpirationStatus();

	/**
	 * Method sets the filter to retrieve HistoryInfo for PPV event based on
	 * expiry
	 * 
	 * @param expirationStatus
	 *            expiration status ::It could be
	 *            {@link #EXPIRATION_STATUS_NOT_EXPIRED}/
	 *            {@link #EXPIRATION_STATUS_EXPIRED}/
	 *            {@link #EXPIRATION_STATUS_ALL}
	 * 
	 * @throws IllegalArgumentException
	 *             If input passed is other than EXPIRATION_STATUS_NOT_EXPIRED/
	 *             EXPIRATION_STATUS_EXPIRED/ EXPIRATION_STATUS_ALL
	 */
	public abstract void setExpirationStatus(int expirationStatus);
}
