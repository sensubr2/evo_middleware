//[FEATURE_DUPM_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.user.upm
 *  File Name           :  UserProfilePropertyImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Manage User Profile property information.
 *
 ******************************************************************************/
package com.nds.core.epg.user.upm;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.epg.appbase.Locator;
import com.nds.epg.user.upm.UserProfileProperty;
import com.nds.epg.user.upm.UserProfilePropertyFilterTypes;
import com.nds.epg.user.upm.UserProfilePropertyType;

/**
 * <code>UserProfilePropertyImpl</code> provides implementation for the
 * UserProfileProperty interface.
 */
public class UserProfilePropertyImpl implements UserProfileProperty {
	private Hashtable requestHashTable;
	private FilterData filter;
	private Object propertyValue;
	private int propertyType;

	/**
	 * Protected constructor
	 */
	protected UserProfilePropertyImpl(final int propertyType) {
		this.propertyType = propertyType;
		this.propertyValue = null;
		this.requestHashTable = null;
		this.filter = null;
	}

	public int getType() {
		return this.propertyType;
	}

	public Object getValue() {
		return this.propertyValue;
	}

	public void setValue(final Object value) {
		if ((value == null) || (validatePropertyValue(value) != true)) {
			throw new IllegalArgumentException();
		}
		this.propertyValue = value;
	}

	public Hashtable getInputData() {
		return this.requestHashTable;
	}

	public void setInputData(final Hashtable reqData) {
		if (reqData == null) {
			throw new IllegalArgumentException();
		}

		final int size = reqData.size();
		if (size == 0) {
			throw new IllegalArgumentException();
		}

		// 2. Create the FilterData object
		this.filter = new FilterData(size);

		// 3. Copy the filter type and data object corresponding to that in the
		// above created FilterData object.
		int count = 0;
		final Enumeration keySet = reqData.keys();
		Object value = null;
		Integer key = null;

		while (keySet.hasMoreElements()) {
			key = (Integer) keySet.nextElement();

			// 4. Get the value corresponding to this key.
			value = reqData.get(key);

			// validate the value and key passed.
			if (validateHashValue(key.intValue(), value) == true) {
				// 5. Save these values in the array.
				this.filter.type[count] = key.intValue();
				this.filter.data[count] = value;
				count++;
			} else {
				throw new IllegalArgumentException();
			}
		}

		this.requestHashTable = reqData;
	}

	protected static Object createPropertyValueObject(final int propertyType) {
		Object obj = null;
		switch (propertyType) {
		case UserProfilePropertyType.PROPERTY_TYPE_USER_RATING:
		case UserProfilePropertyType.PROPERTY_TYPE_USER_RATING_POST:
		case UserProfilePropertyType.PROPERTY_TYPE_DISK_QUOTA_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_TUNER_QUOTA_INFO:
			obj = new Integer(0);
			break;
		case UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID:
		case UserProfilePropertyType.PROPERTY_TYPE_VOD_CATALOG_ID:
		case UserProfilePropertyType.PROPERTY_TYPE_CMDC_REGION_ID:
			obj = new String();
			break;
		case UserProfilePropertyType.PROPERTY_TYPE_CMDC_SERVER_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_PRM_SERVER_INFO:
			obj = new ServerInfoImpl();
			break;
		case UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO:
			obj = new SubscriptionInfoImpl();
			break;
		default:
			break;
		}
		return obj;
	}

	/*
	 * Method to validate the key value pair passed by application.
	 */
	private boolean validateHashValue(final int key, final Object value) {
		boolean retVal = false;

		switch (key) {
		case UserProfilePropertyFilterTypes.LOCATOR:
			/* Currently only IP Event locator and Group Event Locator are allowed for logging */
			if (value instanceof Locator) {
				int locType = ((Locator) value).getType();
				if (locType == Locator.LOCATOR_TYPE_IP_EVENT || locType == Locator.LOCATOR_TYPE_GROUP_CONTENT) {
					retVal = true;
				}
			}
			break;
		case UserProfilePropertyFilterTypes.PROFILE_ID:
		case UserProfilePropertyFilterTypes.PANEL_ID:
		case UserProfilePropertyFilterTypes.STAR_RATING_RANKING:
		case UserProfilePropertyFilterTypes.LIKE_OR_DISLIKE:
			if (value instanceof Integer) {
				retVal = true;
			}
			break;
		default:
			break;
		}

		return retVal;
	}

	/*
	 * Method to validate the input value passed by application.
	 */
	private boolean validatePropertyValue(final Object value) {
		boolean retVal = false;

		switch (this.propertyType) {
		case UserProfilePropertyType.PROPERTY_TYPE_USER_RATING:
		case UserProfilePropertyType.PROPERTY_TYPE_USER_RATING_POST:
		case UserProfilePropertyType.PROPERTY_TYPE_DISK_QUOTA_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_TUNER_QUOTA_INFO:
			if ((value instanceof Integer) == true) {
				retVal = true;
			}
			break;
		case UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID:
		case UserProfilePropertyType.PROPERTY_TYPE_VOD_CATALOG_ID:
		case UserProfilePropertyType.PROPERTY_TYPE_CMDC_REGION_ID:
			if ((value instanceof String) == true) {
				retVal = true;
			}
			break;
		case UserProfilePropertyType.PROPERTY_TYPE_CMDC_SERVER_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_PRM_SERVER_INFO:
			if ((value instanceof ServerInfoImpl) == true) {
				retVal = true;
			}
			break;
		case UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO:
		case UserProfilePropertyType.PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO:
			if ((value instanceof SubscriptionInfoImpl) == true) {
				retVal = true;
			}
			break;
		default:
			break;
		}
		return retVal;
	}

	/*
	 * Private class for storing the key and object array passed as part of
	 * {@link #setInputData(Hashtable)} API.
	 */
	private class FilterData {
		public Object[] data;
		public int[] type;

		public FilterData(final int numOfDataElements) {
			type = new int[numOfDataElements];
			data = new Object[numOfDataElements];
		}
	}
}
//[FEATURE_DUPM_SUPPORT_END]//

