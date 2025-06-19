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
 *  File Name           :  UserProfileProviderImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Manage User Profile provider information.
 *
 ******************************************************************************/
package com.nds.core.epg.user.upm;

import java.util.Vector;

import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;

import com.nds.epg.appbase.JNI;
import com.nds.epg.user.upm.PropertyChangeEvent;
import com.nds.epg.user.upm.PropertyChangeListener;
import com.nds.epg.user.upm.UserProfileException;
import com.nds.epg.user.upm.UserProfileProperty;
import com.nds.epg.user.upm.UserProfilePropertyDescription;
import com.nds.epg.user.upm.UserProfilePropertyType;
import com.nds.epg.user.upm.UserProfileProvider;
import com.nds.epg.user.upm.UserProfileRequest;
import com.nds.epg.user.upm.UserProfileResponse;

/**
 * <code>UserProfileProviderImpl</code> provides implementation for the
 * UserProfileProvider interface.
 */
public class UserProfileProviderImpl implements UserProfileProvider {

	private PropertyChangeHandler propertyChangeHandler = null;

	/**
	 * Default constructor
	 */
	public UserProfileProviderImpl() {
		propertyChangeHandler = new PropertyChangeHandler();
	}

	public UserProfileProperty createUserProfileProperty(final int propertyType) {
		if ((propertyType != UserProfilePropertyType.PROPERTY_TYPE_USER_RATING)
				&& (propertyType != UserProfilePropertyType.PROPERTY_TYPE_USER_RATING_POST)
				&& (propertyType != UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID)
				&& (propertyType != UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO)
				&& (propertyType != UserProfilePropertyType.PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO)
				&& (propertyType != UserProfilePropertyType.PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO)
				&& (propertyType != UserProfilePropertyType.PROPERTY_TYPE_VOD_CATALOG_ID)
				&& (propertyType != UserProfilePropertyType.PROPERTY_TYPE_TUNER_QUOTA_INFO)
				&& (propertyType != UserProfilePropertyType.PROPERTY_TYPE_DISK_QUOTA_INFO)
				&& (propertyType != UserProfilePropertyType.PROPERTY_TYPE_CMDC_REGION_ID)) {
			throw new IllegalArgumentException();
		}
		return new UserProfilePropertyImpl(propertyType);
	}

	public UserProfileRequest createUserProfileRequest(final int reqType,
			final UserProfileProperty[] property) {
		if ((property == null) || 
				(property.length <= 0) ||
				(reqType < UserProfileRequest.REQUEST_TYPE_GET) || 
				(reqType > UserProfileRequest.REQUEST_TYPE_GET_RECENT_DATA)) {
			throw new IllegalArgumentException();
		}
		if (!validateRequestInput(reqType, property)) {
			throw new IllegalArgumentException();
		}
		return new UserProfileRequestImpl(reqType, property);
	}

	public UserProfileResponse getUserProfileResponse(
			final UserProfileRequest request) throws UserProfileException {
		if (request == null) {
			throw new IllegalArgumentException();
		}
		/* validate the request object passed */
		((UserProfileRequestImpl) request).validateRequestObject();
		return new UserProfileResponseImpl(request);
	}

	public void addPropertyChangeListener(final int[] propertyType,
			final PropertyChangeListener listener) {
		if ((propertyType == null) || (propertyType.length <= 0)
				|| (listener == null)
				|| !validatePropertyTypeForMonitoring(propertyType)) {
			throw new IllegalArgumentException();
		}
		propertyChangeHandler.addPropertyChangeListener(propertyType, listener);
	}

	public void removePropertyChangeListener(final int[] propertyType,
			final PropertyChangeListener listener) {
		if ((propertyType == null) || (propertyType.length <= 0)
				|| (listener == null)
				|| !validatePropertyTypeForMonitoring(propertyType)) {
			throw new IllegalArgumentException();
		}
		if (JNI.ERROR == propertyChangeHandler.removePropertyChangeListener(
				propertyType, listener)) {
			throw new IllegalArgumentException();
		}
	}

	private boolean validateRequestInput(final int reqType,
			final UserProfileProperty[] property) {
		boolean ret = true;
		/* Validating the property input */
		for (int i = 0; i < property.length; i++) {
			if ((property[i] == null)
					|| ((property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_USER_RATING)
							&& (property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_USER_RATING_POST)
							&& (property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID)
							&& (property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO)
							&& (property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO)
							&& (property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO)
							&& (property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_VOD_CATALOG_ID)
							&& (property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_CMDC_REGION_ID)
							&& (property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_DISK_QUOTA_INFO)
							&& (property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_TUNER_QUOTA_INFO))
					|| ((reqType == UserProfileRequest.REQUEST_TYPE_SET) && (property[i]
							.getValue() == null) && (property[i].getType() != UserProfilePropertyType.PROPERTY_TYPE_USER_RATING_POST))) {
				ret = false;
				break;
			}
		}
		return ret;
	}

	private boolean validatePropertyTypeForMonitoring(final int[] propertyType) {
		boolean ret = true;
		for (int i = 0; i < propertyType.length; i++) {
			if ((propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_CMDC_SERVER_INFO)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_PRM_SERVER_INFO)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_VOD_CATALOG_ID)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_CMDC_REGION_ID)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_DISK_QUOTA_INFO)
					&& (propertyType[i] != UserProfilePropertyType.PROPERTY_TYPE_TUNER_QUOTA_INFO)) {
				ret = false;
				break;
			}
		}
		return ret;
	}

	/* Native methods */
	private static native void natSetPropertyChangeCallback(
			PropertyChangeHandler handler);

	private static native void natFillPropertyDescriptionInfo(
			UserProfilePropertyDescription[] propertyDesc);

	/* Inner class */
	private class PropertyChangeHandler {

		/**
		 * Property type mask for House hold Id info
		 */
		public static final int PROPERTY_MASK_HOUSE_HOLD_ID = 0x0001;

		/**
		 * Property type mask for CMDC server info
		 */
		public static final int PROPERTY_MASK_CMDC_SERVER_INFO = 0x0002;

		/**
		 * Property type mask for UPM server info
		 */
		public static final int PROPERTY_MASK_UPM_SERVER_INFO = 0x0004;

		/**
		 * Property type mask for PPS server info
		 */
		public static final int PROPERTY_MASK_PPS_SERVER_INFO = 0x0008;

		/**
		 * Property type mask for Subscription status NPVR
		 */
		public static final int PROPERTY_MASK_NPVR_SUBSCRIPTION_INFO = 0x0010;

		/**
		 * Property type mask for VOD Catalog ID
		 */
		public static final int PROPERTY_MASK_VOD_CATALOG_ID = 0x0020;

		/**
		 * Property type mask for PPS server info
		 */
		public static final int PROPERTY_MASK_PRM_SERVER_INFO = 0x0040;

		/**
		 * Property type mask for TBR subscription status
		 */
		public static final int PROPERTY_MASK_TBR_SUBSCRIPTION_INFO = 0x0080;

		/**
		 * Property type mask for disk quota status
		 */
		public static final int PROPERTY_MASK_DISK_QUOTA_INFO = 0x0100;

		/**
		 * Property type mask for tuner quota status
		 */
		public static final int PROPERTY_MASK_TUNER_QUOTA_INFO = 0x0200;

		/**
		 * Property type mask for RESTART subscription status
		 */
		public static final int PROPERTY_MASK_RESTART_SUBSCRIPTION_INFO = 0x0400;

		/**
		 * Vector for listener list
		 */
		private Vector propertyChangeListenerList = null;

		/**
		 * Maintains the handler state
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/**
		 * Callback method for native method
		 */
		public void propertyChangeEvent(final int propertyMask,
				final int numProperty) {
			final UserProfilePropertyDescription[] propDesc = new UserProfilePropertyDescriptionImpl[numProperty];

			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			fillPropertyDescriptionInfo(propDesc, propertyMask);

			int numPropertyChanged = 0;
			int propertyMaskToNotify = 0;
			for (int i = 0; i < propertyChangeListenerList.size(); i++) {
				propertyMaskToNotify = ((AbstractListener) propertyChangeListenerList
						.elementAt(i)).getListenerData();
				numPropertyChanged = getNoOfPropertyChanged(propDesc,
						propertyMaskToNotify);
				if (numPropertyChanged > 0) {
					if (((AbstractListener) (propertyChangeListenerList
							.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
						((PropertyChangeListener) (((AbstractListener) (propertyChangeListenerList
								.elementAt(i))).getListener()))
								.notifyPropertyChange(createPropertyChangeEvent(
										propDesc, propertyMaskToNotify,
										numPropertyChanged));
					}
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(propertyChangeListenerList);
				if (propertyChangeListenerList.size() == 0) {
					natSetPropertyChangeCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/**
		 * Protected constructor
		 */
		protected PropertyChangeHandler() {
			propertyChangeListenerList = new Vector(0, 5);
		}

		public void addPropertyChangeListener(final int[] propertyType,
				final PropertyChangeListener listener) {

			if (propertyChangeListenerList.size() == 0) {
				natSetPropertyChangeCallback(propertyChangeHandler);
			}

			final int propertyMask = getPropertyMaskFromArrayOfProperties(propertyType);

			AbstractListener obj = AbstractListenerUtil.getAbstractListener(
					propertyChangeListenerList, listener);
			if (null == obj) {
				int listenerState = AbstractListenerUtil.STATE_INACTIVE;
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					listenerState = AbstractListener.STATE_TO_ADD;
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					listenerState = AbstractListener.STATE_ALIVE;
				}
				obj = new AbstractListener(listener, listenerState,
						propertyMask);
				propertyChangeListenerList.addElement(obj);
			} else {
				obj.setListenerData(obj.getListenerData() | propertyMask);
			}
		}

		public int removePropertyChangeListener(final int[] propertyType,
				final PropertyChangeListener listener) {
			if (propertyChangeListenerList.size() <= 0) {
				return JNI.ERROR; // No Listener registered
			}

			final AbstractListener obj = AbstractListenerUtil
					.getAbstractListener(propertyChangeListenerList, listener);
			if (null == obj) {
				return JNI.ERROR; // Listener not present
			}

			final int propertyMask = getPropertyMaskFromArrayOfProperties(propertyType);

			int listenerData = obj.getListenerData();
			if (0 == (listenerData & propertyMask)) {
				return JNI.ERROR; // property type not added in listener
			} else if (0 != (listenerData & ~propertyMask)) {
				listenerData &= ~propertyMask; // update the listener data
				obj.setListenerData(listenerData);
				return JNI.OK;
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				obj.setState(AbstractListener.STATE_TO_REMOVE);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				propertyChangeListenerList.removeElement(obj);
			}

			if (propertyChangeListenerList.size() == 0) {
				natSetPropertyChangeCallback(null);
			}
			return JNI.OK;
		}

		private void createPropertyDescriptionInfo(
				final UserProfilePropertyDescription[] propDesc,
				final int propertyIndex, final int propertyType) {
			final UserProfileProperty property = new UserProfilePropertyImpl(propertyType);
			property.setValue(UserProfilePropertyImpl
					.createPropertyValueObject(propertyType));
			propDesc[propertyIndex] = new UserProfilePropertyDescriptionImpl(property);
		}

		private void fillPropertyDescriptionInfo(
				final UserProfilePropertyDescription[] propDesc,
				final int propertyMask) {
			int propertyIndex = 0;
			if (PROPERTY_MASK_HOUSE_HOLD_ID == (propertyMask & PROPERTY_MASK_HOUSE_HOLD_ID)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID);
				propertyIndex++;
			}
			if (PROPERTY_MASK_CMDC_SERVER_INFO == (propertyMask & PROPERTY_MASK_CMDC_SERVER_INFO)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_CMDC_SERVER_INFO);
				propertyIndex++;
			}
			if (PROPERTY_MASK_UPM_SERVER_INFO == (propertyMask & PROPERTY_MASK_UPM_SERVER_INFO)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO);
				propertyIndex++;
			}
			if (PROPERTY_MASK_PPS_SERVER_INFO == (propertyMask & PROPERTY_MASK_PPS_SERVER_INFO)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO);
				propertyIndex++;
			}
			if (PROPERTY_MASK_NPVR_SUBSCRIPTION_INFO == (propertyMask & PROPERTY_MASK_NPVR_SUBSCRIPTION_INFO)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO);
				propertyIndex++;
			}
			if (PROPERTY_MASK_VOD_CATALOG_ID == (propertyMask & PROPERTY_MASK_VOD_CATALOG_ID)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_VOD_CATALOG_ID);
				propertyIndex++;
			}
			if (PROPERTY_MASK_PRM_SERVER_INFO == (propertyMask & PROPERTY_MASK_PRM_SERVER_INFO)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_PRM_SERVER_INFO);
				propertyIndex++;
			}
			if (PROPERTY_MASK_TBR_SUBSCRIPTION_INFO == (propertyMask & PROPERTY_MASK_TBR_SUBSCRIPTION_INFO)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO);
				propertyIndex++;
			}
			if (PROPERTY_MASK_DISK_QUOTA_INFO == (propertyMask & PROPERTY_MASK_DISK_QUOTA_INFO)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_DISK_QUOTA_INFO);
				propertyIndex++;
			}
			if (PROPERTY_MASK_TUNER_QUOTA_INFO == (propertyMask & PROPERTY_MASK_TUNER_QUOTA_INFO)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_TUNER_QUOTA_INFO);
				propertyIndex++;
			}
			if (PROPERTY_MASK_RESTART_SUBSCRIPTION_INFO == (propertyMask & PROPERTY_MASK_RESTART_SUBSCRIPTION_INFO)) {
				createPropertyDescriptionInfo(propDesc, propertyIndex,
						UserProfilePropertyType.PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO);
				propertyIndex++;
			}
			natFillPropertyDescriptionInfo(propDesc);
		}

		private int getNoOfPropertyChanged(
				final UserProfilePropertyDescription[] propDesc,
				final int propertyMask) {
			int numPropertyChanged = 0;
			int propMask = 0;
			for (int i = 0; i < propDesc.length; i++) {
				propMask = getPropertyMask(propDesc[i].getUserProfileProperty()
						.getType());
				if (propMask == (propertyMask & propMask)) {
					numPropertyChanged++;
				}
			}
			return numPropertyChanged;
		}

		/*
		 * Creating the property description object for only changed and
		 * registered proeprties
		 */
		private PropertyChangeEvent createPropertyChangeEvent(
				final UserProfilePropertyDescription[] propDesc,
				final int propertyMask, final int numPropertyChanged) {
			UserProfilePropertyDescription[] propDesc1 = new UserProfilePropertyDescription[numPropertyChanged];
			int propIndex = 0;
			for (int i = 0; i < propDesc.length; i++) {
				final int propMask = getPropertyMask(propDesc[i]
						.getUserProfileProperty().getType());
				if (propMask == (propertyMask & propMask)) {
					propDesc1[propIndex++] = propDesc[i];
				}
			}
			return new PropertyChangeEventImpl(propDesc1);
		}

		private int getPropertyMaskFromArrayOfProperties(
				final int[] propertyType) {
			int propertyMask = 0;
			for (int i = 0; i < propertyType.length; i++) {
				propertyMask |= getPropertyMask(propertyType[i]);
			}
			return propertyMask;
		}

		private int getPropertyMask(final int propertyType) {
			int mask = 0;
			switch (propertyType) {
			case UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID:
				mask = PROPERTY_MASK_HOUSE_HOLD_ID;
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_CMDC_SERVER_INFO:
				mask = PROPERTY_MASK_CMDC_SERVER_INFO;
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO:
				mask = PROPERTY_MASK_UPM_SERVER_INFO;
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO:
				mask = PROPERTY_MASK_PPS_SERVER_INFO;
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
				mask = PROPERTY_MASK_NPVR_SUBSCRIPTION_INFO;
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_VOD_CATALOG_ID:
				mask = PROPERTY_MASK_VOD_CATALOG_ID;
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_PRM_SERVER_INFO:
				mask = PROPERTY_MASK_PRM_SERVER_INFO;
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO:
				mask = PROPERTY_MASK_TBR_SUBSCRIPTION_INFO;
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_DISK_QUOTA_INFO:
				mask = PROPERTY_MASK_DISK_QUOTA_INFO;
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_TUNER_QUOTA_INFO:
				mask = PROPERTY_MASK_TUNER_QUOTA_INFO;
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO:
				mask = PROPERTY_MASK_RESTART_SUBSCRIPTION_INFO;
				break;
			default:
				break;
			}
			return mask;
		}
	}
}
//[FEATURE_DUPM_SUPPORT_END]//
