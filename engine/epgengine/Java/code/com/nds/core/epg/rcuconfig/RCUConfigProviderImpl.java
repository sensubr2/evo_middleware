/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.rcuconfig
 *  File Name           :  RCUConfigProviderImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.appbase.JNI;
import com.nds.epg.rcuconfig.*;
import com.nds.core.epg.rcuconfig.*;

/**
 * <p>
 * <code>RCUConfigProviderImpl</code> class for implementation of the
 * <code>RCUConfigProvider</code> interface which was used to hold the RCU
 * config related information
 * </p>
 */
public class RCUConfigProviderImpl implements RCUConfigProvider {

	private RCUConfigRequestInfo requestInfo;

	private RCUConfigResponseHandler responseHandler;

	private long sessionHandle;

	/*
	 * Constant for indicating the INVALID Handler.
	 */
	private static final long INVALID_HANDLE = 0;

	private static final byte RESPONSE_TYPE_DO_SELECT_DEVICE = 1;

	private static final byte RESPONSE_TYPE_DO_SELECT_BRAND = 2;

	private static final byte RESPONSE_TYPE_DO_WAKE_UP_DEVICE = 3;

	private static final byte RESPONSE_TYPE_DO_KEY_VALIDATION = 4;

	private static final byte RESPONSE_TYPE_ON_STATUS_CHANGED = 5;

	protected RCUConfigProviderImpl(RCUConfigRequestInfo requestInfo, RCUConfigListener listener) {
		validateRequestInfo(requestInfo, listener);
		this.requestInfo = requestInfo;
		this.responseHandler = new RCUConfigResponseHandler(listener);
		this.sessionHandle = INVALID_HANDLE;
	}

	/*
	 * Method to verify all mandatory parameter are set
	 */
	private void validateRequestInfo(RCUConfigRequestInfo requestInfo, RCUConfigListener listener) {
		if (requestInfo == null || listener == null) {
			throw new IllegalArgumentException();
		}
	}

	private class RCUConfigResponseHandler {
		/*
		 * Listener for notifying application of the RCU Config status
		 */
		private RCUConfigListener listener = null;

		public void response(final byte responseType, RCUConfigProvider provider,
			final byte deviceType, final int extraData) {
			if (null != listener) {
				if (responseType == RESPONSE_TYPE_DO_SELECT_DEVICE) {
					RCUConfigSelectDeviceInfo selectDevInfo = new RCUConfigSelectDeviceInfoImpl(deviceType,
							extraData /* number of device available */);

					listener.doSelectDevice(provider, selectDevInfo);
				} else if (responseType == RESPONSE_TYPE_DO_SELECT_BRAND) {
					RCUConfigSelectBrandInfo selectBrandInfo = new RCUConfigSelectBrandInfoImpl(deviceType,
							extraData /* brand_list_type_supported */);

					listener.doSelectBrand(provider, selectBrandInfo);
				} else if (responseType == RESPONSE_TYPE_DO_WAKE_UP_DEVICE) {
					RCUConfigWakeupInfo wakeupInfo = new RCUConfigWakeupInfoImpl(
							extraData /* number of wakeup key */);
					natGetWakeupInfo(wakeupInfo);

					listener.doDeviceWakeup(provider, wakeupInfo);
				} else if (responseType == RESPONSE_TYPE_DO_KEY_VALIDATION) {
					RCUConfigKeyValidationInfo validationInfo = new RCUConfigKeyValidationInfoImpl();
					natGetKeyValidationInfo(validationInfo);

					listener.doKeyValidation(provider, validationInfo);
				} else if (responseType == RESPONSE_TYPE_ON_STATUS_CHANGED) {
					RCUConfigStatus configStatus = new RCUConfigStatusImpl();
					natGetConfigStatus(configStatus);

					listener.onStatusChanged(provider, configStatus);
				}
			}
		}

		/**
		 * protected constructor
		 *
		 * @param listner
		 *            VoiceRecognitionListener
		 */
		protected RCUConfigResponseHandler(final RCUConfigListener listener) {
			this.listener = listener;
		}
	}

	public void start() throws RCUConfigException {
		/* Check whether application is trying to do the start again or not. */
		if (sessionHandle != INVALID_HANDLE) {
			throw new RCUConfigException(RCUConfigException.REQUEST_IN_PROGRESS);
		}
		RCUConfigError rcuConfigError = new RCUConfigError();
		final int ret = natStart(rcuConfigError);
		if (ret != JNI.OK) {
			throw new RCUConfigException(ret, rcuConfigError);
		}
	}

	public void stop() throws RCUConfigException {
		if (sessionHandle == INVALID_HANDLE) {
			throw new RCUConfigException(
					RCUConfigException.SESSION_NOT_STARTED_PREVIOUSLY);
		}
		RCUConfigError rcuConfigError = new RCUConfigError();
		final int ret = natStop(rcuConfigError);
		if (ret != JNI.OK) {
			throw new RCUConfigException(ret, rcuConfigError);
		}
	}

	public int restore() throws RCUConfigException {
		if (sessionHandle == INVALID_HANDLE) {
			throw new RCUConfigException(RCUConfigException.SESSION_NOT_STARTED_PREVIOUSLY);
		}

		final int restoreStatus = natRestore();
		if (restoreStatus != RCUConfigManager.RESTORE_NOT_REQUIRED
				&& restoreStatus != RCUConfigManager.RESTORE_INITIATED) {
			throw new RCUConfigException(restoreStatus);
		}
		return restoreStatus;
	}

	public RCUConfigFilter createRCUConfigFilter() {
		return new RCUConfigFilterImpl();
	}

	public RCUConfigRequestInfo getRequestInfo() {
		return this.requestInfo;
	}

	public RCUConfigDeviceInfo[] getDeviceInfo(RCUConfigFilter filter) throws RCUConfigException {
		if (filter == null) {
			throw new IllegalArgumentException();
		}

		RCUConfigDeviceInfo[] deviceInfo = new RCUConfigDeviceInfoImpl[0];

		final int devCount = natGetDeviceInfoCount(filter);
		if (devCount > 0) {
			deviceInfo = new RCUConfigDeviceInfoImpl[devCount];
			for (int i = 0; i < devCount; i++) {
				deviceInfo[i] = new RCUConfigDeviceInfoImpl();
			}

			final int ret = natGetDeviceInfo(deviceInfo);
			if (ret != JNI.OK) {
				throw new RCUConfigException(ret);
			}
		}
		return deviceInfo;
	}

	public void selectDevice(RCUConfigDeviceInfo device) throws RCUConfigException {
		if (device == null) {
			throw new IllegalArgumentException();
		}
		final int ret = natSelectDevice(device);
		if (ret != JNI.OK) {
			throw new RCUConfigException(ret);
		}
	}

	public int prepareBrandInfo(RCUConfigFilter filter) throws RCUConfigException {
		if (filter == null) {
			throw new IllegalArgumentException();
		}

		Integer brandCount = new Integer(0);
		final int ret = natPrepareBrandInfo(filter, brandCount);
		if (ret != JNI.OK) {
			throw new RCUConfigException(ret);
		}
		return brandCount.intValue();
	}

	public RCUConfigBrandInfo[] getBrandInfo(RCUConfigFilter filter) throws RCUConfigException {
		if (filter == null) {
			throw new IllegalArgumentException();
		}

		RCUConfigBrandInfo[] brandInfo = new RCUConfigBrandInfoImpl[0];
		final int brandCount = natGetBrandInfoCount(filter);
		if (brandCount > 0) {
			brandInfo = new RCUConfigBrandInfoImpl[brandCount];
			for (int i = 0; i < brandCount; i++) {
				brandInfo[i] = new RCUConfigBrandInfoImpl();
			}

			final int status = natGetBrandInfo(brandInfo);
			if (status != JNI.OK) {
				throw new RCUConfigException(status);
			}
		}
		return brandInfo;
	}

	public void selectBrand(int brandListType, RCUConfigBrandInfo brandInfo) throws RCUConfigException {
		if ((brandInfo == null) || ((brandListType != RCUConfigManager.BRAND_LIST_TYPE_POPULAR)
				&& (brandListType != RCUConfigManager.BRAND_LIST_TYPE_OTHER))) {
			throw new IllegalArgumentException();
		}

		final int ret = natSelectBrand(brandListType, brandInfo);
		if (ret != JNI.OK) {
			throw new RCUConfigException(ret);
		}
	}

	public void confirmWakeup() throws RCUConfigException {
		final int ret = natConfirmWakeup();
		if (ret != JNI.OK) {
			throw new RCUConfigException(ret);
		}
	}

	public void validationResult(RCUConfigKeyValidationInfo validationInfo) throws RCUConfigException {
		if (validationInfo == null
				|| validationInfo.getKeyValidationStatus() == RCUConfigKeyValidationInfo.VALIDATION_STATUS_UNDEF) {
			throw new IllegalArgumentException();
		}

		final int ret = natValidationResult(validationInfo);
		if (ret != JNI.OK) {
			throw new RCUConfigException(ret);
		}
	}

	/* Native methods */
	private native int natStart(RCUConfigError rcuConfigError);

	private native int natStop(RCUConfigError rcuConfigError);

	private native int natRestore();

	private native int natGetDeviceInfoCount(RCUConfigFilter filter);

	private native int natGetDeviceInfo(RCUConfigDeviceInfo[] deviceInfo);

	private native int natSelectDevice(RCUConfigDeviceInfo device);

	private native int natPrepareBrandInfo(RCUConfigFilter filter, Integer brandCount);

	private native int natGetBrandInfoCount(RCUConfigFilter filter);

	private native int natGetBrandInfo(RCUConfigBrandInfo[] brandInfo);

	private native int natSelectBrand(int brandListType, RCUConfigBrandInfo brandInfo);

	private native int natConfirmWakeup();

	private native int natValidationResult(RCUConfigKeyValidationInfo validationInfo);

	private native void natGetWakeupInfo(RCUConfigWakeupInfo wakeupInfo);

	private native void natGetKeyValidationInfo(RCUConfigKeyValidationInfo validationInfo);

	private native void natGetConfigStatus(RCUConfigStatus configStatus);
}
