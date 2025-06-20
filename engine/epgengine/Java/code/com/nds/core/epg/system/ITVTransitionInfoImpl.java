package com.nds.core.epg.system;

import java.util.Hashtable;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_START]//
import com.nds.core.epg.system.remoteaction.RemoteActionManagerImpl;
//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_END]//
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.core.epg.xtvsi.rcm.ConflictInfoImpl;
import com.nds.core.event.CoreKeyEvent;
import com.nds.core.pluggable.device.Device;
//[FEATURE_PLUGGABLE_DEVICE_START]//
import com.nds.core.pluggable.device.DeviceImpl;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDeviceImpl;
import com.nds.core.pluggable.device.WifiDeviceImpl;
import com.nds.core.pluggable.device.BluetoothDeviceImpl;
//[FEATURE_PLUGGABLE_DEVICE_END]//
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.rtctimer.RTCTimer;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.system.CallerIDDetailsInfo;
import com.nds.epg.system.DeviceStatusInfo;
import com.nds.epg.system.ITVExitReasonCode;
import com.nds.epg.system.ITVTransitionInfo;
import com.nds.epg.system.ModemLineStatusInfo;
import com.nds.epg.system.PPCInfo;
import com.nds.epg.system.TransitionException;
import com.nds.core.epg.rtctimer.RTCTimerImpl;
//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_START]//
import com.nds.epg.system.remoteaction.RemoteActionDataEvent;
import com.nds.epg.system.remoteaction.RemoteActionManager;
//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_END]//
import com.nds.epg.xtvsi.rcm.ConflictInfo;
//[FEATURE_UNIFIED_CONFLICT_HANDLING_START]//
import com.nds.core.epg.rcm.ConflictEventImpl;
//[FEATURE_UNIFIED_CONFLICT_HANDLING_END]//

/**
 * <code> ITVTransitionInfoImp </code>Implements the interface to provide Itv
 * transition information.
 * <p>
 * This interface provides APIs to change or retreive the screen format and the
 * video output formats of the SCART connector.
 * </p>
 */

public class ITVTransitionInfoImpl implements ITVTransitionInfo {

	public static final boolean featureEnabled = true;

	/**
	 * Get the selected event details from the interactive applciation.
	 * 
	 * @throws TransitionException
	 */
	public EventLocator getInteractiveBookingLocator()
			throws TransitionException {
		final EventLocator eventLocator = new DVBEventLocatorImpl();

		final int ret = natGetInteractiveBookingLocator(eventLocator);
		if ((ret == JNI.ERROR) || (eventLocator == null)) {
			throw new TransitionException(TransitionException.LOCATOR_NOT_FOUND);
		}
		return eventLocator;
	}

	public EventLocator getNotifiedReminderEventLocator()
			throws TransitionException {
		final EventLocator xtvEventLocator = new XTVEventLocatorImpl();

		final int ret = natGetNotifiedReminderEventLocator(xtvEventLocator);
		if ((ret == JNI.ERROR) || (xtvEventLocator == null)) {
			throw new TransitionException(TransitionException.LOCATOR_NOT_FOUND);
		}
		return xtvEventLocator;
	}

	public PPCInfo getNotifiedPPCInfo() throws TransitionException {
		final PPCInfo ppcInfo = new PPCInfoImpl();

		final int ret = natGetPPCInfo(ppcInfo);
		if ((ret == JNI.ERROR) || (ppcInfo == null)) {
			throw new TransitionException(
					TransitionException.DATA_NOT_AVAILABLE);
		}
		return ppcInfo;
	}

	/**
	 * Get the previously watched service locator from JEPG. This service will
	 * be set as the last watched service in Appmanager before launch the iApp.
	 * 
	 * @throws TransitionException
	 */
	public void setPrevWatchedServiceLocator(final ServiceLocator serviceLocator)
			throws TransitionException {
		if ((serviceLocator != null)
				&& (serviceLocator.getType() == Locator.LOCATOR_TYPE_DVB_SERVICE)
				|| (serviceLocator.getType() == Locator.LOCATOR_TYPE_DVB_REF_SERVICE)
				|| (serviceLocator.getType() == Locator.LOCATOR_TYPE_DVB_TS_SERVICE)) {
			natSetPrevViewedService(serviceLocator);
		} else {
			throw new TransitionException(
					TransitionException.INVALID_PARAMETER,
					"Invalid service locator");
		}
	}

	/**
	 * If there is a Itv Transition happened,This function will return a service
	 * locator so that Application can tune to that service.
	 * 
	 * @throws TransitionException
	 */
	public DVBServiceLocator getForceTuneServiceLocator()
			throws TransitionException {
		final DVBServiceLocator serviceLocator = new DVBServiceLocatorImpl();
		final int ret = natGetForceTuneLocator( serviceLocator );

		if ((ret == JNI.ERROR) || (serviceLocator == null)) {
			throw new TransitionException(TransitionException.LOCATOR_NOT_FOUND);
		}
		return serviceLocator;
	}

	/**
	 * This function will return a Data2Ird EPG data
	 * 
	 */
	public Hashtable getData2IRDEPGData() throws TransitionException {

		Hashtable epgData = null;
		int retVal = JNI.OK;
		// Create the event Cache list.
		final int size = natGetData2IRDEPGDataListSize();

		// If list size is greater than 0, then only add the info objects.
		if (size > 0) {
			Integer[] data2IrdEpgCompActionType = new Integer[size];
			byte[][] data2IrdEpgPayload = new byte[size][];

			for (int i = 0; i < size; i++) {
				data2IrdEpgCompActionType[i] = new Integer(0);
			}

			retVal = natGetData2IRDEPGDataPayload(data2IrdEpgCompActionType,
					data2IrdEpgPayload, size);

			if (retVal == JNI.OK) {
				epgData = new Hashtable(size);
				for (int i = 0; i < size; i++) {
					//In hashtable cannot insert the NULL element. Hence creating dummy byte array object
					if (data2IrdEpgPayload[i] == null) {
						data2IrdEpgPayload[i] = new byte[]{(byte) 0xff};
					}
					epgData.put(data2IrdEpgCompActionType[i],
							data2IrdEpgPayload[i]);
				}
			} else {
				throw new TransitionException(
						TransitionException.DATA_NOT_AVAILABLE);
			}
		} else {
			throw new TransitionException(
					TransitionException.DATA_NOT_AVAILABLE);
		}
	  return epgData;
	}

	/**
	 * This API returns the reason for itv Exit, whether it happened on key
	 * press or other system event like Autostandby or Thermal state change etc.
	 * 
	 * @throws TransitionException
	 */
	public int getITVExitReasonCode() {
		return natGetITVExitReasonCode();
	}
	

    /* (non-Javadoc)
     * @see com.nds.epg.system.ITVTransitionInfo#getITVExitStatusCode()
     */
    public int getITVExitStatusCode() {
        return natGetLastITVExitStatusCode();
    }

    /**
	 * This API returns the KEY EVENT CODE that caused ITV to exit.
	 * 
	 * @return ITV exit key code.
	 * @throws TransitionException
	 *             If key code is queried for non key events (other than key
	 *             press) like THERMAL_STATE_CHANGE, CONFLICT etc.
	 */
	public CoreKeyEvent getITVExitKeyCode() throws TransitionException {
		final int exitKeyCode = natGetITVExitKeyCode();

		if (exitKeyCode == JNI.ERROR) {
			throw new TransitionException(
					TransitionException.NON_KEY_PRESS_EVENT,
					"Non key press event");
		}
		return new CoreKeyEvent(exitKeyCode);
	}

	/**
	 * This API returns the MULTI KEY combination that caused ITV to exit. API
	 * should be called after checking ITV is exited by EV_FP_KEY_MULTI.
	 * 
	 * @return MULTI KEY combination for last pressed EV_FP_KEY_MULTI key or 0
	 *         if no key is pressed. This is mask of the all keys which have
	 *         been pressed. e.g. to extract the keys from this mask one can use
	 *         this following approach. 
	 *         if ((keyCombination & FP_POWER) != 0) {
	 *         		// Standby key pressed 
	 *         } 
	 *         if ((keyCombination & FP_GUIDE) != 0) {
	 *         		// Guid key pressed 
	 *         }
	 */
	public int getMultiKeyCombination() {
		return natGetMultiKeyCombination();
	}

	/**
	 * This API returns the conflict info object when the ITV exit reason code
	 * is CONFLICT.
	 * 
	 * @return ConflictInfo which contains Conflict Identifier and conflict
	 *         Type.
	 * 
	 * @throws ConflictException
	 * 
	 *             See com.nds.epg.xtvsi.rcm.ConflictType for conflict Types See
	 *             com.nds.epg.system.ITVExitReasonCode for reason codes
	 */
	public ConflictInfo getConflictInfo() throws TransitionException {
		final ConflictInfo confInfo = new ConflictInfoImpl();

		final int ret = natGetITVExitConflictInfo(confInfo);
		if (ret == JNI.ERROR) {
			throw new TransitionException(0, "No Conflict Info available");
		}
		return confInfo;
	}

//[FEATURE_UNIFIED_CONFLICT_HANDLING_START]//
/*
 * (non-Javadoc)
 * @see com.nds.epg.system.ITVTransitionInfo#getConflictEvent()
 */
	
	public Object getConflictEvent() throws TransitionException {
		final ConflictEventImpl conflictEvent = new ConflictEventImpl();
        final Integer locType = new Integer(Locator.LOCATOR_TYPE_UNKNOWN);
		int retVal = natGetITVExitConflictEvent(conflictEvent, locType);

		if (JNI.OK != retVal) {
			throw new TransitionException(0, "No Conflict Info available");
		}
		
		retVal = conflictEvent.getiTVExitConflictInitiator(locType.intValue());
		if (JNI.OK != retVal) {
			throw new TransitionException(0, "No Conflict initiator available");
		}
		
		return conflictEvent;
	}
//[FEATURE_UNIFIED_CONFLICT_HANDLING_END]//

	/* Returns the information of the device caused ITV exit. */
	public DeviceStatusInfo getDeviceStatusInfo() throws TransitionException {
		final DeviceStatusInfo deviceStatusInfo = new DeviceStatusInfoImpl();
		final int ret = natGetITVExitDeviceStatusInfo(deviceStatusInfo);

		if (ret == JNI.ERROR) {
			throw new TransitionException(
					TransitionException.DATA_NOT_AVAILABLE);
		}
		return deviceStatusInfo;
	}

	/**
	 * This method returns whether the interactive application url trigger
	 * pending or not
	 */
	public boolean IsITVUrlTriggerPending() {
		return natIsITVUrlTriggerPending();
	}

	/**
	 * Check if the reset EMM was received
	 */
	public boolean IsResetRequestPending() {
		return natIsResetEMMReceived();
	}

	/**
	 * See com.nds.epg.system.ITVTransitionInfo.java# for more information
	 */
	public CallerIDDetailsInfo getCallerIDDetails() {
		//[FEATURE_CALLER_ID_SUPPORT_START]//
		if (featureEnabled) {
			final CallerIDDetailsInfoImpl callerIDDetailsInfo = new CallerIDDetailsInfoImpl();

			return callerIDDetailsInfo;
		} else
		//[FEATURE_CALLER_ID_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_CALLER_ID_SUPPORT);
		}
	}

	/**
	 * See com.nds.epg.system.ITVTransitionInfo.java# for more information
	 */
	public ModemLineStatusInfo getModemLineStatusInfo() {
		//[FEATURE_CALLER_ID_SUPPORT_START]//
		if (featureEnabled) {
			final ModemLineStatusInfoImpl ModemLineStatusInfo = new ModemLineStatusInfoImpl();

			return ModemLineStatusInfo;
		} else
		//[FEATURE_CALLER_ID_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_CALLER_ID_SUPPORT);
		}
	}

	public Device getDevice() throws TransitionException {
		//[FEATURE_PLUGGABLE_DEVICE_START]//
		if (featureEnabled) {
			int jRet = JNI.ERROR;
			int deviceType = DeviceType.UNKNOWN;
			int reasonCode = ITVExitReasonCode.UNKNOWN;
			DeviceImpl device = null;

			reasonCode = getITVExitReasonCode();

			if ((reasonCode == ITVExitReasonCode.ITV_EXIT_REASON_DEVICE_ATTACHED)
					|| (reasonCode == ITVExitReasonCode.ITV_EXIT_REASON_DEVICE_DETACHED)) {
				deviceType = natGetDeviceType();

				if (deviceType == DeviceType.MASS_STORAGE) {
					final StorageDeviceImpl storageDevice = new StorageDeviceImpl();
					jRet = natGetStorageDevice((StorageDeviceImpl) storageDevice);
					device = storageDevice;
				} else if (deviceType == DeviceType.WIFI) {
					final WifiDeviceImpl wifiDevice = new WifiDeviceImpl();
					jRet = natGetWifiDevice((WifiDeviceImpl) wifiDevice);
					device = wifiDevice;
				} else if (deviceType == DeviceType.BLUETOOTH) {
					final BluetoothDeviceImpl bluetoothDevice = new BluetoothDeviceImpl();
					jRet = natGetDevice((BluetoothDeviceImpl) bluetoothDevice);
					device = bluetoothDevice;
				} else {
					final DeviceImpl nonStoragedevice = new DeviceImpl();
					jRet = natGetDevice((DeviceImpl) nonStoragedevice);
					device = nonStoragedevice;
				}
			}
			if ((jRet == JNI.ERROR) || (device == null)) {
				throw new TransitionException(
						TransitionException.DEVICE_NOT_FOUND);
			}
			return device;
		} else
		//[FEATURE_PLUGGABLE_DEVICE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PLUGGABLE_DEVICE);
		}
	}

	//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_START]//
	public RemoteActionDataEvent getRemoteActionData() {
		final Integer source = new Integer(0);
		final Integer actionType = new Integer(0);

		final RemoteActionManagerImpl remoteActionManager = (RemoteActionManagerImpl) RemoteActionManager
				.getInstance();

		natGetRemoteActionSourceAndType(source, actionType);

		return remoteActionManager.getRemoteActionData(source.shortValue(),
				actionType.shortValue());
	}

	//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_END]//

	public boolean isDisplayLanguageChanged() {
		return natIsDisplayLanguageChanged();
	}

	/**
	 * Method to get Real time clock timer which has expired
	 * @throws TransitionException
	 *             if timer information not available
	 */
	public RTCTimer getRTCTimer() throws TransitionException	{
		int jRet = JNI.ERROR;
		RTCTimerImpl rtcTimer = new RTCTimerImpl();
		jRet = natGetItvExitTimerInfo(rtcTimer);
		if (jRet == JNI.ERROR) {
			throw new TransitionException(
					TransitionException.DATA_NOT_AVAILABLE);
		}
		return rtcTimer;
	}


	/*
	 * Asking for the booking in Interactive Exit scenario.
	 */

	private static native int natGetInteractiveBookingLocator(Locator event_loc);

	private static native int natGetNotifiedReminderEventLocator(
			Locator event_loc);

	/*
	 * Set the Last tuned channel with AppMgr.
	 */

	private static native void natSetPrevViewedService(Locator serviceLocator);

	private static native int natGetForceTuneLocator(
			ServiceLocator serviceLocator);

	/*
	 * Gets the Interactive exit reason.
	 */
	private static native int natGetITVExitReasonCode();

	/*
	 * Gets the Interactive exit key code.
	 */
	private static native int natGetITVExitKeyCode();

	/*
	 * Gets the Multi key combination that caused ITV to exit.
	 */
	private static native int natGetMultiKeyCombination();

	/*
	 * Gets the conflict info which caused ITV exit.
	 */
	private static native int natGetITVExitConflictInfo(ConflictInfo confInfo);

	/*
	 * Gets the device info which caused ITV exit.
	 */
	private static native int natGetITVExitDeviceStatusInfo(
			DeviceStatusInfo deviceStatusInfo);

	/*
	 * Gets the ITV Url trigger pending status
	 */
	private static native boolean natIsITVUrlTriggerPending();

	/**
	 * Check if the reset EMM was received
	 */
	private static native boolean natIsResetEMMReceived();

	//[FEATURE_PLUGGABLE_DEVICE_START]//
	private static native int natGetDeviceType();

	private static native int natGetStorageDevice(StorageDeviceImpl device);

	private static native int natGetDevice(DeviceImpl device);

	private static native int natGetWifiDevice(WifiDeviceImpl device);

	//[FEATURE_PLUGGABLE_DEVICE_END]//

	//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_START]//
	private static native void natGetRemoteActionSourceAndType(Integer source,
			Integer type);

	//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_END]//

	private static native int natGetPPCInfo(PPCInfo ppcInfo);

	private static native boolean natIsDisplayLanguageChanged();

	//[FEATURE_UNIFIED_CONFLICT_HANDLING_START]//
	private static native int natGetITVExitConflictEvent(
			ConflictEventImpl conflictEvent, Integer locType);
	//[FEATURE_UNIFIED_CONFLICT_HANDLING_END]//

	private static native int natGetItvExitTimerInfo(RTCTimerImpl rtcTimer);

	private static native int natGetData2IRDEPGDataListSize();

	private static native int natGetData2IRDEPGDataPayload(
			Integer[] data2IrdEpgCompActionType, byte[][] data2IrdEpgPayload,
			int size);

	private static native int natGetLastITVExitStatusCode();
}
