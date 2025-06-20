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
 *  Task/Module Name    :  com.nds.core.epg.xtvsi   							*
 *  File Name           :  HistoryInfoFilterImpl.java          					*
 *  Author              :  SHIV KEDIA                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with PPV History info filters    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*

 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.videoguard.EntitlementType;
import com.nds.epg.xtvsi.HistoryInfoFilter;

/**
 * <p>
 * <code>HistoryInfoFilterImpl</code> will implements the
 * <code>HistoryInfoFilter</code> interface.
 * </p>
 *
 */
public class HistoryInfoFilterImpl extends HistoryInfoFilter {

	private int contentTypeMask;

	private int viewType;

	private int recordCount;
	
	private int entitlementType;
	
	private int expirationStatus;

	/**
	 * Method returns the content type set to the HistoryInfoFilter. It could be
	 * one of CONTENT_TYPE_VOD_MASK/CONTENT_TYPE_PDL_MASK/CONTENT_TYPE_PPV_MASK/
	 * CONTENT_TYPE_GROUP_MASK/CONTENT_TYPE_BUY_TO_OWN_MASK/
	 * CONTENT_TYPE_GROUP_BUY_TO_OWN_MASK or it could be OR of
	 * above i.e MASK of any of above.
	 *
	 * @return the contentType
	 */
	public int getContentType() {
		return this.contentTypeMask;
	}

	/**
	 * Method sets the contentType for HistoryInfoList. it could be
	 * CONTENT_TYPE_VOD_MASK/CONTENT_TYPE_PDL_MASK/ CONTENT_TYPE_PPV_MASK/
	 * CONTENT_TYPE_GROUP_MASK/CONTENT_TYPE_BUY_TO_OWN_MASK/
	 * CONTENT_TYPE_GROUP_BUY_TO_OWN_MASK or MASK of all.
	 *
	 * @param contentType
	 *            content type for HistoryInfoFilter i.e. VOD/PDL/DSAT/GROUP
	 */
	public void setContentType(final int contentType)
			throws InvalidParameterException {
		if ((contentType < CONTENT_TYPE_VOD_MASK)
				|| (contentType > (CONTENT_TYPE_PPV_MASK
						| CONTENT_TYPE_PDL_MASK | CONTENT_TYPE_VOD_MASK
						| CONTENT_TYPE_GROUP_MASK | CONTENT_TYPE_BUY_TO_OWN_MASK
						| CONTENT_TYPE_GROUP_BUY_TO_OWN_MASK | CONTENT_TYPE_GROUP_ISU_MASK))) {
			throw new InvalidParameterException(0,
					"wrong History Info content type mask");
		}
		this.contentTypeMask = contentType;
	}

	/**
	 * Method returns the view type set in the History Info Filter. It could be
	 * VIEW_TYPE_VIEWED/VIEW_TYPE_NOT_VIEWED/VIEW_TYPE_ALL
	 *
	 * @return view type set for HistoryInfoFilter
	 */
	public int getViewType() {
		return this.viewType;
	}

	/**
	 * Method sets the filter to retrieve HistoryInfo for PPV event those are
	 * Viewed / Not viewed / Both
	 *
	 * @param viewType
	 *            view type ::It could be
	 *            VIEW_TYPE_VIEWED/VIEW_TYPE_NOT_VIEWED/VIEW_TYPE_ALL
	 * @throws InvalidParameterException
	 */
	public void setViewType(final int viewType) throws InvalidParameterException {
		if ((viewType < VIEW_TYPE_VIEWED) || (viewType > VIEW_TYPE_ALL)) {
			throw new InvalidParameterException(0,
					"wrong History Info View Type Value");
		}
		this.viewType = viewType;
	}

	public void setMaxRecordCount(final int recordCount){
		if (recordCount <= 0) {
			throw new IllegalArgumentException();
		}
		this.recordCount = recordCount;
	}

	public int getMaxRecordCount(){
		return recordCount;
	}

	public void setEntitlementType(final int entitlementType) {
		if ((entitlementType < EntitlementType.ENTITLEMENT_SUBSCRIPTION_MASK)
				|| (entitlementType > (EntitlementType.ENTITLEMENT_SUBSCRIPTION_MASK | EntitlementType.ENTITLEMENT_IPPV_MASK))) {
			throw new IllegalArgumentException();
		}
		this.entitlementType = entitlementType;
	}

	public int getEntitlementType() {
		return this.entitlementType;
	}
	
	public void setExpirationStatus(final int expirationStatus) {
		if ((expirationStatus < EXPIRATION_STATUS_NOT_EXPIRED)
				|| (expirationStatus > EXPIRATION_STATUS_ALL)) {
			throw new IllegalArgumentException();
		}
		this.expirationStatus = expirationStatus;
	}

	public int getExpirationStatus() {
		return this.expirationStatus;
	}
}
