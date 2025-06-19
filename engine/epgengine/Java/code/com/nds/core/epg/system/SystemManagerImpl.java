/* ****************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  SystemManagerImpl.java
 *  Author              :  Raghu G
 *  Originated          :
 *  Description         : Core implementation of the SystemManager class
 *                        Allows user to enquire the STB operating
 *						 modes.
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.system;

import java.net.MalformedURLException;
import java.net.URL;
import java.util.Vector;

import com.nds.core.FeatureMask;
import com.nds.core.CoreApp;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.STBException;
import com.nds.core.ShowFailedException;
//[FEATURE_BLUETOOTH_START]//
import com.nds.core.bluetooth.BluetoothAdapterPersistence;
import com.nds.core.bluetooth.BluetoothAdapterPersistenceImpl;
//[FEATURE_BLUETOOTH_END]//
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
//[FEATURE_PASSIVE_STANDBY_START]//
import com.nds.core.epg.system.pmm.PassiveStandbyControlImpl;
//[FEATURE_PASSIVE_STANDBY_END]//
import com.nds.core.event.CoreKeyEvent;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.PVRException;
//[FEATURE_AMS_START]//
import com.nds.epg.system.AMSLogData;
//[FEATURE_AMS_END]//
import com.nds.epg.system.AppLaunchConfirmationListener;
import com.nds.epg.system.AppMenuConfigEvent;
import com.nds.epg.system.AppTransitionListener;
import com.nds.epg.system.ApplicationMenuConfig;
import com.nds.epg.system.ApplicationMenuConfigListener;
import com.nds.epg.system.AudioControl;
import com.nds.epg.system.AutoStandbyControl;
import com.nds.epg.system.AutoStandbyListener;
import com.nds.epg.system.CallerIDDetailsListener;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.Data2IRDInfo;
import com.nds.epg.system.Data2IRDListener;
import com.nds.epg.system.DeviceConstants;
import com.nds.epg.system.DeviceStatusInfo;
import com.nds.epg.system.DeviceStatusListener;
import com.nds.epg.system.DiskControl;
import com.nds.epg.system.DiskException;
import com.nds.epg.system.DiskPartitionType;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.EnhancedStandbyListener;
import com.nds.epg.system.FrontEndConfiguration;
import com.nds.epg.system.FrontPanelDisplayControl;
import com.nds.epg.system.FrontPanelDisplayItem;
import com.nds.epg.system.IPConfigControl;
import com.nds.epg.system.ITVTransitionInfo;
import com.nds.epg.system.LedDisplayControl;
import com.nds.epg.system.LocaleControl;
import com.nds.epg.system.MediaControl;
import com.nds.epg.system.ModemControl;
import com.nds.epg.system.ModemLineStatusListener;
import com.nds.epg.system.MultiKeyListener;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.PinControl;
import com.nds.epg.system.PinEntryBlockStatus;
import com.nds.epg.system.PinEntryBlockStatusChangeListener;
import com.nds.epg.system.PlaybackControl;
import com.nds.epg.system.RCUBatteryStatusListener;
import com.nds.epg.system.RemoteTVControl;
import com.nds.epg.system.ReturnPathConfiguration;
import com.nds.epg.system.SIMonitoringListener;
import com.nds.epg.system.ScartControl;
import com.nds.epg.system.ScreenSaverSettings;
import com.nds.epg.system.SecondaryPinControl;
import com.nds.epg.system.SoftwareDownloadListener;
import com.nds.epg.system.StandbyListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemStateChangeListener;
import com.nds.epg.system.TeletextControl;
import com.nds.epg.system.TeletextStatusListener;
import com.nds.epg.system.ThirdPartySoftwareInfo;
import com.nds.epg.system.TimeUpdateEvent;
import com.nds.epg.system.TimeUpdateListener;
import com.nds.epg.system.UPNPStatusEvent;
import com.nds.epg.system.UPNPStatusListener;
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]//
import com.nds.epg.system.UPNPDeviceSettings;
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]//
import com.nds.epg.system.UserMonitoringListener;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.hd.HDCPEventListener;
import com.nds.epg.system.hd.HDControl;
import com.nds.epg.system.hd.HDPortEventListener;
import com.nds.epg.system.hd.OutputResolutionEventListener;
import com.nds.epg.system.persistentstore.InstallationModeType;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.pmm.PassiveStandbyControl;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.system.CustomService;
import com.nds.epg.system.MediaServerSetting;
import com.nds.epg.system.PassiveStandbyStateListener;
//[FEATURE_RENG_SUPPORT_START]//
import com.nds.epg.system.RecommendationSettings;
//[FEATURE_RENG_SUPPORT_END]//
import com.nds.epg.system.EULASettings;
//[FEATURE_PRIME_TIME_START]//
import com.nds.epg.system.PrimeTimeConfig;
//[FEATURE_PRIME_TIME_END]//
//[FEATURE_PERIODIC_REBOOT_START]//
import com.nds.epg.system.PeriodicRebootInfo;
import com.nds.epg.system.PeriodicRebootListener;
//[FEATURE_PERIODIC_REBOOT_END]//


/**
 * Implementation of SystemManager abstract class
 *
 */
public class SystemManagerImpl extends SystemManager {

	/**
	 * persistence store manger refernce.
	 */
	private PersistentStoreManagerImpl pStore = null;

	/**
	 * ITV transition status handler.
	 */
	private iTVStatusHandler itv_status_handler = null;

	/**
	 * Multi Key press handler.
	 */
	private MultiKeyPressedHandler multiKeyPressedHandler = null;

	/**
	 * System standby handler.
	 */
	private StandbyEventHandler standbyEventHandler = null;

	/**
	 * System Enhanced standby handler.
	 */
	private EnhancedStandbyEventHandler enhancedStandbyEventHandler = null;

	/**
	 * System Auto standby handler.
	 */
	//[FEATURE_AUTO_STANDBY_START]//
	private AutoStandbyEventHandler autoStandbyEventHandler = null;
	//[FEATURE_AUTO_STANDBY_END]//
	/**
	 * HD related handler
	 */
	//[FEATURE_HDSUPPORT_START]//
	private HDEventHandler hdEventHandler = null;
	//[FEATURE_HDSUPPORT_END]//
	/**
	 * Data2IRD related handler
	 */
	private DATA2IRDHandler data2IRDHandler = null;
	/**
	 * Device Status handler.
	 */
	private DeviceStatusHandler deviceStatusHandler = null;

	/**
	 * Battery Status handler.
	 */
	//[FEATURE_RCU_LOW_BATTERY_START]//
	private RCUBatteryStatusHandler rcuBatteryStatusHandler = null;
	//[FEATURE_RCU_LOW_BATTERY_END]//

	//[FEATURE_CALLER_ID_SUPPORT_START]//
	/**
	 * CallerID Details handler.
	 */
	private CallerIDDetailsHandler callerIDDetailsHandler = null;

	/**
	 * Modem Line Status handler.
	 */
	private ModemLineStatusHandler modemLineStatusHandler = null;
	//[FEATURE_CALLER_ID_SUPPORT_END]//

	/**
	 * software download handler.
	 */
	private SoftwareDownloadHandler softwareDownloadHandler = null;

	//[FEATURE_XTV_TWO_STEP_INIT_START]//
	/**
	 * System State change handler.
	 */
	private SystemStateChangeHandler systemStateChangeHandler = null;
	//[FEATURE_XTV_TWO_STEP_INIT_END]//

	/**
	 * User Monitoring Handler
	 */
	private UserMonitoringHandler userMonitoringHandler = null;

	private LaunchConfimationHandler launchConfirmationHandler = null;

	private ApplicationMenuConfigStateHandler appMenuConfigStateHandler = null;

	private PassiveStandbyStateHandler passiveStandbyHandler = null;

	/**
	 * frontPanelDisplayControl is a Singleton Object maintained for
	 * FrontPanelDisplayControlImpl class which is exposed to EPG.
	 */
	private FrontPanelDisplayControlImpl frontPanelDisplayControl = null;

	/**
	 * last tuned channel type BROADCASTER
	 */
	private static int LAST_TUNED_CHANNEL_TYPE_BROADCASTER = 0;

	/**
	 * last tuned channel type is OTHER or BROADCASTER
	 */
	private static int LAST_TUNED_CHANNEL_TYPE_ALL = 1;

	/**
	 * Default bleep duration unit is one hundrendth of a second
	 */
	private static int DEFAULT_BEEP_DURATION = 4;

	public static final boolean featureEnabled = true;

	//[FEATURE_TELETEXT_MAGAZINE_DECODER_START]//
	private TeletextStatusHandler teletextStatusHandler = null;

	//[FEATURE_TELETEXT_MAGAZINE_DECODER_END]//

	//[FEATURE_SI_MONITORING_START]//
	private SIMonitoringHandler si_monitoring_handler = null;
	private boolean isSIMonitoringEnabled = true;
	//[FEATURE_SI_MONITORING_END]//

	private PinEntryBlockStatusEventHandler pinEntryBlockStatusEventHandler = null;

	/*
	 * Time update handler
	 */
	private TimeUpdateHandler timeUpdateHandler = null;

	//[FEATURE_MEDIA_EXTENDER_START]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_START]//
	/**
	 * Upnp Status handler.
	 */
	private UpnpStatusHandler upnpStatusHandler = null;
	//[FEATURE_MEDIA_EXTENDER_END]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_END]//
	
	//[FEATURE_PERIODIC_REBOOT_START]//
	private PeriodicRebootStateHandler periodicRebootStateHandler = null;
	//[FEATURE_PERIODIC_REBOOT_END]//

	private static native int natGetFrontEndConfiguration(
			FrontEndConfiguration frontEndConfig);

	private static native int natSetFrontEndConfiguration(
			FrontEndConfiguration frontEndConfig);

	public SystemManagerImpl() {
		pStore = (PersistentStoreManagerImpl) (PersistentStoreManager
				.getInstance());
	}

	/**
	 * This API will add the broadcasters network ID to the list of possible
	 * network Ids. This network ID is then used in the NIT sub-table when the
	 * table completes. For every startup, application has to set the network
	 * id, because it is not going to persist. One can set multiple number of
	 * network id, depending upon availablity system will lock the signal
	 * corresponding to matched id.
	 *
	 * @param networkId
	 *            broadcasters network ID
	 * @throws InvalidParameterException
	 *             if the network id is invalid
	 * @throws PersistentStoreException
	 *             If the network id was not set in the persistent store
	 */
	public void setBroadcasterNetworkId(final int networkId)
			throws InvalidParameterException, PersistentStoreException {
		pStore.setBroadcasterNetworkId(networkId);
	}

	/**
	 * This API will get the broadcasters network ID that is currently set.
	 *
	 * @param networkId
	 *            broadcasters network ID
	 * @throws InvalidParameterException
	 *             if the network id is invalid
	 * @throws PersistentStoreException
	 *             If the network Id was not retrieved from the persistent
	 *             store.
	 */
	public int getBroadcasterNetworkId() throws PersistentStoreException {
		return pStore.getBroadcasterNetworkId();
	}

	/**
	 * This API will get the ServiceListMode that is currently set by EPG.
	 *
	 * @return ServiceListMode [Ex: Fav/Non-Fav mode in KBW ,
	 *         TV/RADIO/TV-Fav/Radio-Fav in TC]
	 *
	 * @throws PersistentStoreException
	 *             If the Service List Mode could not be retrieved from
	 *             Persistent Store.
	 */
	public byte getServiceListMode() throws PersistentStoreException {
		return pStore.getServiceListMode();
	}

	/**
	 * EPG will call this API to set the Service List Mode so as to persist the
	 * mode in next boot up.
	 *
	 * @param servicelistMode
	 *            [Ex: Fav/Non-Fav mode in KBW , TV/RADIO/TV-Fav/Radio-Fav in
	 *            TC]
	 *
	 * @throws IllegalArgumentException
	 *             If invalid servicelistMode is passed.
	 *
	 * @throws PersistentStoreException
	 *             If servicelistMode could not be set in Persistent Store.
	 */
	public void setServiceListMode(final byte serviceListMode)
			throws IllegalArgumentException, PersistentStoreException {

		if (serviceListMode < 0) {
			throw new IllegalArgumentException();
		}
		else {
			pStore.setServiceListMode(serviceListMode);
		}
	}

	/**
	 *
	 * Get reference to an object of the implementation class of
	 * <code>AudioControl</code>
	 *
	 * @deprecated please use new method
	 *             {@link #getAudioControl(byte audioDeviceType)}
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public AudioControl getAudioControl() throws PersistentStoreException {
		return pStore.getAudioControl(AudioControl.AUDIODEVICE_SPDIF);
	}

	/**
	 *
	 * Get reference to an object of the implementation class of
	 * <code>AudioControl</code>
	 *
	 * @return An implementation of the interface
	 * @param byte audioDeviceType
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public AudioControl getAudioControl(final byte audioDeviceType)
			throws PersistentStoreException, InvalidParameterException {
		if ((audioDeviceType < AudioControl.AUDIODEVICE_SPDIF)
				|| (audioDeviceType > AudioControl.AUDIODEVICE_HDMI)) {
			throw new InvalidParameterException(0, "Invalid audioDeviceType");
            }
		return pStore.getAudioControl(audioDeviceType);
	}

	/**
	 * Saves the changes made to <code>AudioControl</code> on the Persistent
	 * storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public void setAudioControl(final AudioControl audioControl)
			throws PersistentStoreException, InvalidParameterException {
		if (audioControl == null) {
			throw new InvalidParameterException(0,
					"Illegal Argument to setAudioControl");
            }
		pStore.setAudioControl((AudioControlImpl) audioControl);

		// Explicity clear the commit mask after the store is done
		((AudioControlImpl) audioControl).clearCommitMask();
	}

	public void enableAudioSync(boolean enable) throws ControlException
	{
		if (JNI.ERROR == natEnableAudioSync(enable)) {
			throw new ControlException(ControlException.SET_OPERATION_FAILED);
		}
	}

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>OSDControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public DisplayControl getDisplayControl() throws PersistentStoreException {
		return pStore.getDisplayControl();
	}

	/**
	 * Saves the changes made to <code>OSDControl</code> on the Persistent
	 * storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public void setDisplayControl(final DisplayControl osdControl)
			throws PersistentStoreException, InvalidParameterException {
		if (osdControl == null) {
			throw new InvalidParameterException(0, "getOSDControl");
            }
		pStore.setDisplayControl((DisplayControlImpl) osdControl);

		// Explicity clear the commit mask after the store is done
		((DisplayControlImpl) osdControl).clearCommitMask();
	}

	public ScreenSaverSettings getScreenSaverSettings()
			throws PersistentStoreException {
		return pStore.getScreenSaverSettings();
	}

	public void setScreenSaverSettings(
			final ScreenSaverSettings screenSaverSettings)
			throws PersistentStoreException, IllegalArgumentException {
		if (screenSaverSettings == null) {
			throw new IllegalArgumentException(
					"null screenSaverSettings object.");
            }
		pStore.setScreenSaverSettings((ScreenSaverSettingsImpl) screenSaverSettings);

		// Explicity clear the commit mask after the store is done.
		((ScreenSaverSettingsImpl) screenSaverSettings).clearCommitMask();
	}

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>VideoControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public VideoControl getVideoControl() throws PersistentStoreException {
		return pStore.getVideoControl();
	}

	/**
	 * Saves the changes made to <code>VideoControl</code> on the Persistent
	 * storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public void setVideoControl(final VideoControl videoControl)
			throws PersistentStoreException, InvalidParameterException {
		if (videoControl == null) {
			throw new InvalidParameterException(0, "getVideoControl");
            }
		pStore.setVideoControl((VideoControlImpl) videoControl);

		// Explicity clear the commit mask after the store is done
		((VideoControlImpl) videoControl).clearCommitMask();
	}

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>LocaleControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public LocaleControl getLocaleControl() throws PersistentStoreException {
		return pStore.getLocaleControl();
	}

	/**
	 * Saves the changes made to <code>LocaleControl</code> on the Persistent
	 * storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public void setLocaleControl(final LocaleControl localeControl)
			throws PersistentStoreException, InvalidParameterException {
		if (localeControl == null) {
			throw new InvalidParameterException(0, "setLocaleControl");
            }
		pStore.setLocaleControl((LocaleControlImpl) localeControl);
	}

	/**
	 * Get reference to an object of the implementation class of
	 * <code>PinControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public PinControl getPinControlInfo() throws PersistentStoreException {
		return pStore.getPinControlInfo();
	}

	/**
	 * Saves the changes made to <code>PinControl</code> on the Persistent
	 * storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public void setPinControlInfo(final PinControl pinConfig)
			throws PersistentStoreException, InvalidParameterException {
		if (pinConfig == null) {
			throw new InvalidParameterException(0,
					"Illegal Argument to setPinBlockConfig");
            }
		pStore.setPinControlInfo((PinControlImpl) pinConfig);

		// Explicity clear the commit mask after the store is done
		((PinControlImpl) pinConfig).clearCommitMask();
	}

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>VideoGuardControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public VideoGuardControl getVideoGuardControl()
			throws PersistentStoreException {
		return pStore.getVideoGuardControl();
	}

	/**
	 * Saves the changes made to <code>VideoGuardControl</code> on the
	 * Persistent storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public void setVideoGuardControl(final VideoGuardControl videoGuardControl)
			throws PersistentStoreException, InvalidParameterException {
		if (videoGuardControl == null) {
			throw new InvalidParameterException(0, "setVideoGuardControl");
            }
		pStore.setVideoGuardControl((VideoGuardControlImpl) videoGuardControl);

		// Explicity clear the commit mask after the store is done
		((VideoGuardControlImpl) videoGuardControl).clearCommitMask();
	}

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>ModemControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public ModemControl getModemControl() throws PersistentStoreException {
		//[FEATURE_PSTN_CALLBACK_START]//
		if (featureEnabled) {
			return pStore.getModemControl();
		} else
		//[FEATURE_PSTN_CALLBACK_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PSTN_CALLBACK);
		}
	}

	/**
	 * Saves the changes made to <code>ModemControl</code> on the Persistent
	 * storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public void setModemControl(final ModemControl modemControl)
			throws PersistentStoreException, InvalidParameterException {
		//[FEATURE_PSTN_CALLBACK_START]//
		if (featureEnabled) {
			if (modemControl == null)
				throw new InvalidParameterException(0, "setModemControl");
			pStore.setModemControl((ModemControlImpl) modemControl);
		} else
		//[FEATURE_PSTN_CALLBACK_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PSTN_CALLBACK);
		}
	}

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>XTVControl</code> interface to get/set the XTV related settings
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public PVRControl getXTVControl() throws PersistentStoreException {
		return pStore.getXTVControl();
	}

	/**
	 * Saves the XTV setting changes made by <code>XTVControl</code> on the
	 * Persistent storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public void setXTVControl(final PVRControl xtvControl)
			throws PersistentStoreException, InvalidParameterException {

		if (xtvControl == null) {
			throw new InvalidParameterException(0,
					"Invalid parameter xtvControl");
            }
		pStore.setXTVControl((PVRControlImpl) xtvControl);

		// Explicity clear the commit mask after the store is done
		((PVRControlImpl) xtvControl).clearCommitMask();
	}

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>XTVDiskControl</code> interface to get/set the XTV related settings
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public DiskControl getXTVDiskControl() throws PersistentStoreException {
		return pStore.getXTVDiskControl();
	}

	/**
	 * Saves the XTV Disk control operations made by <code>XTVDiskControl</code>
	 * on the Persistent storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public void setXTVDiskControl(final DiskControl xtvDiskControl)
			throws PersistentStoreException, InvalidParameterException {

		if (xtvDiskControl == null) {
			throw new InvalidParameterException(0,
					"Invalid parameter null xtvDiskControl");
            }
		pStore.setXTVDiskControl((DiskControlImpl) xtvDiskControl);

		// Explicity clear the commit mask after the store is done
		((DiskControlImpl) xtvDiskControl).clearCommitMask();
	}

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>PlaybackControl</code> interface to get/set the Playback Control
	 * settings that holds the persistent playback configuration.
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public PlaybackControl getPlaybackControl() throws PersistentStoreException {
		return pStore.getPlaybackControl();
	}

	/**
	 * Saves the Playback Control operations made by
	 * <code>PlaybackControl</code> on the Persistent storage
	 *
	 * @param playbackControl
	 *            Mode
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 * @throws IllegalArgumentException
	 *             If the playbackControl is NULL.
	 */
	public void setPlaybackControl(final PlaybackControl playbackControl)
			throws PersistentStoreException {
		if (playbackControl == null) {
			throw new IllegalArgumentException();
            }
		pStore.setPlaybackControl((PlaybackControlImpl) playbackControl);
		// Explicity clear the commit mask after the store is done
		((PlaybackControlImpl) playbackControl).clearCommitMask();
	}

	/**
	 * Gets an instance of the ScarControl Object that holds the screen format
	 * and the video format for the SCART connector.
	 *
	 * @return A new instance of the ScartControl Object.
	 */
	public ScartControl getScartControl() {
		return new ScartControlImpl();
	}

        /**
         * Method to compress the data using zlib compression.
         *
         * @param 
         * Source --- data to be compressed
         *         
         *@throws throws
         *        STBException.DATA_NOT_AVAILABLE will be thrown when compression is failed.
         */  

     public String compressZlib(final String source)
        throws STBException { 
       
        if(source == null)
        {
            throw new IllegalArgumentException("Invalid param");
        }
        
        String retStringData = natCompressZlib(source); 

        if (retStringData == null) {
            throw new STBException(STBException.DATA_NOT_AVAILABLE); 
        } 
        
        return retStringData; 
    }

	/**
	 * Gets an instance of the ScarControl Object that holds the screen format
	 * and the video format for the SCART connector. commit required for
	 * Scartcontrol settings.
	 *
	 * @param commitMode
	 *            COMMIT_MODE_IMMEDIATE, COMMIT_MODE_DEFERRED
	 *
	 * @return A new instance of the ScartControl Object.
	 */
	public ScartControl getScartControl(final int commitMode)
			throws STBException, PersistentStoreException {

		if ((commitMode < ScartControl.COMMIT_MODE_IMMEDIATE)
				|| (commitMode > ScartControl.COMMIT_MODE_DEFERRED)) {
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}

		return pStore.getScartControl(commitMode);
	}

	/**
	 * Gets the RemoteTVControl information from the persistent store, mainly
	 * the information related to IR Receiver.
	 *
	 * @return RemoteTVControl object through which the status of IR Receiver
	 *         can be retrieved.
	 * @throws PersistentStoreException
	 *             if unable to get this info from the persistent store
	 */
	public RemoteTVControl getRemoteTVControl() {
		return new RemoteTVControlImpl();
	}

	/**
	 * Enquires the current operating mode of the STB
	 *
	 * @returnOPERATING_MODE_NORMAL, OPERATING_MODE_STANDBY,
	 *                               OPERATING_MODE_SHUTDOWN or -1 on ERROR
	 */
	public int getSTBOperatingMode() throws PersistentStoreException {
		int mode = JNI.ERROR;
		mode = natGetSTBOperatingMode();
		if (mode < SystemManager.OPERATING_MODE_NORMAL
				|| mode > SystemManager.OPERATING_MODE_SHUTDOWN) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_INVALID_DATA,
					"Invalid stb operating mode");
		}
		return mode;
	}

	/**
	 * Sets the current operating mode of the STB
	 *
	 * @see com.nds.epg.system.SystemManager#setSTBOperatingMode(int)
	 */
	public void setSTBOperatingMode(final int operatingMode)
			throws PersistentStoreException, InvalidParameterException {
		if ((operatingMode < SystemManager.OPERATING_MODE_NORMAL)
				|| (operatingMode > SystemManager.OPERATING_MODE_SHUTDOWN)) {
			throw new InvalidParameterException(0, "Invalid operatingMode");
		}

		if (natSetSTBOperatingMode(operatingMode) < 0) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_INVALID_DATA,
					"Invalid STB Operating Mode read");
		}
	}

	public byte getSTBStartUpCause() {
		//[FEATURE_PASSIVE_STANDBY_START]//
		if (featureEnabled) {
			return natGetSTBStartUpCause();
		} else
		//[FEATURE_PASSIVE_STANDBY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PASSIVE_STANDBY);
		}
	}

	/**
	 * This method can be used whether a transition from EPG to interactive has
	 * occured atleast once or not.
	 *
	 * @return true if transition has occured after the startup.
	 */
	public boolean hasITVTransitionOccured() {
		return natHasITVTransitionOccured();
	}

	/**
	 * Restarts the Set Top Box
	 */
	public void resetSTB() {
		natResetSTB();
	}

	/**
	 * Method to know whether it is a new version of NVRAM e.g. the first boot
	 * up or bootup after NVRAM reset.
	 *
	 * @return false if it is a new version of NVRAM and requires setup
	 */
	public boolean isSetupDone() {
		return pStore.isSetupDone();
	}

	/**
	 * Method to updates the nvram setup status done or not after nvram reset
	 * will be done by application.
	 * <p>
	 *
	 * @param updateSetup
	 *            - The updateSetup could be as true or false True - updates the
	 *            nvram setup status as done False - updates the nvram setup
	 *            status a s not done
	 *
	 */
	public void setupDone(final boolean updateSetup)
			throws PersistentStoreException {
		pStore.setupDone(updateSetup);
	}

	/**
	 * This method must be called when the setup is done by the application.
	 */
	public void setupDone() throws PersistentStoreException {
		pStore.setupDone(true);
	}

	/**
	 * This method resets the settings based on the settings mask.
	 *
	 * NOTE: RESET_ALL_SETTINGS clears the Persistent store and this change is
	 * reflected only after the box restart.
	 *
	 * @param settingsMask
	 *            The settings mask could be one or more of the following:
	 *            RESET_SETTINGS, RESET_TUNING_PARAMS, RESET_FAVOURITE_SERVICES,
	 *            RESET_BLOCKED_SERVICES or RESET_ALL_SETTINGS. The application
	 *            can OR all the values to achieve the same effect as
	 *            RESET_ALL_SETTINGS, with the difference that the box need not
	 *            be restarted for the changes to take effect.
	 * @throws PersistentStoreException
	 *             If an error occured
	 * @throws InvalidParameterException
	 */
	public void resetSettings(final int settingsMask)
			throws PersistentStoreException, InvalidParameterException {

		if (settingsMask < 0) {
			throw new InvalidParameterException(0, "Invalid settings type");
		}
		pStore.resetSettings(settingsMask);
	}

	public byte[] getCUGGroupId() throws PersistentStoreException {
		return pStore.getCUGGroupId();
	}

	public void setServerUrl(final int serverType, final String url)
			throws PersistentStoreException {
		if (serverType != SERVER_TYPE_APPLICATION_SERVER) {
			throw new IllegalArgumentException();
		}
		if (url == null) {
			throw new NullPointerException();
		}
		pStore.setServerUrl(serverType, url);
	}

	public String getServerUrl(final int serverType)
			throws PersistentStoreException {
		if (serverType != SERVER_TYPE_APPLICATION_SERVER) {
			throw new IllegalArgumentException();
		}
		return pStore.getServerUrl(serverType);
	}

	public FrontEndConfiguration getFrontEndConfiguration(final int frontEndType)
			throws PersistentStoreException {
		if ((frontEndType < FrontEndType.SATELLITE)
				|| (frontEndType > FrontEndType.TERRESTRIAL)) {
			throw new IllegalArgumentException();
		}
		final FrontEndConfiguration frontEndConfig = new FrontEndConfigurationImpl(
				frontEndType);

		if (natGetFrontEndConfiguration(frontEndConfig) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return frontEndConfig;
	}

	/**
	 * @see com.nds.epg.system.SystemManager
	 */
	public void resetFrontEndType(int sourceConnType)
			throws IllegalArgumentException, ControlException {
//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if ((sourceConnType < SOURCE_CONNECTION_TYPE_HYBRID_SERVICE)
					|| (sourceConnType > SOURCE_CONNECTION_TYPE_SI)) {
				throw new IllegalArgumentException();
			}

			if (natResetSourceConnFrontEndType(sourceConnType) != JNI.OK) {
				throw new ControlException(
						ControlException.SET_OPERATION_FAILED,
						"Failed to reset the front end type");
			}
		} else
//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST);
		}
	}

	public void setFrontEndConfiguration(
			final FrontEndConfiguration frontEndConfig)
			throws PersistentStoreException {
		if (frontEndConfig == null) {
			throw new IllegalArgumentException();
		}

		int ret = natSetFrontEndConfiguration(frontEndConfig);

		if (ret != JNI.OK) {
			if (ret == JNI.ERROR) {
				ret = PersistentStoreException.NVRAM_SET_FAILED;
			}
			throw new PersistentStoreException(ret);
		}
	}

	public void setMediaServerSettings(MediaServerSetting server)
			throws PersistentStoreException {
		if ((server == null)
				|| ((MediaServerSettingImpl) server).isServerMask() == false) {
			throw new IllegalArgumentException();
		}
		if (natSetMediaServerSetting(server) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}

	}

	public MediaServerSetting getMediaServerSettings()
			throws PersistentStoreException {
		final MediaServerSetting server = new MediaServerSettingImpl();
		if (natGetMediaServerSetting(server) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return server;
	}

	public void connectToMediaGateway() throws ControlException {
		//[FEATURE_MEDIA_GATEWAY_CLIENT_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (natConnectToMediaGateway() != JNI.OK) {
				throw new ControlException(
						ControlException.SET_OPERATION_FAILED);
			}
		} else
		//[FEATURE_MEDIA_GATEWAY_CLIENT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_MEDIA_GATEWAY_CLIENT);
		}

	}

	/**
	 * Multi Key Pressed Handler class.
	 */
	private class MultiKeyPressedHandler {
		private Vector notifyiMultiKeyListenerList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param keyComb
		 */
		public void notifyMultiKeyPressed(final int keyComb) {
			for (int i = 0; i < notifyiMultiKeyListenerList.size(); i++) {
				((MultiKeyListener) notifyiMultiKeyListenerList.elementAt(i))
						.multiKeyPressed(keyComb);
			}
		}

		public MultiKeyPressedHandler() {
			notifyiMultiKeyListenerList = new Vector(0, 1);
		}

		public void registerMultiKeyListener(
				final MultiKeyListener multiKeyListener) {
			if (notifyiMultiKeyListenerList.size() == 0) {
				natSetMultiKeyListenerCallback(multiKeyPressedHandler);
			}
			if (!notifyiMultiKeyListenerList.contains(multiKeyListener)) {
				notifyiMultiKeyListenerList.addElement(multiKeyListener);
			}
		}

		public void deRegisterMultiKeyListener(
				final MultiKeyListener multiKeyListener) {
			if (notifyiMultiKeyListenerList.size() > 0) {
				notifyiMultiKeyListenerList.removeElement(multiKeyListener);
				if (notifyiMultiKeyListenerList.size() == 0) {
					natSetMultiKeyListenerCallback(null);
					multiKeyPressedHandler = null;
				}
			}
		}
	}

	/**
	 * @see SystemManager for more information.
	 */
	public void registerMultiKeyListener(final MultiKeyListener multiKeyListener) {
		if (multiKeyPressedHandler == null) {
			multiKeyPressedHandler = new MultiKeyPressedHandler();
		}
		multiKeyPressedHandler.registerMultiKeyListener(multiKeyListener);
	}

	/**
	 * @see SystemManager for more information.
	 */
	public void deRegisterMultiKeyListener(
			final MultiKeyListener multiKeyListener) {
		if (multiKeyPressedHandler != null) {
			multiKeyPressedHandler.deRegisterMultiKeyListener(multiKeyListener);
		}
	}

	/**
	 * @see SystemManager for more information.
	 */
	public LedDisplayControl getLedDisplayControl() {
		final LedDisplayControlImpl ledDisplayControl = new LedDisplayControlImpl();

		return ledDisplayControl;
	}

	/**
	 * @see SystemManager for more information.
	 */
	public FrontPanelDisplayControl getFrontPanelDisplayControl() {
		if (null == frontPanelDisplayControl) {
			frontPanelDisplayControl = new FrontPanelDisplayControlImpl();
		}
		return frontPanelDisplayControl;
	}

	/**
	 * @see SystemManager for more information.
	 */
	public FrontPanelDisplayControl getFrontPanelDisplayControl(
			final int frontPanelType) {
		if (null == frontPanelDisplayControl) {
			frontPanelDisplayControl = new FrontPanelDisplayControlImpl(
					frontPanelType);
		}
		return frontPanelDisplayControl;
	}

	/**
	 * @see SystemManager for more information.
	 */
	public FrontPanelDisplayItem getFrontPanelDisplayItem() {
		FrontPanelDisplayItem frontPanelDisplayItem = null;
		frontPanelDisplayItem = new FrontPanelDisplayItemImpl();
		return frontPanelDisplayItem;
	}

	/**
	 * iTV transition Status Handler
	 */
	private class iTVStatusHandler {
		private Vector notifyiTVStatustList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param url
		 */
		public void notifyAppURL(final String strUrl) {
			for (int i = 0; i < notifyiTVStatustList.size(); i++) {
				URL url = null;
				try {
					url = new URL(strUrl);
				} catch (MalformedURLException e) {
					e.printStackTrace();
				}

				((AppTransitionListener) (notifyiTVStatustList.elementAt(i)))
						.notifyAppURL(url);
			}
		}

		/**
		 * Default constructor for itv status change callback.
		 *
		 */
		public iTVStatusHandler() {
			notifyiTVStatustList = new Vector(0, 1);
		}

		public void registerITVListener(final AppTransitionListener listener) {
			if (notifyiTVStatustList.size() == 0) {
				natSetITVEPGStatusCallback(itv_status_handler);
			}
			if (!notifyiTVStatustList.contains(listener)) {
				notifyiTVStatustList.addElement(listener);
			}
		}

		public void deregisterITVListener(final AppTransitionListener listener) {
			if (notifyiTVStatustList.size() > 0) {
				notifyiTVStatustList.removeElement(listener);
				if (notifyiTVStatustList.size() == 0) {
					natSetITVEPGStatusCallback(null);
					itv_status_handler = null;
				}
			}
		}
	}

	/**
	 * @see ITVTransitionControl for more information.
	 */
	public void registerITVListener(final AppTransitionListener listener) {
		if (itv_status_handler == null) {
			itv_status_handler = new iTVStatusHandler();
		}
		itv_status_handler.registerITVListener(listener);
	}

	/**
	 * @see ITVTransitionControl for more information.
	 */
	public void deregisterITVListener(final AppTransitionListener listener) {
		if (itv_status_handler != null) {
			itv_status_handler.deregisterITVListener(listener);
		}
	}

	/**
	 * @see SystemManager for more information.
	 */
	public int launchItvApp(final URL url) throws ShowFailedException {
		/* CQ - ULive00900169 */
		String startURL = null;
		int itvLaunchStatus = JNI.ERROR;
		int engineType = 0;

		if (url != null) {
			startURL = url.toExternalForm();
		}
		engineType = natGetEngineType(startURL);
		if (engineType < CoreApp.LEGACY_ENGINE) {
				throw new ShowFailedException();
		}


		itvLaunchStatus = natStartITV(startURL, engineType);
		return itvLaunchStatus;
	}

	/**
	 * @see SystemManager for more information.
	 */
	public void launchItvApp(final URL url, final int engineType)
			throws ShowFailedException, IllegalArgumentException {
		/* CQ - ULive00900169 */
		String startURL = null;
		if ((url == null) || (engineType < CoreApp.LEGACY_ENGINE)
				|| (engineType > CoreApp.ADVANCED_ENGINE)) {
			throw new IllegalArgumentException();
		}

		startURL = url.toExternalForm();
		if (natIsAppLaunchAllowed(startURL, engineType) != true) {
			throw new ShowFailedException(
					ShowFailedException.ADVANCED_HTMLENGINE_DISABLED);
		}

		if (natStartITV(startURL, engineType) != JNI.OK) {
			throw new ShowFailedException();
		}
	}

	/**
	 * @see SystemManager for more information.
	 */
	public URL getCachedTriggerUrl() {

		URL url = null;
		final String urlStr = natGetCachedTriggerUrl();	

		if(urlStr != null)
		{
			try {
				url = new URL(urlStr);
			} catch (MalformedURLException e) {
				e.printStackTrace();
			}
		}
		
		return url;
	}

	public int launchITVAppForCurrentService() {
		int itvLaunchStatus = JNI.ERROR;

		itvLaunchStatus = natStartITV(null, CoreApp.LEGACY_ENGINE);

		return itvLaunchStatus;
	}

	/**
	 * @see ITVTransitionControl for more information.
	 */
	public CoreKeyEvent getLastITVExitKeyEvent() {
		final int exitKey = natGetLastITVExitKey();
		return new CoreKeyEvent(exitKey);
	}

	/**
	 * @see ITVTransitionControl for more information.
	 */
	public boolean IsITVExitByError() {
		return natIsITVExitByError();
	}

	/**
	 * Get the size of the Key buffer that buffers the keys pressed during the
	 * ITV tranistion. This size is defined in client.h.
	 *
	 * @return int - buffer size
	 */
	public int getITVExitKeyBufferSize() {
		return natGetITVExitKeyBufferSize();
	}

	/**
	 * Get the key buffer of the keys pressed during itv transition. This is
	 * used by EPG to get the keys pressed during ITV transition, when the EPG
	 * is not active and act accordingly.
	 *
	 * @return Array of CoreKeyEvent.
	 */
	public CoreKeyEvent[] getITVExitBufferedKeyEvents(int numKeys) {
		CoreKeyEvent keyEvents[] = null;
		final int size = natGetITVExitKeyBufferSize();
		if (numKeys > size) {
			numKeys = size;
		}
		Integer keyBuffer[] = new Integer[numKeys];

		for (int i = 0; i < numKeys; i++) {
			keyBuffer[i] = new Integer(0);
		}
		numKeys = natGetITVExitKeyBuffer(numKeys, keyBuffer);

		if (numKeys >= 0) {
			keyEvents = new CoreKeyEvent[numKeys];
			for (int i = 0; i < numKeys; i++) {
				keyEvents[i] = new CoreKeyEvent(keyBuffer[i].intValue());
			}
		}
		return keyEvents;
	}

	/**
	 *
	 */
	private class StandbyEventHandler {
		private Vector notifyStandbyEventList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param url
		 */
		public void StandbyEvent(final int standbyMode) {
			for (int i = 0; i < notifyStandbyEventList.size(); i++) {
				((StandbyListener) (notifyStandbyEventList.elementAt(i)))
						.standbyStatusChanged(standbyMode);
			}
		}

		/**
		 * Default constructor for itv status change callback.
		 *
		 */
		public StandbyEventHandler() {
			notifyStandbyEventList = new Vector(0, 1);
		}

		public void registerStandbyListener(final StandbyListener listener) {
			if (notifyStandbyEventList.size() == 0) {
				natSetStandbyHandlerCallback(standbyEventHandler);
			}
			if (!notifyStandbyEventList.contains(listener)) {
				notifyStandbyEventList.addElement(listener);
			}
		}

		public void deregisterStandbyListener(final StandbyListener listener) {
			if (notifyStandbyEventList.size() > 0) {
				notifyStandbyEventList.removeElement(listener);
				if (notifyStandbyEventList.size() == 0) {
					natSetStandbyHandlerCallback(null);
					standbyEventHandler = null;
				}
			}
		}
	}

	private class EnhancedStandbyEventHandler {
		private Vector notifyEnhancedStandbyEventList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param standbyMode
		 *
		 */
		public void EnhancedStandbyEvent(final int standbyMode, final int key,
				final int timeStamp, final int keyType, final int keySource, final boolean isReleased) {
			// create a new CoreKeyEvent object with required members
			final CoreKeyEvent cke = new CoreKeyEvent(key, timeStamp, 0, keyType, keySource, 0, 0, 0, isReleased);

			for (int i = 0; i < notifyEnhancedStandbyEventList.size(); i++) {
				((EnhancedStandbyListener) (notifyEnhancedStandbyEventList
						.elementAt(i))).standbyStatusChanged(standbyMode, cke);
			}
		}

		/**
		 * Default constructor for EnhancedStandbyEventHandler.
		 *
		 */
		public EnhancedStandbyEventHandler() {
			notifyEnhancedStandbyEventList = new Vector(0, 1);
		}

		public void registerEnhancedStandbyListener(
				final EnhancedStandbyListener listener) {
			if (notifyEnhancedStandbyEventList.size() == 0) {
				natSetEnhancedStandbyHandlerCallback(enhancedStandbyEventHandler);
			}
			if (!notifyEnhancedStandbyEventList.contains(listener)) {
				notifyEnhancedStandbyEventList.addElement(listener);
			}
		}

		public void deregisterEnhancedStandbyListener(
				final EnhancedStandbyListener listener) {
			if (notifyEnhancedStandbyEventList.size() > 0) {
				notifyEnhancedStandbyEventList.removeElement(listener);
				if (notifyEnhancedStandbyEventList.size() == 0) {
					natSetEnhancedStandbyHandlerCallback(null);
					enhancedStandbyEventHandler = null;
				}
			}
		}
	}

	//[FEATURE_AUTO_STANDBY_START]//
	/**
	 *
	 */
	private class AutoStandbyEventHandler {
		private Vector notifyAutoStandbyEventList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param url
		 */
		public void AutoStandbyEvent(final int autoStandbyAction) {
			for (int i = 0; i < notifyAutoStandbyEventList.size(); i++) {
				((AutoStandbyListener) (notifyAutoStandbyEventList.elementAt(i)))
						.statusChanged(autoStandbyAction);
			}
		}

		/**
		 * Default constructor for itv status change callback.
		 *
		 */
		public AutoStandbyEventHandler() {
			notifyAutoStandbyEventList = new Vector(0, 1);
		}

		public void registerAutoStandbyListener(
				final AutoStandbyListener listener) {
			if (notifyAutoStandbyEventList.size() == 0) {
				natSetAutoStandbyHandlerCallback(autoStandbyEventHandler);
			}
			if (!notifyAutoStandbyEventList.contains(listener)) {
				notifyAutoStandbyEventList.addElement(listener);
			}
		}

		public void deregisterAutoStandbyListener(
				final AutoStandbyListener listener) {
			if (notifyAutoStandbyEventList.size() > 0) {
				notifyAutoStandbyEventList.removeElement(listener);
				if (notifyAutoStandbyEventList.size() == 0) {
					natSetAutoStandbyHandlerCallback(null);
					autoStandbyEventHandler = null;
				}
			}
		}
	}

	//[FEATURE_AUTO_STANDBY_END]//
	/* Force Tuning Listener class */
	private class DATA2IRDHandler {

		/**
		 * Vector for Data2IRD listener.
		 */
		private Vector notifyData2IRDListenerList = null;

		/* call back method for the native layer */
		public void Data2IRD(final byte actionType) {
			final Data2IRDInfo data2IRDInfo = new Data2IRDInfoImpl(actionType);
			switch (data2IRDInfo.getActionType()) {
			case Data2IRDInfo.DATA2IRD_NCP_FORCE_TUNE:
				natGetData2IRDInfo(data2IRDInfo);
				break;
			case Data2IRDInfo.DATA2IRD_EPG_DATA_UPDATE:
				break;
			case Data2IRDInfo.DATA2IRD_DU:
				break;
			case Data2IRDInfo.DATA2IRD_STB_RESET_REQUEST:
				break;
			case Data2IRDInfo.DATA2IRD_AUTOFAV_CONFIG_UPDATE:
				break;
			case Data2IRDInfo.DATA2IRD_OSD_LANGUAGE_UPDATE:
				break;
			default:
				break;
			}

			for (int i = 0; i < notifyData2IRDListenerList.size(); i++) {
				((Data2IRDListener) notifyData2IRDListenerList.elementAt(i))
						.data2IRDMessage(data2IRDInfo);
			}
		}

		/**
		 * Default constructor.
		 *
		 */
		public DATA2IRDHandler() {
			notifyData2IRDListenerList = new Vector(0, 1);
		}

		private boolean isAlreadyRegistered(final Data2IRDListener appListener) {
			boolean alreadyRegisterd = false;
			Data2IRDListener listener = null;
			for (int i = 0; i < notifyData2IRDListenerList.size(); i++) {
				listener = (Data2IRDListener) (notifyData2IRDListenerList
						.elementAt(i));
				if (appListener.equals(listener)) {
					alreadyRegisterd = true;
					break;
				}
			}
			return alreadyRegisterd;
		}

		/*
		 * Method to register the listener for handling Data2IRD events.
		 */
		public void addData2IRDListener(final Data2IRDListener listener) {
			if (isAlreadyRegistered(listener) == false) {
				if (notifyData2IRDListenerList.size() == 0) {
					natSetData2IRDCallback(data2IRDHandler);
				}
				notifyData2IRDListenerList.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener for handling Data2IRD events.
		 */
		public void removeData2IRDListener(final Data2IRDListener listener) {
			if (notifyData2IRDListenerList.size() > 0) {
				notifyData2IRDListenerList.removeElement(listener);
				if (notifyData2IRDListenerList.size() == 0) {
					natSetData2IRDCallback(null);
				}
			}
		}
	}

	/**
	 * @see SystemManager <code>Data2IRD</code> for more information.
	 */
	public void registerData2IRDListener(final Data2IRDListener listener) {
		if (data2IRDHandler == null) {
			data2IRDHandler = new DATA2IRDHandler();
		}
		data2IRDHandler.addData2IRDListener(listener);
	}

	/**
	 * @see VideoGuardManager <code>Data2IRD</code> for more information.
	 */
	public void deRegisterData2IRDListener(final Data2IRDListener listener) {
		if (data2IRDHandler != null) {
			data2IRDHandler.removeData2IRDListener(listener);
		}
	}

	/**
	 * @deprecated please use new Interface
	 *             {@link com.nds.epg.system.SystemManager#registerEnhancedStandbyHandeler}
	 *             This is the registration API for standby key handling.
	 *             Through this API application can register the standby
	 *             listener.
	 */
	public void registerStandbyHandeler(final StandbyListener standbyListener) {
		if (standbyEventHandler == null) {
			standbyEventHandler = new StandbyEventHandler();
		}
		standbyEventHandler.registerStandbyListener(standbyListener);
	}

	/**
	 * @deprecated please use new Interface
	 *             {@link com.nds.epg.system.SystemManager#deRegisterEnhancedStandbyHandler}
	 *             This is the registration API for standby key handling.
	 *             Through this API application can register the standby
	 *             listener.
	 */
	public void deRegisterStandbyHandeler(final StandbyListener standbyListener) {
		if (standbyEventHandler != null) {
			standbyEventHandler.deregisterStandbyListener(standbyListener);
		}
	}

	public void registerEnhancedStandbyHandler(
			final EnhancedStandbyListener standbyListener) {
		if (enhancedStandbyEventHandler == null) {
			enhancedStandbyEventHandler = new EnhancedStandbyEventHandler();
		}
		enhancedStandbyEventHandler
				.registerEnhancedStandbyListener(standbyListener);
	}

	public void deRegisterEnhancedStandbyHandler(
			final EnhancedStandbyListener standbyListener) {
		if (enhancedStandbyEventHandler != null) {
			enhancedStandbyEventHandler
					.deregisterEnhancedStandbyListener(standbyListener);
		}
	}

	public void registerAutoStandbyListener(
			final AutoStandbyListener autoStandbyListener) {
		//[FEATURE_AUTO_STANDBY_START]//
		if (featureEnabled) {
			if (autoStandbyEventHandler == null) {
				autoStandbyEventHandler = new AutoStandbyEventHandler();
			}
			autoStandbyEventHandler
					.registerAutoStandbyListener(autoStandbyListener);
		} else
		//[FEATURE_AUTO_STANDBY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AUTO_STANDBY);
		}
	}

	public void deregisterAutoStandbyListener(
			final AutoStandbyListener autoStandbyListener) {
		//[FEATURE_AUTO_STANDBY_START]//
		if (autoStandbyEventHandler != null) {
			autoStandbyEventHandler
					.deregisterAutoStandbyListener(autoStandbyListener);
		} else
		//[FEATURE_AUTO_STANDBY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AUTO_STANDBY);
		}
	}

	/**
	 * Get the channel the user last tuned to. 'Tuned to' means that the channel
	 * was selected long enough for the banner to have been removed, so excludes
	 * channels surfed through
	 *
	 * @return int last tuned channel number
	 */
	public int getLastTunedChannel() {
		return natGetLastTunedChannel(LAST_TUNED_CHANNEL_TYPE_ALL);
	}

	/**
	 * Set the last channel successfully tuned to. 'Tuned to' means that the
	 * channel was selected long enough for the banner to have been removed, so
	 * excludes channels surfed through
	 *
	 * @param locChannel
	 *            The channel information to persist
	 * @throws InvalidParameterException
	 */
	public void setLastTunedChannel(final int channelNum)
			throws InvalidParameterException {
		if (channelNum < 0) {
			throw new InvalidParameterException(0, "Invalid Channel Number");
		}
		natSetLastTunedChannel(LAST_TUNED_CHANNEL_TYPE_ALL, channelNum);
	}

	/**
	 * Get the broadcaster network channel the user last tuned to. 'Tuned to'
	 * means that the channel was selected long enough for the banner to have
	 * been removed, so excludes channels surfed through
	 *
	 * @return channel number
	 */
	public int getLastTunedBroadcasterNetworkChannel() {
		return natGetLastTunedChannel(LAST_TUNED_CHANNEL_TYPE_BROADCASTER);
	}

	/**
	 * Set the last broadcaster network channel last tuned to. "Tuned to' means
	 * that the channel was selected long enough for the banner to have been
	 * removed, so excludes channels surfed through. Stores the changes to NVRAM
	 *
	 * @param channelNum
	 * @throws InvalidParameterException
	 *
	 */
	public void setLastTunedBroadcasterNetworkChannel(final int channelNum)
			throws InvalidParameterException {
		if (channelNum < 0) {
			throw new InvalidParameterException(0, "Invalid Channel Number");
		}
		natSetLastTunedChannel(LAST_TUNED_CHANNEL_TYPE_BROADCASTER, channelNum);
	}

	public HDControl getHDControl() throws PersistentStoreException {
		//[FEATURE_HDSUPPORT_START]//
		if (featureEnabled) {
			return pStore.getHDControl();
		} else
		//[FEATURE_HDSUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	public void setHDControl(final HDControl hdControl)
			throws PersistentStoreException {
		//[FEATURE_HDSUPPORT_START]//
		if (featureEnabled) {
			pStore.setHDControl(hdControl);
		} else
		//[FEATURE_HDSUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	/**
	 * Get reference to an object of the implementation class of
	 * <code>IPConfigControl</code>
	 * <p>
	 * <code>IPConfigControl</code> is used to get the IP related parameters
	 * like IP source, IP Address, Subnet Mask, Default Gateway, Primary and
	 * Secondary DNS Servers.
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public IPConfigControl getIPConfigControl() throws PersistentStoreException {
//[FEATURE_IP_SUPPORT_START]//
		if (featureEnabled) {
			return pStore.getIPConfigControl();
		} else
//[FEATURE_IP_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Get reference to an object of the implementation class of
	 * <code>IPConfigControl</code>
	 * <p>
	 * <code>IPConfigControl</code> is used to get the IP related parameters
	 * like IP source, IP Address, Subnet Mask, Default Gateway, Primary and
	 * Secondary DNS Servers.
	 *
	 * @param devType
	 *            should be either of
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_ETHERNET} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_MOCA} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_BRIDGE}
	 *
	 * @return An implementation of the interface depending on the device Type
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public IPConfigControl getIPConfigControl(byte devType)
			throws PersistentStoreException {
//[FEATURE_IP_SUPPORT_START]//
		if (featureEnabled) {
			return pStore.getIPConfigControl(devType);
		} else
//[FEATURE_IP_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Saves the changes made to <code>IPConfigControl</code> on the Persistent
	 * storage
	 * <p>
	 * <code>IPConfigControl</code> is used to get the IP related parameters
	 * like IP source, IP Address, Subnet Mask, Default Gateway, Primary and
	 * Secondary DNS Servers.
	 *
	 * @param IPConfigControl
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 * @throws InvalidParameterException
	 *
	 */
	public void setIPConfigControl(final IPConfigControl ipConfigControl)
			throws PersistentStoreException, InvalidParameterException {
//[FEATURE_IP_SUPPORT_START]//
		if (featureEnabled) {
			if (ipConfigControl == null) {
				throw new InvalidParameterException(0,
						"Invalid Parameter (null IPConfigControl)");
			}
			pStore.setIPConfigControl((IPConfigControlImpl) ipConfigControl);
		} else
//[FEATURE_IP_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Gets a reference to an ReturnPathConfiguration Object, that can be used
	 * to Configure the return path for the box.
	 *
	 * <p>
	 * <code>ReturnPathConfiguration</code> is used to configure or get the
	 * return path related parameters like device type and port index.
	 *
	 * @return ReturnPathConfiguration Object.
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store.
	 */
	public ReturnPathConfiguration getReturnPathConfiguration()
			throws PersistentStoreException {
		//[FEATURE_SELECT_NETWORK_INTERFACE_START]// || //[FEATURE_DYNAMIC_RETURNPATH_START]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_START]//
		if (featureEnabled) {
			return pStore.getReturnPathConfiguration();
		} else
		//[FEATURE_SELECT_NETWORK_INTERFACE_END]// || //[FEATURE_DYNAMIC_RETURNPATH_END]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_SELECT_NETWORK_INTERFACE);
		}
	}

	/**
	 * Saves the changes made to <code>ReturnPathConfiguration</code> on the
	 * Persistent storage.
	 * <p>
	 * <code>ReturnPathConfiguration</code> is used to configure or get the
	 * return path related parameters like device type and port index.
	 *
	 * @param ReturnPathConfiguration
	 *            Object
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store.
	 * @throws IllegalArgumentException
	 *             if returnPathConfiguration is invalid.
	 *
	 */
	public void setReturnPathConfiguration(
			final ReturnPathConfiguration returnPathConfiguration)
			throws PersistentStoreException, IllegalArgumentException {
		if (returnPathConfiguration == null) {
			throw new IllegalArgumentException("(null returnPathConfiguration)");
		}
		//[FEATURE_SELECT_NETWORK_INTERFACE_START]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_START]// 
		if (featureEnabled) {
			pStore.setReturnPathConfiguration((ReturnPathConfigurationImpl) returnPathConfiguration);
		} else
		//[FEATURE_SELECT_NETWORK_INTERFACE_END]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_END]// 
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_SELECT_NETWORK_INTERFACE);
		}

	}

	public int getStartupChannelNum() throws PersistentStoreException {
		return pStore.getStartupChannelNum();
	}

	//[FEATURE_HDSUPPORT_START]//
	/** ******************************************** */
	private class HDEventHandler {
		private Vector notifyHDMIEventList = null;

		private Vector notifyHDCPEventList = null;

		private Vector notifyOutputResolutionEventListenerList = null;

		public static final byte LISTENER_TYPE_HDMI = 0;

		public static final byte LISTENER_TYPE_HDCP = 1;

		public static final byte LISTENER_TYPE_OUTPUT_RESOLUTION = 2;

		/**
		 * Call back method for the native layer
		 *
		 * @param url
		 */
		public void HDEvent(final int eventType, final int event, final int res) {

			switch (eventType) {

			case LISTENER_TYPE_HDMI: {
				for (int i = 0; i < notifyHDMIEventList.size(); i++) {
					((HDPortEventListener) (notifyHDMIEventList.elementAt(i)))
							.statusChanged(event);
				}
			}
				break;
			case LISTENER_TYPE_HDCP: {
				for (int i = 0; i < notifyHDCPEventList.size(); i++) {
					((HDCPEventListener) (notifyHDCPEventList.elementAt(i)))
							.HDCPStatus(event);
				}
			}
				break;
			case LISTENER_TYPE_OUTPUT_RESOLUTION: {
				for (int i = 0; i < notifyOutputResolutionEventListenerList
						.size(); i++) {
					((OutputResolutionEventListener) (notifyOutputResolutionEventListenerList
							.elementAt(i))).resolutionChanged(event, res);
				}
			}
				break;

			default:
				break;
			}
		}

		/**
		 * Default constructor for itv status change callback.
		 *
		 */
		public HDEventHandler() {
			notifyHDMIEventList = new Vector(0, 1);
			notifyHDCPEventList = new Vector(0, 1);
			notifyOutputResolutionEventListenerList = new Vector(0, 1);
		}

		public void registerHDListener(final int listenerType,
				final Object listener) {
			switch (listenerType) {
			case LISTENER_TYPE_HDMI: {

				if (notifyHDMIEventList.size() == 0) {
					natSetHDHandlerCallback(listenerType, this);
				}
				if (!notifyHDMIEventList.contains(listener)) {
					notifyHDMIEventList.addElement(listener);
				}
			}
				break;
			case LISTENER_TYPE_HDCP: {
				if (notifyHDCPEventList.size() == 0) {
					natSetHDHandlerCallback(listenerType, this);
				}
				if (!notifyHDCPEventList.contains(listener)) {
					notifyHDCPEventList.addElement(listener);
				}
			}
				break;
			case LISTENER_TYPE_OUTPUT_RESOLUTION: {
				if (notifyOutputResolutionEventListenerList.size() == 0) {
					natSetHDHandlerCallback(listenerType, this);
				}
				if (!notifyOutputResolutionEventListenerList.contains(listener)) {
					notifyOutputResolutionEventListenerList
							.addElement(listener);
				}
			}
				break;

			default:
				break;
			}
		}

		public void deregisterHDListener(final byte listenerType,
				final Object listener) {
			switch (listenerType) {
			case LISTENER_TYPE_HDMI: {
				if (notifyHDMIEventList.size() > 0) {
					notifyHDMIEventList.removeElement(listener);
					removeNativeRegistration();
				}
			}
				break;
			case LISTENER_TYPE_HDCP: {
				if (notifyHDCPEventList.size() > 0) {
					notifyHDCPEventList.removeElement(listener);
					removeNativeRegistration();
				}
			}
				break;
			case LISTENER_TYPE_OUTPUT_RESOLUTION: {
				if (notifyOutputResolutionEventListenerList.size() > 0) {
					notifyOutputResolutionEventListenerList
							.removeElement(listener);
					removeNativeRegistration();
				}
			}
				break;

			default:
				break;
			}
		}

		private void removeNativeRegistration() {

			if ((notifyHDMIEventList.size() == 0)
					&& (notifyOutputResolutionEventListenerList.size() == 0)
					&& (notifyHDCPEventList.size() == 0)) {
				hdEventHandler = null;
				natSetHDHandlerCallback(LISTENER_TYPE_HDMI, null);
				natSetHDHandlerCallback(LISTENER_TYPE_HDCP, null);
				natSetHDHandlerCallback(LISTENER_TYPE_OUTPUT_RESOLUTION, null);
			}
		}
	}

	//[FEATURE_HDSUPPORT_END]//

	public void registerHDMIEventListener(final HDPortEventListener listener) {
		//[FEATURE_HDSUPPORT_START]//
		if (featureEnabled) {
			if (hdEventHandler == null) {
				hdEventHandler = new HDEventHandler();
			}
			hdEventHandler.registerHDListener(
					HDEventHandler.LISTENER_TYPE_HDMI, listener);
		} else
		//[FEATURE_HDSUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	public void registerHDCPEventListener(final HDCPEventListener listener) {
		//[FEATURE_HDSUPPORT_START]//
		if (featureEnabled) {
			if (hdEventHandler == null) {
				hdEventHandler = new HDEventHandler();
			}
			hdEventHandler.registerHDListener(
					HDEventHandler.LISTENER_TYPE_HDCP, listener);
		} else
		//[FEATURE_HDSUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	public void registerOutputResolutionEventListener(
			final OutputResolutionEventListener listener) {
		//[FEATURE_HDSUPPORT_START]//
		if (featureEnabled) {
			if (hdEventHandler == null) {
				hdEventHandler = new HDEventHandler();
			}
			hdEventHandler.registerHDListener(
					HDEventHandler.LISTENER_TYPE_OUTPUT_RESOLUTION, listener);
		} else
		//[FEATURE_HDSUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	public void deRegisterHDMIEventListener(final HDPortEventListener listener) {
		//[FEATURE_HDSUPPORT_START]//
		if (featureEnabled) {
			if (hdEventHandler != null) {
				hdEventHandler.deregisterHDListener(
						HDEventHandler.LISTENER_TYPE_HDMI, listener);
			}
		} else
		//[FEATURE_HDSUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	public void deRegisterHDCPEventListener(final HDCPEventListener listener) {
		//[FEATURE_HDSUPPORT_START]//
		if (featureEnabled) {
			if (hdEventHandler != null) {
				hdEventHandler.deregisterHDListener(
						HDEventHandler.LISTENER_TYPE_HDCP, listener);
			}
		} else
		//[FEATURE_HDSUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	public void deRegisterOutputResolutionEventListener(
			final OutputResolutionEventListener listener) {
		//[FEATURE_HDSUPPORT_START]//
		if (featureEnabled) {
			if (hdEventHandler != null) {
				hdEventHandler.deregisterHDListener(
						HDEventHandler.LISTENER_TYPE_OUTPUT_RESOLUTION,
						listener);
			}
		} else
		//[FEATURE_HDSUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	/**
	 * Device Status Handler class.
	 */
	private class DeviceStatusHandler {
		private Vector notifyDeviceStatusListenerList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param deviceType
		 * @param deviceID
		 * @param statusMode
		 * @param currentStatus
		 */
		public void notifyDeviceStatusChanged(final int deviceType,
				final int deviceID, final int statusMode,
				final int currentStatus) {
			for (int i = 0; i < notifyDeviceStatusListenerList.size(); i++) {
				((DeviceStatusListener) notifyDeviceStatusListenerList
						.elementAt(i))
						.deviceStatusChanged(new DeviceStatusInfoImpl(
								deviceType, deviceID, statusMode, currentStatus));
			}
		}

		public DeviceStatusHandler() {
			notifyDeviceStatusListenerList = new Vector(0, 1);
		}

		public void registerDeviceStatusListener(
				final DeviceStatusListener deviceStatusListener) {
			if (notifyDeviceStatusListenerList.size() == 0) {
				natSetDeviceStatusListenerCallback(deviceStatusHandler);
			}
			if (!notifyDeviceStatusListenerList.contains(deviceStatusListener)) {
				notifyDeviceStatusListenerList.addElement(deviceStatusListener);
			}
		}

		public void deRegisterDeviceStatusListener(
				final DeviceStatusListener deviceStatusListener) {
			if (notifyDeviceStatusListenerList.size() > 0) {
				notifyDeviceStatusListenerList
						.removeElement(deviceStatusListener);
				if (notifyDeviceStatusListenerList.size() == 0) {
					natSetDeviceStatusListenerCallback(null);
					deviceStatusHandler = null;
				}
			}
		}
	}

	/**
	 * @see SystemManager for more information.
	 */
	public void registerDeviceStatusListener(
			final DeviceStatusListener deviceStatusListener) {
		if (deviceStatusHandler == null) {
			deviceStatusHandler = new DeviceStatusHandler();
		}
		deviceStatusHandler.registerDeviceStatusListener(deviceStatusListener);
	}

	/**
	 * @see SystemManager for more information.
	 */
	public void deRegisterDeviceStatusListener(
			final DeviceStatusListener deviceStatusListener) {
		if (deviceStatusHandler != null) {
			deviceStatusHandler
					.deRegisterDeviceStatusListener(deviceStatusListener);
		}
	}

	/**
	 * @see SystemManager for more information.
	 */
	public DeviceStatusInfo getDeviceStatus(final int deviceType,
			final int deviceID, final int statusMode)
			throws InvalidParameterException {
		int retValue = JNI.ERROR;

		if ((deviceType == DeviceConstants.DEVICEINFO_TYPE_UNDEF)
				|| (deviceID == DeviceConstants.DEVICEINFO_DEVICE_UNDEF)
				|| (statusMode == DeviceConstants.DEVICEINFO_STATUS_UNDEF)) {
			throw new InvalidParameterException(0,
					"Invalid device input parameter");
		}

		retValue = natGetDeviceStatus(deviceType, deviceID, statusMode);
		if (retValue == JNI.ERROR) {
			throw new InvalidParameterException(0, "Invalid device infomration");
		}
		return (new DeviceStatusInfoImpl(deviceType, deviceID, statusMode,
				retValue));
	}

	/**
	 * Set the selected IR unit protocol as the active IR Unit and also this
	 * selected value is stored in the NVRAM
	 *
	 * @param irUnit
	 * @throws PersistentStoreException
	 */
	public void setActiveIRUnitProtocol(final int irUnit)
			throws PersistentStoreException {
		pStore.setActiveIRUnitProtocol(irUnit);
	}

	/**
	 * Gets the selected IR Unit protocol value from the NVRAM.
	 *
	 * @throws v
	 */
	public int getActiveIRUnitProtocol() throws PersistentStoreException {
		return pStore.getActiveIRUnitProtocol();
	}

	/**
	 * Gets an instance of the ITVTransitionInfo Object that gives ITV
	 * Transition information
	 *
	 * @return A new instance of the ITVTransitionInfo Object.
	 */
	public ITVTransitionInfo getITVTransition() {
		return new ITVTransitionInfoImpl();
	}

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>AutoStandbyControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public AutoStandbyControl getAutoStandbyControl()
			throws PersistentStoreException {
		//[FEATURE_AUTO_STANDBY_START]//
		if (featureEnabled) {
			return pStore.getAutoStandbyControl();
		} else
		//[FEATURE_AUTO_STANDBY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AUTO_STANDBY);
		}
	}

	/**
	 * Saves the changes made to <code>AutoStandbyControl</code> on the
	 * Persistent storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 * @throws InvalidParameterException
	 *             if the parameter is invalid
	 */
	public void setAutoStandbyControl(
			final AutoStandbyControl autoStandbyControl)
			throws PersistentStoreException, InvalidParameterException {
		//[FEATURE_AUTO_STANDBY_START]//
		if (featureEnabled) {
			if (autoStandbyControl == null) {
				throw new InvalidParameterException(0,
						"invalid argument to setAutoStandbyControl");
			}
			pStore.setAutoStandbyControl((AutoStandbyControlImpl) autoStandbyControl);
		} else
		//[FEATURE_AUTO_STANDBY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AUTO_STANDBY);
		}
	}

	/**
	 * Returns whether current time is in autostandby period.
	 *@return boolean
	 */
	public boolean isCurrentTimeInAutoStandbyPeriod() {
		//[FEATURE_AUTO_STANDBY_START]//
		if (featureEnabled) {
            boolean retValue = false;
            int jniretValue = JNI.ERROR;
            
            jniretValue = natIsCurrentTimeInAutoStandbyPeriod();

            if (jniretValue == JNI.OK)
            {
                retValue = true;
            }

            return retValue;
			
		} else
		//[FEATURE_AUTO_STANDBY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AUTO_STANDBY);
		}
	}

	/**
	 * makes a bleep sound - Default bleep duration unit is one hundrendth of a second
	 *
	 * throws controlException whenever the beep sound fails to be made
	 *
	 */
	public void bleep() throws ControlException {
		bleep(DEFAULT_BEEP_DURATION);
	}

	/**
	 * makes a bleep sound based on duration
	 *
	 * throws controlException whenever the beep sound fails to be made
	 *
	 */
	public void bleep(int duration) throws ControlException {
    	if (duration <= 0) {
			throw new IllegalArgumentException();
		}
		int status = JNI.OK;

		status = natBleep(duration);

		if (status != JNI.OK) {
			throw new ControlException(ControlException.BLEEP_FAILED);
		}
	}

	/**
	 * Gets an instance of the TeletextControl Object that holds controls to
	 * enable/disable and navigate on Teletext Magazine Player.
	 *
	 * @throws ControlException
	 * @return A new instance of the TeletextControl Object.
	 */
	public TeletextControl getTeletextControl() throws ControlException {
		//[FEATURE_TELETEXT_MAGAZINE_DECODER_START]//
		if (featureEnabled) {
			return new TeletextControlImpl();
		} else
		//[FEATURE_TELETEXT_MAGAZINE_DECODER_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_TELETEXT_MAGAZINE_DECODER);
		}
	}

	/**
	 * resets the STB and downloads the software that is there on the air
	 *
	 *
	 */
	public void initiateSoftwareDownload(final int downloadType)
			throws ControlException {
		int status = JNI.OK;

		status = natInitiateSoftwareDownload(downloadType);

		if (status != JNI.OK) {
			throw new ControlException(
					ControlException.DOWNLOAD_OPERATION_FAILED);
		}
	}

	//[FEATURE_RCU_LOW_BATTERY_START]//

	/*
	 * RCU Battery Status Handler class.
	 */
	class RCUBatteryStatusHandler {
		private Vector notifyRCUBatteryStatusListenerList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param lowBatteryMode
		 */
		public void notifyBatteryStatusChanged(final int lowBatteryMode) {
			boolean isLowBattery = false;
			switch (lowBatteryMode) {
			case 0:
				isLowBattery = false;
				break;
			case 1:
				isLowBattery = true;
				break;
			default:
				break;
			}
			for (int i = 0; i < notifyRCUBatteryStatusListenerList.size(); i++) {
				((RCUBatteryStatusListener) notifyRCUBatteryStatusListenerList
						.elementAt(i)).rcuBatteryStatusChanged(isLowBattery);
			}
		}

		public RCUBatteryStatusHandler() {
			notifyRCUBatteryStatusListenerList = new Vector(0, 1);
		}

		public void registerBatteryStatusListener(
				final RCUBatteryStatusListener rcuBatteryStatusListener) {
			if (notifyRCUBatteryStatusListenerList.size() == 0) {
				natSetRCUBatteryStatusCallBack(rcuBatteryStatusHandler);
			}
			if (!notifyRCUBatteryStatusListenerList
					.contains(rcuBatteryStatusListener)) {
				notifyRCUBatteryStatusListenerList
						.addElement(rcuBatteryStatusListener);
			}
		}

		public void deRegisterBatteryStatusListener(
				final RCUBatteryStatusListener rcuBatteryStatusListener) {

			if (notifyRCUBatteryStatusListenerList.size() > 0) {
				notifyRCUBatteryStatusListenerList
						.removeElement(rcuBatteryStatusListener);
				if (notifyRCUBatteryStatusListenerList.size() == 0) {
					natSetRCUBatteryStatusCallBack(null);
					rcuBatteryStatusHandler = null;
				}
			}
		}
	}

	//[FEATURE_RCU_LOW_BATTERY_END]//

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */

	public void registerRCUBatteryStatusListener(
			final RCUBatteryStatusListener rcuBatteryStatusListener) {
		//[FEATURE_RCU_LOW_BATTERY_START]//
		if (featureEnabled) {
			if (rcuBatteryStatusHandler == null) {
				rcuBatteryStatusHandler = new RCUBatteryStatusHandler();
			}
			rcuBatteryStatusHandler
					.registerBatteryStatusListener(rcuBatteryStatusListener);
		} else
		//[FEATURE_RCU_LOW_BATTERY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RCU_LOW_BATTERY);
		}
	}

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */
	public void deRegisterRCUBatteryStatusListener(
			final RCUBatteryStatusListener rcuBatteryStatusListener) {
		//[FEATURE_RCU_LOW_BATTERY_START]//
		if (featureEnabled) {
			if (rcuBatteryStatusHandler != null) {
				rcuBatteryStatusHandler
						.deRegisterBatteryStatusListener(rcuBatteryStatusListener);
			}
		} else
		//[FEATURE_RCU_LOW_BATTERY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RCU_LOW_BATTERY);
		}
	}

	//[FEATURE_CALLER_ID_SUPPORT_START]//
	class CallerIDDetailsHandler {
		private Vector notifyCallerIDDetailsListenerList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param None
		 */
		public void notifyCallerIDDetailsChanged() {
			for (int i = 0; i < notifyCallerIDDetailsListenerList.size(); i++) {
				((CallerIDDetailsListener) notifyCallerIDDetailsListenerList
						.elementAt(i))
						.CallerIDDetailsChanged(new CallerIDDetailsInfoImpl());
			}
		}

		public CallerIDDetailsHandler() {
			notifyCallerIDDetailsListenerList = new Vector(0, 1);
		}

		public void registerCallerIDDetailsListener(
				final CallerIDDetailsListener callerIDDetailsListener) {
			if (notifyCallerIDDetailsListenerList.size() == 0) {
				natSetCallerIDDetailsCallback(callerIDDetailsHandler);
			}
			if (!notifyCallerIDDetailsListenerList
					.contains(callerIDDetailsListener)) {
				notifyCallerIDDetailsListenerList
						.addElement(callerIDDetailsListener);
			}
		}

		public void deRegisterCallerIDDetailsListener(
				final CallerIDDetailsListener callerIDDetailsListener) {

			if (notifyCallerIDDetailsListenerList.size() > 0) {
				notifyCallerIDDetailsListenerList
						.removeElement(callerIDDetailsListener);
				if (notifyCallerIDDetailsListenerList.size() == 0) {
					natSetCallerIDDetailsCallback(null);
					callerIDDetailsHandler = null;
				}
			}
		}
	}

	//[FEATURE_CALLER_ID_SUPPORT_END]//

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */

	public void registerCallerIDDetailsListener(
			final CallerIDDetailsListener callerIDDetailsListener) {
		//[FEATURE_CALLER_ID_SUPPORT_START]//
		if (featureEnabled) {
			if (callerIDDetailsHandler == null) {
				callerIDDetailsHandler = new CallerIDDetailsHandler();
			}
			callerIDDetailsHandler
					.registerCallerIDDetailsListener(callerIDDetailsListener);
		} else
		//[FEATURE_CALLER_ID_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_CALLER_ID_SUPPORT);
		}
	}

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */
	public void deRegisterCallerIDDetailsListener(
			final CallerIDDetailsListener callerIDDetailsListener) {
		//[FEATURE_CALLER_ID_SUPPORT_START]//
		if (featureEnabled) {
			if (callerIDDetailsHandler != null) {
				callerIDDetailsHandler
						.deRegisterCallerIDDetailsListener(callerIDDetailsListener);
			}
		} else
		//[FEATURE_CALLER_ID_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_CALLER_ID_SUPPORT);
		}
	}

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */
	public int getCallerIDDisplayDuration() throws PersistentStoreException {
		//[FEATURE_CALLER_ID_SUPPORT_START]//
		if (featureEnabled) {
			return pStore.getCallerIDDisplayDuration();
		} else
		//[FEATURE_CALLER_ID_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_CALLER_ID_SUPPORT);
		}
	}

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */
	public void setCallerIDDisplayDuration(final int duration)
			throws PersistentStoreException, InvalidParameterException {
		//[FEATURE_CALLER_ID_SUPPORT_START]//
		if (featureEnabled) {
			pStore.setCallerIDDisplayDuration(duration);
		} else
		//[FEATURE_CALLER_ID_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_CALLER_ID_SUPPORT);
		}
	}

	//[FEATURE_CALLER_ID_SUPPORT_START]//
	/*
	 * ModemLineStatus Handler class.
	 */
	class ModemLineStatusHandler {
		private Vector notifyModemLineStatusListenerList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param None
		 */
		public void notifyModemLineStatusChanged() {
			for (int i = 0; i < notifyModemLineStatusListenerList.size(); i++) {
				((ModemLineStatusListener) notifyModemLineStatusListenerList
						.elementAt(i))
						.modemLineStatusChanged(new ModemLineStatusInfoImpl());
			}
		}

		public ModemLineStatusHandler() {
			notifyModemLineStatusListenerList = new Vector(0, 1);
		}

		public void registerModemLineStatusListener(
				final ModemLineStatusListener modemLineStatusListener) {
			if (notifyModemLineStatusListenerList.size() == 0) {
				natSetModemLineStatusCallback(modemLineStatusHandler);
			}
			if (!notifyModemLineStatusListenerList
					.contains(modemLineStatusListener)) {
				notifyModemLineStatusListenerList
						.addElement(modemLineStatusListener);
			}
		}

		public void deRegisterModemLineStatusListener(
				final ModemLineStatusListener modemLineStatusListener) {

			if (notifyModemLineStatusListenerList.size() > 0) {
				notifyModemLineStatusListenerList
						.removeElement(modemLineStatusListener);
				if (notifyModemLineStatusListenerList.size() == 0) {
					natSetModemLineStatusCallback(null);
					modemLineStatusHandler = null;
				}
			}
		}
	}

	//[FEATURE_CALLER_ID_SUPPORT_END]//

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */

	public void registerModemLineStatusListener(
			final ModemLineStatusListener modemLineStatusListener) {
		//[FEATURE_CALLER_ID_SUPPORT_START]//
		if (featureEnabled) {
			if (modemLineStatusHandler == null) {
				modemLineStatusHandler = new ModemLineStatusHandler();
			}
			modemLineStatusHandler
					.registerModemLineStatusListener(modemLineStatusListener);
		} else
		//[FEATURE_CALLER_ID_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_CALLER_ID_SUPPORT);
		}

	}

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */
	public void deRegisterModemLineStatusListener(
			final ModemLineStatusListener modemLineStatusListener) {
		//[FEATURE_CALLER_ID_SUPPORT_START]//
		if (featureEnabled) {
			if (modemLineStatusHandler != null) {
				modemLineStatusHandler
						.deRegisterModemLineStatusListener(modemLineStatusListener);
			}
		} else
		//[FEATURE_CALLER_ID_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_CALLER_ID_SUPPORT);
		}
	}

	/**
	 * This method cache the current Audio mute status in Engine.
	 *
	 * @deprecated please don't use this API except TataSky PVR application
	 * @throws ControlException
	 *             If failed to store user Audio mute status
	 */
	public void storeAudioMuteStatus() throws ControlException {
		int status = JNI.OK;

		status = natStoreAudioMuteStatus();
		if (status != JNI.OK) {
			throw new ControlException(ControlException.GET_OPERATION_FAILED,
					"Failed to store Audio Mute status");
		}
	}

	/**
	 * This method restores the Audio mute status
	 *
	 * @deprecated please don't use this API except TataSky PVR application
	 * @throws ControlException
	 *             If failed to restore user audio mute status
	 */
	public void restoreAudioMuteStatus() throws ControlException {
		int status = JNI.OK;

		status = natRestoreAudioMuteStatus();
		if (status != JNI.OK) {
			throw new ControlException(ControlException.SET_OPERATION_FAILED,
					"Failed to Restore Audio Mute STatus");
		}
	}

	//[FEATURE_SI_MONITORING_START]//
	class SIMonitoringHandler {
		private Vector listenerlist = null;

		public void siMonitoringNotification(final byte status) {
			for (int count = 0; count < listenerlist.size(); count++) {
				((SIMonitoringListener) listenerlist.elementAt(count))
						.siMonitoringStatusChanged(status);
			}
		}

		public SIMonitoringHandler() {
			listenerlist = new Vector(0, 1);
		}

		public void addListener(final SIMonitoringListener listener) {
			if (listenerlist.size() == 0) {
				natSetSiMonitoringCallback(si_monitoring_handler);
			}
			if (!listenerlist.contains(listener)) {
				listenerlist.addElement(listener);
			}
		}

		public void removeListener(final SIMonitoringListener listener) {
			if (listenerlist.size() > 0) {
				if (listenerlist.contains(listener)) {
					listenerlist.removeElement(listener);
				}
			}
			if (listenerlist.size() == 0) {
				natSetSiMonitoringCallback(null);
				si_monitoring_handler = null;
			}
		}
	}

	//[FEATURE_SI_MONITORING_END]//

	/**
	 * This is Registration API for SIMonitoring.
	 * <p>
	 * Application receives an expired notification of SI monitoring timer
	 * through this listener whenever the STB is not monitoring SI information
	 * for specified duration.
	 * <p>
	 *
	 * @param listener
	 *            listener object of SI Monitoring is used to add in list
	 */
	public void registerSIMonitoringListener(
			final SIMonitoringListener siMonitoringListener) {
		//[FEATURE_SI_MONITORING_START]//
		if (featureEnabled) {

			if (siMonitoringListener != null) {

				if (si_monitoring_handler == null) {
					si_monitoring_handler = new SIMonitoringHandler();
				}
				si_monitoring_handler.addListener(siMonitoringListener);
			}
		} else
		//[FEATURE_SI_MONITORING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_SI_MONITORING);
		}
	}

	/**
	 * This is a DeRegistration API for SIMonitoring.
	 * <p>
	 * Application able to deRegister SI monitoring notification by this
	 * interface
	 * <p>
	 *
	 * @param listener
	 *            listener object of SI Monitoring is used to remove from list
	 */
	public void deRegisterSIMonitoringListener(
			final SIMonitoringListener siMonitoringListener) {
		//[FEATURE_SI_MONITORING_START]//
		if (featureEnabled) {

			if ((si_monitoring_handler != null)
					&& (siMonitoringListener != null)) {
				si_monitoring_handler.removeListener(siMonitoringListener);
			}
		} else
		//[FEATURE_SI_MONITORING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_SI_MONITORING);
		}
	}

	public void enableHomeTSMonitoring(final boolean enable)
			throws ControlException, FeatureNotSupportedException {
		//[FEATURE_SI_MONITORING_START]//
		if (featureEnabled) {
			if (enable == this.isSIMonitoringEnabled) {
				throw new ControlException(
						ControlException.SI_MONITORING_IN_SAME_STATE,
						"SIMonitoring is already in enabled/disabled state");
			}
			this.isSIMonitoringEnabled = enable;
			natEnableSiMonitoring(enable);
		} else
		//[FEATURE_SI_MONITORING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_SI_MONITORING);
		}
	}

	class SoftwareDownloadHandler {
		private Vector notifySoftwareDownloadListenerList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param None
		 */
		public void notifyDownloadSoftware() {
			for (int i = 0; i < notifySoftwareDownloadListenerList.size(); i++) {
				((SoftwareDownloadListener) notifySoftwareDownloadListenerList
						.elementAt(i)).downloadSoftware();
			}
		}

		public SoftwareDownloadHandler() {
			notifySoftwareDownloadListenerList = new Vector(0, 1);
		}

		public void registerSoftwareDownloadListener(
				final SoftwareDownloadListener softwareDownloadListener) {
			if (notifySoftwareDownloadListenerList.size() == 0) {
				natSetSoftwareDownloadCallback(softwareDownloadHandler);
			}
			if (!notifySoftwareDownloadListenerList
					.contains(softwareDownloadListener)) {
				notifySoftwareDownloadListenerList
						.addElement(softwareDownloadListener);
			}
		}

		public void deRegisterSoftwareDownloadListener(
				final SoftwareDownloadListener softwareDownloadListener) {

			if (notifySoftwareDownloadListenerList.size() > 0) {
				notifySoftwareDownloadListenerList
						.removeElement(softwareDownloadListener);
				if (notifySoftwareDownloadListenerList.size() == 0) {
					natSetSoftwareDownloadCallback(null);
					softwareDownloadHandler = null;
				}
			}
		}
	}

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */
	public void registerSoftwareDownloadListener(
			final SoftwareDownloadListener softwareDownloadListener) {
		if (softwareDownloadHandler == null) {
			softwareDownloadHandler = new SoftwareDownloadHandler();
		}
		softwareDownloadHandler
				.registerSoftwareDownloadListener(softwareDownloadListener);
	}

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */
	public void deRegisterSoftwareDownloadListener(
			final SoftwareDownloadListener softwareDownloadListener) {
		if (softwareDownloadHandler != null) {
			softwareDownloadHandler
					.deRegisterSoftwareDownloadListener(softwareDownloadListener);
		}
	}

	/**
	 * See com.nds.epg.system.systemmanager# for more information
	 */
	public String getSoftwareVersionOnAir() {
		return natGetSoftwareVersionOnAir();
	}

	/* User Monitoring Handler */
	class UserMonitoringHandler {
		private Vector listenerlist = null;

		public void userMonitoringNotification(final byte status) {

			for (int count = 0; count < listenerlist.size(); count++) {
				((UserMonitoringListener) listenerlist.elementAt(count))
						.userMonitoringStatusChanged(status);
			}

		}

		public UserMonitoringHandler() {
			listenerlist = new Vector(0, 1);
		}

		public void addListener(final UserMonitoringListener listener) {

			if (listenerlist.size() == 0) {

				natSetUserMonitoringCallback(userMonitoringHandler);

			}
			if (!listenerlist.contains(listener)) {

				listenerlist.addElement(listener);

			}

		}

		public void removeListener(final UserMonitoringListener listener) {
			if (listenerlist.size() > 0) {
				if (listenerlist.contains(listener)) {
					listenerlist.removeElement(listener);
				}
			}
			if (listenerlist.size() == 0) {
				natSetUserMonitoringCallback(null);
				userMonitoringHandler = null;
			}
		}

	}

	/**
	 * This is the Registration interface for UserMonitoringlistener.Through
	 * this API Application
	 * <p>
	 * can register the UserMonitoring listener to get a notificaiton.
	 * <p>
	 *
	 * @param UserMonitoringListener
	 *            ---User Monitoring listener object
	 */

	public void registerUserMonitoringListener(
			final UserMonitoringListener listener) {
		if (listener != null) {

			if (userMonitoringHandler == null) {
				userMonitoringHandler = new UserMonitoringHandler();
			}

			userMonitoringHandler.addListener(listener);

		}

	}

	/**
	 * This is the DeRegistration interface for UserMonitoringlistener.
	 * <p>
	 * Through this API Application can Deregister the UserMonitoring listener.
	 * <p>
	 *
	 * @param UserMonitoringListener
	 *            ---UserMonitoring listener object
	 */

	public void deRegisterUserMonitoringListener(
			final UserMonitoringListener listener) {
		if ((userMonitoringHandler != null) && (listener != null)) {
			userMonitoringHandler.removeListener(listener);
		}

	}

	/**
	 * Method to set the current operating mode of the UserMonitoring.
	 *
	 * @param operatingMode
	 *            USER_MONITORING_MODE_INIT,USER_MONITORING_MODE_DISABLED.
	 *
	 * @throws InvalidParameterException
	 *             InvalidParameterException will be thrown if OperatingMode is
	 *             invalid
	 *
	 * @return True-if successful, FALSE-otherwise.
	 */

	public boolean SetUserMonitoringOperatingMode(final int operatingMode)
			throws InvalidParameterException {
		boolean retValue = false;

		if ((operatingMode == USER_MONITORING_MODE_INIT)
				|| (operatingMode == USER_MONITORING_MODE_DISABLED)) {
			retValue = natSetUserMonitoringOperatingMode(operatingMode);
		} else {
			throw new InvalidParameterException(0,
					"Invalid User Monitoring operating Mode has been passed");
		}
		return retValue;
	}

	/**
	 * Method to get the current operating mode of the UserMonitoring.
	 *
	 * @return USER_MONITORING_MODE_DISABLED,USER_MONITORING_MODE_ACCESS_ALLOWED
	 *         USER_MONITORING_MODE_ACCESS_DENIED
	 *
	 * @throws PersistentStoreException
	 *             if the OperatingMode was unable to be retrieved from the
	 *             persistent store
	 */

	public int GetUserMonitoringOperatingMode() throws PersistentStoreException {
		int mode = JNI.ERROR;

		mode = natGetUserMonitoringOperatingMode();

		if (mode != JNI.ERROR) {

			return mode;

		} else {

			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}

	}

	/**
	 * Enable native calls profiling support in the VM.
	 *
	 * Note: Enable native profiling is under compiler switch in VM.
	 */
	public void enableNativeProfiling(final boolean enable) {
		//[FEATURE_VM_NATIVE_PROFILING_START]//
		final boolean featureEnable = true;
		if (featureEnable == true) {
			natEnableNativeMethodProfiling(enable);
		} else
		//[FEATURE_VM_NATIVE_PROFILING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_VM_NATIVE_PROFILING);
		}
	}

	/**
	 * This function returns the Third Part Software Info.
	 *
	 * @return ThirdPartySoftwareInfo object that contains the current Third
	 *         Party Software Information
	 * @throws ControlException
	 *             If failed to get Third Part Software Info
	 */
	public ThirdPartySoftwareInfo getThirdPartySWInfo(final int tps_id)
			throws ControlException {
		int status = JNI.ERROR;
		final ThirdPartySoftwareInfo tps_info = new ThirdPartySoftwareInfo();

		status = natGetThirdPartySWInfo(tps_id, tps_info);
		if (status != JNI.OK) {
			throw new ControlException(
					ControlException.GET_TP_SOFTWARE_INFO_FAILED,
					"Unable to get Third Party Software Info");
		}

		return tps_info;
	}

	/**
	 * This API is used to initiate the Third Party Software Download.
	 *
	 * @throws ControlException
	 *             If Software Download Failed
	 */
	public void initiateThirdPartySWDownload(final int tps_id,
			final int device_id) throws ControlException {
		int status = JNI.ERROR;

		status = natInitiateThirdPartySWDownload(tps_id, device_id);
		if (status != JNI.OK) {
			throw new ControlException(
					ControlException.TP_SOFTWARE_DOWNLOAD_FAILED,
					"Third Party Software Download Failed");
		}
	}

	/**
	 * This API is used to check if Third Party Software Download is required.
	 *
	 * @return true if Third Party Software Download is required else return
	 *         false
	 */
	public boolean isThirdPartySWDownloadRequired(final int tps_id,
			final int current_version) {
		return natIsThirdPartySWDownloadRequired(tps_id, current_version);
	}

	/**
	 * Get reference to an object of the implementation class of
	 * <code>SecondaryPinControl</code>
	 */
	public SecondaryPinControl getSecondaryPinControl(final int secondaryPinID)
			throws PersistentStoreException {
		return pStore.getSecondaryPinControl(secondaryPinID);
	}

	//[FEATURE_TELETEXT_MAGAZINE_DECODER_START]//
	class TeletextStatusHandler {
		private Vector notifyTeletextStatusListenerList = null;

		public void notifyTeletextStatus(final int teletextMagazineState) {
			for (int i = 0; i < notifyTeletextStatusListenerList.size(); i++) {
				((TeletextStatusListener) notifyTeletextStatusListenerList
						.elementAt(i)).teletextStatus(teletextMagazineState);
			}
		}

		public TeletextStatusHandler() {
			notifyTeletextStatusListenerList = new Vector(0, 1);
		}

		public void registerTeletextMagazineStatusHandler(
				final TeletextStatusListener teletextListener) {

			if (notifyTeletextStatusListenerList.size() == 0) {
				natSetTeletextStatusListenerCallback(teletextStatusHandler);
			}

			if (!notifyTeletextStatusListenerList.contains(teletextListener)) {
				notifyTeletextStatusListenerList.addElement(teletextListener);
			}
		}

		public void deRegisterTeletextMagazineStatusHandler(
				final TeletextStatusListener teletextListener) {

			if (notifyTeletextStatusListenerList.size() > 0) {

				notifyTeletextStatusListenerList
						.removeElement(teletextListener);
				if (notifyTeletextStatusListenerList.size() == 0) {
					natSetTeletextStatusListenerCallback(null);
					teletextStatusHandler = null;
				}
			}
		}
	}

	//[FEATURE_TELETEXT_MAGAZINE_DECODER_END]//

	public void registerTeletextMagazineStatusListener(
			final TeletextStatusListener teletextListener) {
		//[FEATURE_TELETEXT_MAGAZINE_DECODER_START]//
		if (featureEnabled) {
			if (teletextStatusHandler == null) {
				teletextStatusHandler = new TeletextStatusHandler();
			}
			teletextStatusHandler
					.registerTeletextMagazineStatusHandler(teletextListener);
		} else
		//[FEATURE_TELETEXT_MAGAZINE_DECODER_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_TELETEXT_MAGAZINE_DECODER);
		}
	}

	public void deRegisterTeletextMagazineStatusListener(
			final TeletextStatusListener teletextListener) {
		//[FEATURE_TELETEXT_MAGAZINE_DECODER_START]//
		if (teletextStatusHandler != null) {
			teletextStatusHandler
					.deRegisterTeletextMagazineStatusHandler(teletextListener);
		} else
		//[FEATURE_TELETEXT_MAGAZINE_DECODER_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_TELETEXT_MAGAZINE_DECODER);
		}
	}

	private class LaunchConfimationHandler {
		private Vector notifyList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param url
		 */
		public void notifyAppURL(final String url_string) {
			boolean isLaunchable = true;
			URL url = null;
			try {
				url = new URL(url_string);
			} catch (MalformedURLException exp) {
				exp.printStackTrace();
			}
			for (int i = 0; i < notifyList.size(); i++) {
				isLaunchable = ((AppLaunchConfirmationListener) (notifyList
						.elementAt(i))).isAppLaunchState((Object) url);
				if (isLaunchable == false) {
					natStopAppLaunch();
					break;
				}
			}
		}

		/**
		 * Default constructor
		 *
		 */
		public LaunchConfimationHandler() {
			notifyList = new Vector(0, 1);
		}

		public void registerAppLaunchConfirmationListener(
				final AppLaunchConfirmationListener listener) {
			if (notifyList.size() == 0) {
				natSetAppLaunchConfirmationCallback(launchConfirmationHandler);
			}
			if (!notifyList.contains(listener)) {
				notifyList.addElement(listener);
			}
		}

		public void deregisterAppLaunchConfirmationListener(
				final AppLaunchConfirmationListener listener) {
			if (notifyList.size() > 0) {
				notifyList.removeElement(listener);
				if (notifyList.size() == 0) {
					natSetAppLaunchConfirmationCallback(null);
				}
			}
		}
	}

	public void registerAppLaunchConfirmationListener(
			final AppLaunchConfirmationListener listener) {
		if (launchConfirmationHandler == null) {
			launchConfirmationHandler = new LaunchConfimationHandler();
		}
		launchConfirmationHandler
				.registerAppLaunchConfirmationListener(listener);
	}

	public void deregisterAppLaunchConfirmationListener(
			final AppLaunchConfirmationListener listener) {
		if (launchConfirmationHandler != null) {
			launchConfirmationHandler
					.deregisterAppLaunchConfirmationListener(listener);
		}
	}

	//[FEATURE_XTV_TWO_STEP_INIT_START]//
	/**
	 * System State Change Handler class.
	 */
	private class SystemStateChangeHandler {
		private Vector systemStateChangeListenerList = null;
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/**
		 * Call back method for the native layer
		 */
		public void notifyStateChange(final int state) {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			for (int i = 0; i < systemStateChangeListenerList.size(); i++) {
				// Notify the EPG only if the listener state is STATE_ALIVE
				if (((AbstractListener) (systemStateChangeListenerList
						.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
					// Notification to state that the stream state has been
					// changed
					(((SystemStateChangeListener) ((AbstractListener) (systemStateChangeListenerList
							.elementAt(i))).getListener()))
							.notifySystemStateChanged(state);
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(systemStateChangeListenerList);

				if (systemStateChangeListenerList.size() == 0) {
					natSetSystemStateChangeListenerCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		public SystemStateChangeHandler() {
			systemStateChangeListenerList = new Vector(0, 1);
		}

		public void registerSystemStateChangeListener(
				final SystemStateChangeListener listener) {

			AbstractListener abstractListenerObj = null;

			if (systemStateChangeListenerList.size() == 0) {
				natSetSystemStateChangeListenerCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback contest
				// mark the state as STATE_TO_ADD
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					systemStateChangeListenerList, listener))) {
				systemStateChangeListenerList.addElement(abstractListenerObj);
			}
		}

		public void deregisterSystemStateChangeListener(
				final SystemStateChangeListener listener) {

			if (systemStateChangeListenerList.size() > 0) {

				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(systemStateChangeListenerList,
								listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// If a should not be removed in same notification
						// callback contest. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						systemStateChangeListenerList.removeElement(obj);
					}
				}

				if (systemStateChangeListenerList.size() == 0) {
					natSetSystemStateChangeListenerCallback(null);
				}
			}
		}
	}

	//[FEATURE_XTV_TWO_STEP_INIT_END]//

	public void registerSystemStateChangeListener(
			final SystemStateChangeListener listener)
			throws IllegalArgumentException {
		//[FEATURE_XTV_TWO_STEP_INIT_START]//
		if (featureEnabled) {
			if (listener == null) {
				throw new IllegalArgumentException(
						"SystemStateChangeListener object is null");
			}
			if (systemStateChangeHandler == null) {
				systemStateChangeHandler = new SystemStateChangeHandler();
			}
			systemStateChangeHandler
					.registerSystemStateChangeListener(listener);
		} else
		//[FEATURE_XTV_TWO_STEP_INIT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XTV_TWO_STEP_INIT);
		}
	}

	public void deregisterSystemStateChangeListener(
			final SystemStateChangeListener listener)
			throws IllegalArgumentException {
		//[FEATURE_XTV_TWO_STEP_INIT_START]//
		if (featureEnabled) {
			if (listener == null) {
				throw new IllegalArgumentException(
						"SystemStateChangeListener object is null");
			}
			if (systemStateChangeHandler != null) {
				systemStateChangeHandler
						.deregisterSystemStateChangeListener(listener);
			}
		} else
		//[FEATURE_XTV_TWO_STEP_INIT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XTV_TWO_STEP_INIT);
		}
	}

	public int getSystemState() {
		//[FEATURE_XTV_TWO_STEP_INIT_START]//
		if (featureEnabled) {
			return natGetSystemState();
		} else
		//[FEATURE_XTV_TWO_STEP_INIT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XTV_TWO_STEP_INIT);
		}
	}

	public void enablePVRMode() throws PVRException {
//[FEATURE_XTV_TWO_STEP_INIT_START]//
		if (featureEnabled) {
			if (natEnablePVRMode(true) != JNI.OK) {
				throw new PVRException(PVRException.PVR_MODE_SET_FAILED);
			}
		} else
//[FEATURE_XTV_TWO_STEP_INIT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XTV_TWO_STEP_INIT);
		}
	}

		public void enableDegradedMode() throws PVRException {
//[FEATURE_XTV_TWO_STEP_INIT_START]//
		if (featureEnabled) {
			if (natEnablePVRMode(false) != JNI.OK) {
				throw new PVRException(PVRException.DEGRADED_MODE_SET_FAILED);
			}
		} else
//[FEATURE_XTV_TWO_STEP_INIT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XTV_TWO_STEP_INIT);
		}
	}

	public void requestSystemStatus(final int systemStatusMask) {
		natRequestSystemStatus(systemStatusMask);
	}

	/* Get selected front end Type. */
	public int getSelectedFrontEndType() throws PersistentStoreException {
		final int[] frontEndTypes = pStore
				.getSelectedFrontEndTypes(SystemManager.FRONTEND_CONFIG_TYPE_STORED);
		return frontEndTypes[0];
	}

	/* Get selected front end types. */
	public int[] getSelectedFrontEndTypes() throws PersistentStoreException {
		return pStore
				.getSelectedFrontEndTypes(SystemManager.FRONTEND_CONFIG_TYPE_STORED);
	}

	public int[] getSelectedFrontEndTypes(final int configType)
			throws PersistentStoreException, IllegalArgumentException {
		if ((configType < SystemManager.FRONTEND_CONFIG_TYPE_STORED)
				|| (configType > SystemManager.FRONTEND_CONFIG_TYPE_UPDATED)) {
			throw new IllegalArgumentException();
		}
		return pStore.getSelectedFrontEndTypes(configType);
	}

	/* Select front end Type. */
	public void selectFrontEndType(final int frontEndType)
			throws PersistentStoreException, IllegalArgumentException {

		if ((frontEndType < FrontEndType.SATELLITE)
				|| (frontEndType > FrontEndType.TERRESTRIAL))
			throw new IllegalArgumentException("Invalid front end type");
		int[] frontEndTypes = new int[1];

		frontEndTypes[0] = frontEndType;
		pStore.setSelectedFrontEndTypes(frontEndTypes, true);
	}

	/* Sets front end types. */
	public void setSelectedFrontEndTypes(final int[] frontEndTypes,
			final boolean persist) throws IllegalArgumentException,
			PersistentStoreException {

		if (frontEndTypes == null) {
			throw new IllegalArgumentException();
		}
		for (int count = 0; count < frontEndTypes.length; count++) {
			if ((frontEndTypes[count] < FrontEndType.SATELLITE)
					|| (frontEndTypes[count] > FrontEndType.TERRESTRIAL)) {
				throw new IllegalArgumentException();
			}
		}
		pStore.setSelectedFrontEndTypes(frontEndTypes, persist);
	}

	/* Sets the Installation mode */
	public void setInstallationMode(final int installMode)
			throws IllegalArgumentException, PersistentStoreException {
		if (installMode < InstallationModeType.SATELLITE || installMode > InstallationModeType.IPMC)
			throw new IllegalArgumentException("Invalid Installation Mode type");
		pStore.setInstallationMode(installMode);
	}

	/* Gets the Installation mode */
	public int getInstallationMode() throws PersistentStoreException {
		return pStore.getInstallationMode();
	}

	/*
	 * Gets a reference to an object of the implementation of
	 * PassiveStandbyControl.
	 */
	public PassiveStandbyControl getPassiveStandbyControl()
			throws PersistentStoreException {
		//[FEATURE_PASSIVE_STANDBY_START]//
		if (featureEnabled) {
			return pStore.getPassiveStandbyControl();
		} else
		//[FEATURE_PASSIVE_STANDBY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PASSIVE_STANDBY);
		}
	}

	/*
	 * Saves the changes made to PassiveStandbyControl into the Persistent
	 * storage.
	 */
	public void setPassiveStandbyControl(
			final PassiveStandbyControl passiveStandbyControl)
			throws PersistentStoreException, IllegalArgumentException {
		//[FEATURE_PASSIVE_STANDBY_START]//
		if (featureEnabled) {
			if (passiveStandbyControl == null) {
			}
			pStore.setPassiveStandbyControl((PassiveStandbyControlImpl) passiveStandbyControl);
		} else
		//[FEATURE_PASSIVE_STANDBY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PASSIVE_STANDBY);
		}
	}

	/**
	 * See com.nds.epg.system.SystemManager# for more information.
	 */
	public int getOutputRenderingMode() {
		//[FEATURE_STEREOSCOPIC_3D_SUPPORT_START]//
		if (featureEnabled) {
			return natGetOutputRenderingMode();
		} else
		//[FEATURE_STEREOSCOPIC_3D_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_STEREOSCOPIC_3D_SUPPORT);
		}
	}

	/**
	 * See com.nds.epg.system.SystemManager# for more information.
	 */
	public void setOutputRenderingMode(final int outputRenderingMode)
			throws IllegalArgumentException, ControlException {
		//[FEATURE_STEREOSCOPIC_3D_SUPPORT_START]//
		if (featureEnabled) {

			int status = JNI.OK;

			if ((outputRenderingMode < SystemManager.OUTPUT_RENDERING_MODE_NORMAL_2D_TV)
					|| (outputRenderingMode > SystemManager.OUTPUT_RENDERING_MODE_3D_TV)) {
				throw new IllegalArgumentException(
						"Invalid outputRenderingMode");
			}

			status = natSetOutputRenderingMode(outputRenderingMode);

			if (status != JNI.OK) {
				throw new ControlException(
						ControlException.SET_OPERATION_FAILED);
			}
		} else
		//[FEATURE_STEREOSCOPIC_3D_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_STEREOSCOPIC_3D_SUPPORT);
		}
	}

	class PinEntryBlockStatusEventHandler {
		private Vector listenerlist = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param PinEntryBlockStatus
		 */

		public void PinEntryBlockStatusEvent(final int remainingTime) {
			final PinEntryBlockStatus pinBlockStatus = new PinEntryBlockStatusImpl(
					remainingTime);
			for (int i = 0; i < listenerlist.size(); i++) {
				((PinEntryBlockStatusChangeListener) (listenerlist.elementAt(i)))
						.statusChanged(pinBlockStatus);
			}
		}

		/**
		 * Default constructor for Pin Entry Block status change callback.
		 *
		 */
		public PinEntryBlockStatusEventHandler() {
			listenerlist = new Vector(0, 1);
		}

		public void addPinEntryBlockStatusChangeListener(
				final PinEntryBlockStatusChangeListener statusChangeListener) {
			if (listenerlist.size() == 0) {
				natSetPinEntryBlockStatusEventCallback(pinEntryBlockStatusEventHandler);
			}
			if (!listenerlist.contains(statusChangeListener)) {
				listenerlist.addElement(statusChangeListener);
			}
		}

		public void removePinEntryBlockStatusChangeListener(
				final PinEntryBlockStatusChangeListener listener) {
			if (listenerlist.size() > 0) {
				listenerlist.removeElement(listener);
				if (listenerlist.size() == 0) {
					natSetPinEntryBlockStatusEventCallback(null);
					pinEntryBlockStatusEventHandler = null;
				}
			}
		}
	}

	/**
	 * This function starts the timer after the user fails to enter the correct
	 * pin within given number of trials. The user pin entry operation is
	 * blocked for the specified time duration.
	 */

	public void startPinEntryBlockTimer(final int timeInterval)
			throws IllegalArgumentException {
		if (timeInterval <= 0) {
			throw new IllegalArgumentException("Invalid timeInterval");
		}
		natStartPinEntryBlockTimer(timeInterval);
	}

	/**
	 * PinEntryBlockStatusChangeListener listener registration function. Gives
	 * notification to registered listeners after the timer expires.
	 */
	public void addPinEntryBlockStatusChangeListener(
			final PinEntryBlockStatusChangeListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException("Invalid Listener is Null");
		}
		if (pinEntryBlockStatusEventHandler == null) {
			pinEntryBlockStatusEventHandler = new PinEntryBlockStatusEventHandler();
		}
		pinEntryBlockStatusEventHandler
				.addPinEntryBlockStatusChangeListener(listener);
	}

	/**
	 * PinEntryBlockStatusChangeListener listener deregistration function.
	 */
	public void removePinEntryBlockStatusChangeListener(
			final PinEntryBlockStatusChangeListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException("Invalid Listener is Null");
		}
		if (pinEntryBlockStatusEventHandler != null) {
			pinEntryBlockStatusEventHandler
					.removePinEntryBlockStatusChangeListener(listener);
		}
	}

	public void setFullScreenOSDState(final boolean state) {
		natSetFullScreenOSDState(state);
	}

	public MediaControl getMediaControl() throws PersistentStoreException {
		return pStore.getMediaControl();
	}

	public void setMediaControl(final MediaControl mediaControl)
			throws PersistentStoreException, IllegalArgumentException {
		if (mediaControl == null) {
			throw new IllegalArgumentException("Invalid settings object");
		}
		pStore.setMediaControl((MediaControlImpl) mediaControl);

		((MediaControlImpl) mediaControl).clearCommitMask();
	}

	public void setSytemConfig(final int configType, final Object data)
			throws ControlException {
		if ((configType != SYTEM_CONFIG_TYPE_CDN_URL_SUFFIX) || (data == null)) {
			throw new IllegalArgumentException();
		}
		if (natSetSystemConfig(configType, data) == JNI.ERROR) {
			throw new ControlException(ControlException.SET_OPERATION_FAILED);
		}
	}

	/**********************************************************/
	/* Time Update Handler */
	/* ******************************************************* */

	/*
	 * The <code>TimeUpdateHandler</code> handles all registrations and
	 * deregistrations with the Native for callbacks related change in the time.
	 */
	private class TimeUpdateHandler {
		/*
		 * Vector that maintains the notifications for time update events
		 */
		private Vector notifyTimeUpdateEventList = null;

		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * Call back method for the native layer. Called when time update event
		 * is received.
		 *
		 * @param type of the time (LOCAL_TIME or UTC_TIME)
		 */
		public void notifyTimeUpdate(final int type) {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			for (int i = 0; i < notifyTimeUpdateEventList.size(); i++) {
				final TimeUpdateEvent event = new TimeUpdateEventImpl(type);
				// Notification to EPG that time has been updated.
				if (((AbstractListener) (notifyTimeUpdateEventList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					(((TimeUpdateListener) ((AbstractListener) (notifyTimeUpdateEventList
							.elementAt(i))).getListener()))
							.notifyTimeUpdate(event);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(notifyTimeUpdateEventList);
				if (notifyTimeUpdateEventList.size() == 0) {
					natSetTimeUpdateCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Constructor that constructs a service list update handler object.
		 */
		public TimeUpdateHandler() {
			notifyTimeUpdateEventList = new Vector(0, 5);
		}

		/*
		 * Method to register the listener for handling service list update
		 * events.
		 */
		public void addTimeUpdateListener(final TimeUpdateListener listener) {
			AbstractListener abstractListenerObj = null;

			if (notifyTimeUpdateEventList.size() == 0) {
				natSetTimeUpdateCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					notifyTimeUpdateEventList, listener))) {
				notifyTimeUpdateEventList.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to deregister the listener for handling service list update
		 * events.
		 */
		public void removeTimeUpdateListener(final TimeUpdateListener listener) {

			if (notifyTimeUpdateEventList.size() > 0) {
				// remove listener object from the list of listeners registered
				final AbstractListener abstractListenerObj = AbstractListenerUtil
						.getAbstractListener(notifyTimeUpdateEventList,
								listener);
				if (abstractListenerObj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						abstractListenerObj
								.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						notifyTimeUpdateEventList
								.removeElement(abstractListenerObj);
					}
				}

				if (notifyTimeUpdateEventList.size() == 0) {
					natSetTimeUpdateCallback(null);
				}
			}
		}
	}

	/*
	 * Method will add the time update listener. The listener will be notified
	 * upon update of time.
	 */
	public void addTimeUpdateListener(final TimeUpdateListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (timeUpdateHandler == null) {
			timeUpdateHandler = new TimeUpdateHandler();
		}
		timeUpdateHandler.addTimeUpdateListener(listener);
	}

	/*
	 * Method will remove the time update listener.
	 */
	public void removeTimeUpdateListener(final TimeUpdateListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (timeUpdateHandler != null) {
			timeUpdateHandler.removeTimeUpdateListener(listener);
		}
	}

	public boolean isTimeAvailable(final int type)
			throws IllegalArgumentException {
		if (type < SystemManager.UTC_TIME) {
			throw new IllegalArgumentException();
		}
		return natIsTimeAvailable(type);
	}

	//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]//
	public UPNPDeviceSettings getUPNPDeviceSettings()
			throws PersistentStoreException {
		return pStore.getUPNPDeviceSettings();
	}

	public void setUPNPDeviceSettings(final UPNPDeviceSettings deviceSettings)
			throws PersistentStoreException {
		if (null == deviceSettings) {
			throw new NullPointerException();
		}

		pStore.setUPNPDeviceSettings((UPNPDeviceSettingsImpl) deviceSettings);
		((UPNPDeviceSettingsImpl) deviceSettings).clearCommitMask();
	}

	//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]//
	
	//[FEATURE_BLUETOOTH_START]//
	public BluetoothAdapterPersistence getBluetoothAdapterPersistenceSettings() throws PersistentStoreException {
		return pStore.getBluetoothAdapterPersistence();
	}

	public void setBluetoothAdapterPersistenceSettings(final BluetoothAdapterPersistence adapterPersistence)
			throws PersistentStoreException{
		if (null == adapterPersistence) {
			throw new IllegalArgumentException();
		}

		pStore.setBluetoothAdapterPersistence((BluetoothAdapterPersistenceImpl) adapterPersistence);
		((BluetoothAdapterPersistenceImpl) adapterPersistence).clearCommitMask();
	}
	//[FEATURE_BLUETOOTH_END]//
	
	public void formatDisk(final int partitionId)
			throws InvalidParameterException, DiskException {
		if (partitionId < DiskPartitionType.USER
				|| partitionId > DiskPartitionType.MASTER) {
			throw new InvalidParameterException(0, "QuotaId must between (0-2)");
		}
		final int ret = natFormatDisk(partitionId);

		if (ret == JNI.ERROR) {
			throw new DiskException(DiskException.DISK_OPERATION_FAILED);
		}
	}

	//[FEATURE_AMS_START]//
	public AMSLogData getAMSLogData(final int dataType) {
		AMSLogData data = null;
		data = new AMSLogDataImpl(dataType);
		return data;
	}

	public void setAMSData(final AMSLogData data) {
		if (data == null) {
			throw new NullPointerException();
		}
		if (natSetAMSData(data) != JNI.OK) {
			throw new IllegalArgumentException();
		}
	}

	public void initiateAMSImmediateCallback() {
		natInitiateAMSImmediateCallback();
	}

	//[FEATURE_AMS_END]//

	public ApplicationMenuConfig getMenuConfig()
			throws PersistentStoreException {
		ApplicationMenuConfig menuConfig = null;
		menuConfig = new ApplicationMenuConfigImpl();
		return menuConfig;
	}

	/* private internal class to notify change in apllication menu configuration */
	private class ApplicationMenuConfigStateHandler {
		/*
		 * Vector for application menu config listener
		 */
		private Vector appMenuConfigListenerList = null;

		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * Call back method for the native layer. Called when menu config change
		 * event is received.
		 *
		 * @param type of the time (LOCAL_TIME or UTC_TIME)
		 */
		public void notifyConfigState(final boolean isBlocked,
				final int expiryTime) {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			for (int i = 0; i < appMenuConfigListenerList.size(); i++) {
				final AppMenuConfigEvent event = new AppMenuConfigEventImpl(
						isBlocked, expiryTime);
				// Notification to EPG that time has been updated.
				if (((AbstractListener) (appMenuConfigListenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					(((ApplicationMenuConfigListener) ((AbstractListener) (appMenuConfigListenerList
							.elementAt(i))).getListener()))
							.notifyMenuConfigChanged(event);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(appMenuConfigListenerList);
				if (appMenuConfigListenerList.size() == 0) {
					natSetAppMenuConfigStateCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Constructor that constructs a service list update handler object.
		 */
		public ApplicationMenuConfigStateHandler() {
			appMenuConfigListenerList = new Vector(0, 5);
		}

		/*
		 * Method to register the listener
		 */
		public void registerAppMenuConfigListener(
				final ApplicationMenuConfigListener listener) {
			AbstractListener abstractListenerObj = null;

			if (appMenuConfigListenerList.size() == 0) {
				natSetAppMenuConfigStateCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					appMenuConfigListenerList, listener))) {
				appMenuConfigListenerList.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to deregister the listener
		 */
		public void deRegisterAppMenuConfigListener(
				final ApplicationMenuConfigListener listener) {

			if (appMenuConfigListenerList.size() > 0) {
				// remove listener object from the list of listeners registered
				final AbstractListener abstractListenerObj = AbstractListenerUtil
						.getAbstractListener(appMenuConfigListenerList,
								listener);
				if (abstractListenerObj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						abstractListenerObj
								.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						appMenuConfigListenerList
								.removeElement(abstractListenerObj);
					}
				}

				if (appMenuConfigListenerList.size() == 0) {
					natSetAppMenuConfigStateCallback(null);
				}
			}
		}
	}

	public void addApplicationMenuConfigListener(
			final ApplicationMenuConfigListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}

		if (appMenuConfigStateHandler == null) {
			appMenuConfigStateHandler = new ApplicationMenuConfigStateHandler();
		}
		appMenuConfigStateHandler.registerAppMenuConfigListener(listener);
	}

	public void removeApplicationMenuConfigListener(
			final ApplicationMenuConfigListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (appMenuConfigStateHandler != null) {
			appMenuConfigStateHandler.deRegisterAppMenuConfigListener(listener);
		}
	}
    /** private internal class to notify entering to and waking from
        Passive Standby Suspend state
     */
	private class PassiveStandbyStateHandler
    {
		/*
		 * Vector for PassiveStandbyStateListener
		 */
		private Vector passiveStandbyStateListenerList = null;

		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * Call back method for the native layer. Called when STB enters/wakeup
		 * from passive standby suspend state.
		 *
		 * @param mode
		 * 	{@link #OPERATING_MODE_NORMAL},
		 *  {@link #OPERATING_MODE_STANDBY},
		 *  {@link #OPERATING_MODE_SHUTDOWN}
		 */
		public void notifyOperatingMode(final int mode) {
			int state = PassiveStandbyStateListener.RESUME;
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			if (mode == OPERATING_MODE_SHUTDOWN){
				state = PassiveStandbyStateListener.SUSPEND;
			}
			for (int i = 0; i < passiveStandbyStateListenerList.size(); i++) {

				// Notification to EPG that mode is changed.
				if (((AbstractListener) (passiveStandbyStateListenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					(((PassiveStandbyStateListener) ((AbstractListener) (passiveStandbyStateListenerList
							.elementAt(i))).getListener()))
							.notifyPassiveStandbyState(state);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(passiveStandbyStateListenerList);
				if (passiveStandbyStateListenerList.size() == 0) {
					natSetPassiveStandbyStateCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Constructor that constructs a service list update handler object.
		 */
		public PassiveStandbyStateHandler() {
			passiveStandbyStateListenerList = new Vector(0, 5);
		}

		/*
		 * Method to register the listener
		 */
		public void registerOperatingModeListener(
				final PassiveStandbyStateListener listener) {
			AbstractListener abstractListenerObj = null;

			if (passiveStandbyStateListenerList.size() == 0) {
				natSetPassiveStandbyStateCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					passiveStandbyStateListenerList, listener))) {
				passiveStandbyStateListenerList.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to deregister the listener
		 */
		public void deRegisterOperatingModeListener(
				final PassiveStandbyStateListener listener) {

			if (passiveStandbyStateListenerList.size() > 0) {
				// remove listener object from the list of listeners registered
				final AbstractListener abstractListenerObj = AbstractListenerUtil
						.getAbstractListener(passiveStandbyStateListenerList,
								listener);
				if (abstractListenerObj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						abstractListenerObj
								.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						passiveStandbyStateListenerList
								.removeElement(abstractListenerObj);
					}
				}

				if (passiveStandbyStateListenerList.size() == 0) {
					natSetPassiveStandbyStateCallback(null);
				}
			}
		}
	}

    public void addPassiveStandbyStateListener(
    		final PassiveStandbyStateListener listener){
        if (listener == null){
            throw new IllegalArgumentException();
        }
        if (passiveStandbyHandler == null) {
        	passiveStandbyHandler = new PassiveStandbyStateHandler();
		}
        passiveStandbyHandler.registerOperatingModeListener(listener);
    }

    public void removePassiveStandbyStateListener(
    		final PassiveStandbyStateListener listener){
        if (listener == null){
            throw new IllegalArgumentException();
        }
        if (passiveStandbyHandler != null) {
        	passiveStandbyHandler.deRegisterOperatingModeListener(listener);
		}
    }


	//[FEATURE_OPEN_RG_SUPPORTED_START]//
	public void enableResidentialGateway(final boolean enable)
			throws ControlException {
		if (JNI.ERROR == natEnableResidentialGateway(enable)) {
			throw new ControlException(ControlException.SET_OPERATION_FAILED);
		}
	}
	//[FEATURE_OPEN_RG_SUPPORTED_END]//

	public void setCustomService(final CustomService customService)
			throws PersistentStoreException, IllegalArgumentException {
		if ((customService == null) || (customService.getPurpose() == CustomService.PURPOSE_ILLEGAL)){
			throw new IllegalArgumentException();
		}
		if (natSetCustomService(customService) != JNI.OK) {
			throw new PersistentStoreException(PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public CustomService getCustomService(final int purpose)
		throws PersistentStoreException, IllegalArgumentException {
		if ((purpose <= CustomService.PURPOSE_ILLEGAL) ||
				(purpose > CustomService.PURPOSE_DSMCC_SVC_LIST_AQUISITION)) {
			throw new IllegalArgumentException();
		}

		final CustomService customService = new CustomServiceImpl();
		if (natGetCustomService(customService,purpose) != JNI.OK) {
			throw new PersistentStoreException(PersistentStoreException.NVRAM_GET_FAILED);
		}
		return customService;
	}

	public void setBoxPurchaseMode(final int purchaseMode)
			throws PersistentStoreException, IllegalArgumentException {
		if ((purchaseMode < SystemManager.BOX_PURCHASE_MODE_RENTAL) ||
		(purchaseMode > SystemManager.BOX_PURCHASE_MODE_THIRD_PARTY_PURCHASE)) {
			throw new IllegalArgumentException();
		}
		if (natSetBoxPurchaseMode(purchaseMode)!= JNI.OK) {
			throw new PersistentStoreException(PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public int getBoxPurchaseMode() throws PersistentStoreException {
		int boxPurchaseMode = 0;

		boxPurchaseMode = natGetBoxPurchaseMode();
		if (boxPurchaseMode == JNI.ERROR) {
			throw new PersistentStoreException(PersistentStoreException.NVRAM_GET_FAILED);
		}
		return boxPurchaseMode;
	}

	public void setEDIDConfig(byte mode) throws PersistentStoreException,
				IllegalArgumentException {
			pStore.setEDIDConfig(mode);
		}
	
		public int getEDIDConfig() throws PersistentStoreException {
			return pStore.getEDIDConfig();
		}



	public void setStartupServiceEnableStatus(int enableStatus)
			throws PersistentStoreException {
		if (natSetStartupServEnableStatus(enableStatus) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public int getStartupServiceEnableStatus()
			throws PersistentStoreException {
		int enableStatus ;

		enableStatus = natGetStartupServEnableStatus();
		if (enableStatus == JNI.ERROR) {
			throw new PersistentStoreException(PersistentStoreException.NVRAM_GET_FAILED);
		}
		return enableStatus;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.epg.SystemManager#addUPNPStatusListener()
	 */
	public void addUPNPStatusListener(final UPNPStatusListener listener) {
		if (featureEnabled) {
		//[FEATURE_MEDIA_EXTENDER_START]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_START]//
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (upnpStatusHandler == null) {
			upnpStatusHandler = new UpnpStatusHandler();
		}
		upnpStatusHandler.registerUPNPStatusListener(listener);
		//[FEATURE_MEDIA_EXTENDER_END]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_END]//
		}else
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_MEDIA_GATEWAY_CLIENT);
		}

	}
	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.epg.SystemManager#removeUPNPStatusListener()
	 */

	public void removeUPNPStatusListener(final UPNPStatusListener listener) {
		if (featureEnabled) {
		//[FEATURE_MEDIA_EXTENDER_START]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_START]//
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (upnpStatusHandler != null) {
			upnpStatusHandler.deregisterUPNPStatusListener(listener);
		}
		//[FEATURE_MEDIA_EXTENDER_END]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_END]//
		}else
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_MEDIA_GATEWAY_CLIENT);
		}
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.epg.SystemManager#getUPNPStausEvent()
	 */
	public UPNPStatusEvent getUPNPStausEvent() {
		UPNPStatusEvent event = null;
		if (featureEnabled) {
		//[FEATURE_MEDIA_EXTENDER_START]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_START]//
		int upnpStatus = natGetUPNPStatus();
		event = new UPNPStatusEventImpl(upnpStatus);
		//[FEATURE_MEDIA_EXTENDER_END]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_END]//
		}else
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_MEDIA_GATEWAY_CLIENT);
		}
		return event;
	}

	//[FEATURE_MEDIA_EXTENDER_START]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_START]//
	/* private internal class to notify UPNP status to Application. */
	private class UpnpStatusHandler {
		/*
		 * Vector for UPNP status listener.
		 */
		private Vector upnpStatustList = null;
		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * call back method for the native layer
		 */
		public void notifyUpnpStatus(final int upnpStatus) {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			final UPNPStatusEvent event = new UPNPStatusEventImpl(upnpStatus);
			// Notify the EPG only if the listener state is STATE_ALIVE
			for (int i = 0; i < upnpStatustList.size(); i++) {
				// Notification to EPG that time has been updated.
				if (((AbstractListener) (upnpStatustList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					(((UPNPStatusListener) ((AbstractListener) (upnpStatustList
							.elementAt(i))).getListener())).notifyStatus(event);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(upnpStatustList);
				if (upnpStatustList.size() == 0) {
					natSetUPNPStatusCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Default constructor.
		 */
		public UpnpStatusHandler() {
			upnpStatustList = new Vector(0, 5);
		}

		public void registerUPNPStatusListener(final UPNPStatusListener listener) {
			AbstractListener abstractListenerObj = null;

			if (upnpStatustList.size() == 0) {
				natSetUPNPStatusCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					upnpStatustList, listener))) {
				upnpStatustList.addElement(abstractListenerObj);
			}
		}

		public void deregisterUPNPStatusListener(
				final UPNPStatusListener listener) {
			if (upnpStatustList.size() > 0) {
				// remove listener object from the list of listeners registered
				final AbstractListener abstractListenerObj = AbstractListenerUtil
						.getAbstractListener(upnpStatustList, listener);
				if (abstractListenerObj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						abstractListenerObj
								.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						upnpStatustList.removeElement(abstractListenerObj);
					}
				}

				if (upnpStatustList.size() == 0) {
					natSetUPNPStatusCallback(null);
				}
			}
		}

	}
	//[FEATURE_MEDIA_EXTENDER_END]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_END]//

	public void enablePrimeTimeFeature(final boolean enable)
		throws PersistentStoreException {
		int ret = JNI.ERROR;
		ret = natEnablePrimeTimeFeature(enable);
		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public boolean isPrimeTimeFeatureEnabled() {
		return natIsPrimeTimeFeatureEnabled();
	}

//[FEATURE_GENERIC_QR_CODE_SUPPORT_START]//
    public  void setQrcodeUrl(String url)   throws PersistentStoreException{
        pStore.setQrcodeUrl(url);
    }

    public  String getQrcodeUrl()   throws PersistentStoreException{
        return pStore.getQrcodeUrl();
    }
//[FEATURE_GENERIC_QR_CODE_SUPPORT_END]//

//[FEATURE_PRIME_TIME_START]//
	public PrimeTimeConfig getDefaultPrimeTimeConfig() throws STBException {
		PrimeTimeConfig primeTimeConfig = new PrimeTimeConfigImpl();

		if (natGetDefaultPrimeTimeConfig(primeTimeConfig) != JNI.OK) {
				throw new STBException(STBException.DATA_NOT_AVAILABLE);
		}
		return primeTimeConfig;
	}
//[FEATURE_PRIME_TIME_END]//

	public void enablePIPAutoLaunch(boolean enable)
			throws PersistentStoreException {
		int ret = JNI.ERROR;
		ret = natEnablePIPAutoLaunch(enable);
		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public boolean isPIPAutoLaunchEnabled() {
		return natIsPIPAutoLaunchEnabled();
	}
	
	/**
	 * 
	 * This method is used to delete the cached data based on the Module
	 * mask.The cached data varies from module to module.Currently it supports
	 * to clean the persistent flash data and clean the RAM cache of the module
	 *
	 * @param ResetModuleMask
	 *            The settings mask could be one or more of the following:
	 *            MODULE_MASK_NONE,MODULE_APPSTORE_MASK,MODULE_WEBKIT_MASK,
	 *            MODULE_OVERRIDE_PERSISTENT_AUDIO_LANGAUGE_MASK or
	 *            MODULE_EPG_ADS_MASK.
	 * @throws FeatureNotSupportedException
	 *             If the module is not enabled.
	 * @throws IllegalArgumentException
	 *             if invalid module mask is provided
	 */
	public void deleteSTBCache(int featureMask)throws FeatureNotSupportedException, IllegalArgumentException{
	if((featureMask== com.nds.core.FeatureMask.FEATURE_UNKNOWN)|| (featureMask > com.nds.core.FeatureMask.FEATURE_MASK_MAX))
		throw new  IllegalArgumentException();
//[FEATURE_APPSTORE_START_ND]//
	if((featureMask & com.nds.core.FeatureMask.FEATURE_APPSTORE )== com.nds.core.FeatureMask.FEATURE_APPSTORE)
	{
		throw new FeatureNotSupportedException();
	}
//[FEATURE_APPSTORE_END]//

//[FEATURE_EPG_ADS_START_ND]//
	if((featureMask & com.nds.core.FeatureMask.FEATURE_EPG_ADS) == com.nds.core.FeatureMask.FEATURE_EPG_ADS)
	{
		throw new FeatureNotSupportedException();
	}
//[FEATURE_EPG_ADS_END]//

//[FEATURE_WEBKIT_BROWSER_START_ND]//
	if((featureMask & com.nds.core.FeatureMask.FEATURE_WEBKIT) ==  com.nds.core.FeatureMask.FEATURE_WEBKIT)
	{
		throw new FeatureNotSupportedException();
	}
//[FEATURE_WEBKIT_BROWSER_END]//

//[FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE_START_ND]//
	if((featureMask & com.nds.core.FeatureMask.FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE) ==  com.nds.core.FeatureMask.FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
	{
		throw new FeatureNotSupportedException ();
	}
//[FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE_END]//

	natDeleteSTBCache(featureMask);
}

//[FEATURE_RENG_SUPPORT_START]//
	public RecommendationSettings getRecommendationSettings() throws PersistentStoreException {
		RecommendationSettings recommendationSettings = new RecommendationSettingsImpl();

		if (natGetRecommendationSettings(recommendationSettings) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return recommendationSettings;
	}

	public void setRecommendationSettings(RecommendationSettings settings) throws PersistentStoreException {
		if ((settings == null) || !(settings instanceof  RecommendationSettingsImpl)) {
			throw new IllegalArgumentException();
		}
		if (natSetRecommendationSettings(settings)!= JNI.OK) {
			throw new PersistentStoreException(PersistentStoreException.NVRAM_SET_FAILED);
		}
	}
//[FEATURE_RENG_SUPPORT_END]//

	public EULASettings getEULASettings(int type) throws PersistentStoreException {
		EULASettings eulaSettings = new EULASettingsImpl(type);

		if (natGetEulaSettings(eulaSettings) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return eulaSettings;
	}

	public void setEULASettings(EULASettings settings) throws PersistentStoreException {
		if ((settings == null) || !(settings instanceof EULASettings)) {
			throw new IllegalArgumentException();
		}
		if (natSetEulaSettings(settings) != JNI.OK) {
			throw new PersistentStoreException(PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public int getTimeBasedMasterLockState() {
		//[FEATURE_TIME_BASED_BLOCK_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return natGetTimeBasedMasterLockState();
		} else
		//[FEATURE_TIME_BASED_BLOCK_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_TIME_BASED_BLOCK);
		}		
	}

	/**
	 * Enquires the current EPG transparency Level
	 *
	 * @returnEPG_TRANSPARENCY_LEVEL_NONE,EPG_TRANSPARENCY_LEVEL_LOW,
	 *                       EPG_TRANSPARENCY_LEVEL_MEDIUM,EPG_TRANSPARENCY_LEVEL_HIGH
	 */
	public int getEPGTransparencyLevel() throws PersistentStoreException {
		final int level = pStore.getEPGTransparencyLevel();
		if(level < SystemManager.EPG_TRANSPARENCY_LEVEL_NONE
			|| level > SystemManager.EPG_TRANSPARENCY_LEVEL_HIGH) {
				throw new PersistentStoreException(
					PersistentStoreException.NVRAM_INVALID_DATA,
					"Invalid epg transparency level");
		}
		return level;
	}

	/**
	 * Sets the current EPG transparency Level
	 *
	 * @return
	 */
	public void setEPGTransparencyLevel(final int level) throws PersistentStoreException {
		if(level < SystemManager.EPG_TRANSPARENCY_LEVEL_NONE
			|| level > SystemManager.EPG_TRANSPARENCY_LEVEL_HIGH) {
				throw new IllegalArgumentException(
					"Invalid epg transparency level setting");
		}
		 pStore.setEPGTransparencyLevel(level);
	}
	
//[FEATURE_PERIODIC_REBOOT_START]//
	/**
	 * Sets the current Periodic reboot feature status in nvram
	 *
	 * @return
	 */
	public void setPeriodicRebootFeatureStatus(final int status) throws PersistentStoreException {
		pStore.setPeriodicRebootFeatureStatus(status);
	}

	/**
	 * Gets the Periodic Reboot Feature information from nvram
	 *
	 * @return
	 */
	public PeriodicRebootInfo getPeriodicRebootFeatureInfo() throws PersistentStoreException {
		return pStore.getPeriodicRebootFeatureInfo();
	}

	private class PeriodicRebootStateHandler {
		private Vector periodicRebootListenerList = null;

		public void periodicRebootNotification(final int rebootPeriod) {
			for (int count = 0; count < periodicRebootListenerList.size(); count++) {
				((PeriodicRebootListener) periodicRebootListenerList.elementAt(count)).handleRebootConfirmation(rebootPeriod);
				;
			}
		}

		public PeriodicRebootStateHandler() {
			periodicRebootListenerList = new Vector(0, 1);
		}

		public void addListener(final PeriodicRebootListener periodicRebootListener) {
			if (periodicRebootListenerList.size() == 0) {
				natSetPeriodicRebootCallback(periodicRebootStateHandler);
			}
			if (!periodicRebootListenerList.contains(periodicRebootListener)) {
				periodicRebootListenerList.addElement(periodicRebootListener);
			}
		}

		public void removeListener(final PeriodicRebootListener periodicRebootListener) {
			if (periodicRebootListenerList.size() > 0) {
				if (periodicRebootListenerList.contains(periodicRebootListener)) {
					periodicRebootListenerList.removeElement(periodicRebootListener);
				}
			}
			if (periodicRebootListenerList.size() == 0) {
				periodicRebootStateHandler = null;
			}
		}
	}

	public void registerPeriodicRebootListener(PeriodicRebootListener periodicRebootListener) {
		if (featureEnabled) {

			if (periodicRebootListener != null) {

				if (periodicRebootStateHandler == null) {
					periodicRebootStateHandler = new PeriodicRebootStateHandler();
				}
				periodicRebootStateHandler.addListener(periodicRebootListener);
			}
		} else {
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_PERIODIC_REBOOT);
		}

	}

	public void deregisterPeriodicRebootListener(PeriodicRebootListener periodicRebootListener) {
		if (featureEnabled) {

			if ((periodicRebootStateHandler != null) && (periodicRebootListener != null)) {
				periodicRebootStateHandler.removeListener(periodicRebootListener);
			}
		} else {
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_PERIODIC_REBOOT);
		}
	}

	public void setPeriodicRebootControlStatus(int rebootControlStatus) {
		if (featureEnabled) {
			if (rebootControlStatus < SystemManager.PERIODIC_REBOOT_CONTROL_STATUS_MANUAL_SNOOZE
					|| rebootControlStatus > SystemManager.PERIODIC_REBOOT_CONTROL_STATUS_CONFIRMED) {
				throw new IllegalArgumentException();
			}

			natSetPeriodicRebootControlStatus(rebootControlStatus);
		} else {
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_PERIODIC_REBOOT);
		}
	}
	//[FEATURE_PERIODIC_REBOOT_END]//

	/** ******* Native calls ********* */

	//[FEATURE_TELETEXT_MAGAZINE_DECODER_START]//
	private static native void natSetTeletextStatusListenerCallback(
			TeletextStatusHandler teletextStatusHandler);

	//[FEATURE_TELETEXT_MAGAZINE_DECODER_END]//

	/**
	 * Start ITV
	 *
	 * @return JNI.OK
	 */
	private static native int natStartITV(String urlPath, int engineType);

	private static native String natGetCachedTriggerUrl();

	/**
	 * Native callback for the itv epg status change
	 *
	 * @param handlerObject
	 *            --- Listener object
	 */
	private static native void natSetITVEPGStatusCallback(
			iTVStatusHandler handlerObject);

	/**
	 * Get the KEY EVENT that caused ITV to exit (the last ITV exit).
	 *
	 * @return ---- Exit key code
	 */
	private static native int natGetLastITVExitKey();

	/**
	 * Native method which udpates whether ITV exit by error or not.
	 *
	 * @return ---- exit by error or not by boolean variable
	 */
	private static native boolean natIsITVExitByError();

	/**
	 * Native method that gets the current STB Operating mode
	 *
	 * @return
	 */
	private static native int natGetSTBOperatingMode();

	/**
	 * Native method that determines if it is startup, or tranisition from ITV.
	 *
	 * @return
	 */
	private static native boolean natHasITVTransitionOccured();

	/**
	 * Restarts the Set Top Box
	 */
	private static native void natResetSTB();

	/**
	 * Sets the Operating mode of the STB to the given parameter
	 *
	 * @param operatingMode
	 * @return
	 */
	private static native int natSetSTBOperatingMode(int operatingMode);

	/**
	 * Register the StandbyHandlerCallback object to native
	 *
	 * @param listener
	 */
	private static native void natSetStandbyHandlerCallback(
			StandbyEventHandler listener);

	/**
	 * Register the EnhancedStandbyHandlerCallback object to native
	 *
	 * @param listener
	 */
	private static native void natSetEnhancedStandbyHandlerCallback(
			EnhancedStandbyEventHandler listener);

	//[FEATURE_AUTO_STANDBY_START]//
	/**
	 * Register the AutoStandbyHandlerCallback object to native
	 *
	 * @param listener
	 */
	private static native void natSetAutoStandbyHandlerCallback(
			AutoStandbyEventHandler listener);

	/**
	 * Returns whether current time is in autostandby period.
	 *
	 */
    private static native int natIsCurrentTimeInAutoStandbyPeriod();
	
	//[FEATURE_AUTO_STANDBY_END]//

	/**
	 * Register the MultiKeyListenerCallback object to native
	 *
	 * @param multiKeyPressedHandler
	 */
	private static native void natSetMultiKeyListenerCallback(
			MultiKeyPressedHandler multiKeyPressedHandler);

	/**
	 * Native method to get the last tuned channel
	 *
	 * @param type
	 *            - last tuned channel irrespective of the network type (either
	 *            other or broadcaster)channel
	 */
	private static native int natGetLastTunedChannel(int type);

	/**
	 * Native method to set the last tuned channel
	 *
	 * @param type
	 *            - last tuned channel irrespective of the network type (either
	 *            other or broadcaster)channel
	 */
	private static native int natSetLastTunedChannel(int type, int channelNum);

	/**
	 * Native method to set the HD Handler Call Back
	 *
	 * @param type
	 *            - Listenertype - HDMIEventListener
	 *            OutputResolutionEventListeners Listener Object
	 */
	//[FEATURE_HDSUPPORT_START]//
	private static native int natSetHDHandlerCallback(int listenerType,
			Object listener);

	//[FEATURE_HDSUPPORT_END]//

	private static native void natSetPinEntryBlockStatusEventCallback(
			PinEntryBlockStatusEventHandler listener);

	private static native int natGetITVExitKeyBuffer(int numKeys,
			Integer[] keyArray);

	private static native int natGetITVExitKeyBufferSize();

	private static native void natSetData2IRDCallback(
			DATA2IRDHandler data2IRDHandler);

	/**
	 * Register the DeviceStatusListenerCallback object to native
	 *
	 * @param deviceStatusHandler
	 */
	private static native void natSetDeviceStatusListenerCallback(
			DeviceStatusHandler deviceStatusHandler);

	/**
	 * get the current device status
	 *
	 * @param deviceType
	 * @param deviceID
	 * @param statusMode
	 */
	private static native int natGetDeviceStatus(int deviceType, int deviceID,
			int statusMode);

	private static native int natBleep(int duration);

	private static native int natInitiateSoftwareDownload(int download_type);

	//[FEATURE_RCU_LOW_BATTERY_START]//
	private static native void natSetRCUBatteryStatusCallBack(
			RCUBatteryStatusHandler rcuBatteryStatusHandler);

	//[FEATURE_RCU_LOW_BATTERY_END]//

	private static native int natGetData2IRDInfo(Data2IRDInfo data2IRDInfo);

	//[FEATURE_CALLER_ID_SUPPORT_START]//
	private static native void natSetCallerIDDetailsCallback(
			CallerIDDetailsHandler callerIDDetailsHandler);

	private static native void natSetModemLineStatusCallback(
			ModemLineStatusHandler modemLineStatusHandler);

	//[FEATURE_CALLER_ID_SUPPORT_END]//

	private static native int natRestoreAudioMuteStatus();

	private static native int natStoreAudioMuteStatus();

	private static native void natSetSoftwareDownloadCallback(
			SoftwareDownloadHandler softwareDownloadHandler);

	private static native void natSetUserMonitoringCallback(
			UserMonitoringHandler monitoringHandler);

	private static native int natGetUserMonitoringOperatingMode();

	private static native boolean natSetUserMonitoringOperatingMode(int mode);

	private static native String natGetSoftwareVersionOnAir();

	//[FEATURE_VM_NATIVE_PROFILING_START]//
	private static native void natEnableNativeMethodProfiling(boolean enable);

	//[FEATURE_VM_NATIVE_PROFILING_END]//

	//[FEATURE_SI_MONITORING_START]//
	private static native void natSetSiMonitoringCallback(
			SIMonitoringHandler siMonitoringHandler);

	private static native void natEnableSiMonitoring(boolean enable);

	//[FEATURE_SI_MONITORING_END]//

	private static native int natGetThirdPartySWInfo(int tps_id,
			ThirdPartySoftwareInfo tps_info);

	private static native int natInitiateThirdPartySWDownload(int tps_id,
			int device_id);

	private static native boolean natIsThirdPartySWDownloadRequired(int tps_id,
			int current_version);

	//[FEATURE_PASSIVE_STANDBY_START]//
	private static native byte natGetSTBStartUpCause();

	//[FEATURE_PASSIVE_STANDBY_END]//

	private static native void natSetAppLaunchConfirmationCallback(Object obj);

	private static native void natStopAppLaunch();

	//[FEATURE_XTV_TWO_STEP_INIT_START]//
	/**
	 * Register the State change listener object to native
	 */
	private static native void natSetSystemStateChangeListenerCallback(
			SystemStateChangeHandler handler);

	private static native int natGetSystemState();

       private static native int  natEnablePVRMode(boolean boxMode);
	//[FEATURE_XTV_TWO_STEP_INIT_END]//

	private static native void natRequestSystemStatus(int systemStatusMask);

	private static native void natStartPinEntryBlockTimer(int timeInterval);

	private static native void natSetFullScreenOSDState(boolean set);

	//[FEATURE_STEREOSCOPIC_3D_SUPPORT_START]//
	private static native int natGetOutputRenderingMode();

	private static native int natSetOutputRenderingMode(int outputRenderingMode);

	//[FEATURE_STEREOSCOPIC_3D_SUPPORT_END]//

	private static native int natSetSystemConfig(int configType, Object obj);

	private static native void natSetTimeUpdateCallback(
			TimeUpdateHandler TimeUpdateHandler);

	private static native boolean natIsTimeAvailable(int type);

	//[FEATURE_AMS_START]//
	private static native int natSetAMSData(AMSLogData data);

	private static native int natInitiateAMSImmediateCallback();

	//[FEATURE_AMS_END]//

	private static native int natFormatDisk(int partition);

	private static native boolean natIsAppLaunchAllowed(String url,
			int engineType);
	
	private static native String natCompressZlib(String source);

	private static native void natSetAppMenuConfigStateCallback(
			ApplicationMenuConfigStateHandler menuConfigHandler);

	//[FEATURE_OPEN_RG_SUPPORTED_START]//
	private static native int natEnableResidentialGateway(boolean enable);
	//[FEATURE_OPEN_RG_SUPPORTED_END]//

	private static native int natSetCustomService(CustomService customService);

	private static native int natGetCustomService(CustomService customService, int purpose);

	private static native int natSetBoxPurchaseMode(int purchaseMode);

	private static native int natGetBoxPurchaseMode();

	private static native int natSetMediaServerSetting(MediaServerSetting server);

	private static native int natGetMediaServerSetting(MediaServerSetting server);

	//[FEATURE_MEDIA_GATEWAY_CLIENT_START]//
	public static native int natConnectToMediaGateway();
	//[FEATURE_MEDIA_GATEWAY_CLIENT_END]//

	private static native int natGetEngineType(String url);

	//[FEATURE_MEDIA_EXTENDER_START]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_START]//
	private static native void natSetUPNPStatusCallback(UpnpStatusHandler handler);
	private static native int natGetUPNPStatus();
	//[FEATURE_MEDIA_EXTENDER_END]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_END]//

	private static native int natEnableAudioSync(boolean enable);

	private static native int natSetStartupServEnableStatus(int enableStatus);

	private static native int natGetStartupServEnableStatus();

	//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_START]//
	private static native int natResetSourceConnFrontEndType(int SourceConnType);
	//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_END]//
	private static native void natSetPassiveStandbyStateCallback(PassiveStandbyStateHandler passiveStandbyHandler);
	
	private static native int natEnablePrimeTimeFeature(boolean enable);

	private static native boolean natIsPrimeTimeFeatureEnabled();	
	private static native int natEnablePIPAutoLaunch(boolean enable);
	private static native boolean natIsPIPAutoLaunchEnabled();
	private static native int natDeleteSTBCache(int featureMask);
	//[FEATURE_RENG_SUPPORT_START]//
	public static native int natSetRecommendationSettings(RecommendationSettings settings);
	public static native int natGetRecommendationSettings(RecommendationSettings settings);
	//[FEATURE_RENG_SUPPORT_END]//

	//[FEATURE_PRIME_TIME_START]//
	public static native int natGetDefaultPrimeTimeConfig(PrimeTimeConfig config);
	//[FEATURE_PRIME_TIME_END]//
	public static native int natSetEulaSettings(EULASettings settings);
	public static native int natGetEulaSettings(EULASettings settings);
	//[FEATURE_TIME_BASED_BLOCK_START]//	
	public static native int natGetTimeBasedMasterLockState();	
	//[FEATURE_TIME_BASED_BLOCK_END]//

	//[FEATURE_PERIODIC_REBOOT_START]//
	private static native void natSetPeriodicRebootCallback(PeriodicRebootStateHandler periodicRebootStateHandler);

	private static native void natSetPeriodicRebootControlStatus(int rebootControlStatus);
	//[FEATURE_PERIODIC_REBOOT_END]//
}
