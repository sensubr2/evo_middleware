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
 *  Task/Module Name    :  com.nds.core.epg.system.persistentstore				*
 *  File Name           :  PersistentStoreManagerImpl.java        				*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with persistence module          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.26  $$Author:   raghug  $$Date:   Jul 17 2007 18:14:12  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.persistentstore;

import java.util.NoSuchElementException;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_BLUETOOTH_START]//
import com.nds.core.bluetooth.BluetoothAdapterPersistence;
import com.nds.core.bluetooth.BluetoothAdapterPersistenceImpl;
//[FEATURE_BLUETOOTH_END]//
//[FEATURE_GIRGIT_1_0_START]//
import com.nds.core.epg.girgit.ThemeInfoImpl;
//[FEATURE_GIRGIT_1_0_END]//
import com.nds.core.epg.si.service.DVBServiceCategoryImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.si.service.EPGServiceListInfoImpl;
import com.nds.core.epg.system.AudioControlImpl;
//[FEATURE_AUTO_STANDBY_START]//
import com.nds.core.epg.system.AutoStandbyControlImpl;
//[FEATURE_AUTO_STANDBY_END]//
import com.nds.core.epg.system.ClientProfileImpl;
import com.nds.core.epg.system.DiskControlImpl;
import com.nds.core.epg.system.DisplayControlImpl;
//[FEATURE_IP_SUPPORT_START]//
import com.nds.core.epg.system.IPConfigControlImpl;
//[FEATURE_IP_SUPPORT_END]//
import com.nds.core.epg.system.LocaleControlImpl;
import com.nds.core.epg.system.MediaControlImpl;
//[FEATURE_PSTN_CALLBACK_START]//
import com.nds.core.epg.system.ModemControlImpl;
//[FEATURE_PSTN_CALLBACK_END]//
import com.nds.core.epg.system.PVRControlImpl;
import com.nds.core.epg.system.PinControlImpl;
import com.nds.core.epg.system.PlaybackControlImpl;
//[FEATURE_SELECT_NETWORK_INTERFACE_START]// || //[FEATURE_DYNAMIC_RETURNPATH_START]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_START]//
import com.nds.core.epg.system.ReturnPathConfigurationImpl;
//[FEATURE_SELECT_NETWORK_INTERFACE_END]// || //[FEATURE_DYNAMIC_RETURNPATH_END]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_END]//
import com.nds.core.epg.system.ScartControlImpl;
import com.nds.core.epg.system.ScreenSaverSettingsImpl;
import com.nds.core.epg.system.SecondaryPinControlImpl;
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]//
import com.nds.core.epg.system.UPNPDeviceSettingsImpl;
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]//
import com.nds.core.epg.system.VideoControlImpl;
import com.nds.core.epg.system.VideoGuardControlImpl;
//[FEATURE_HDSUPPORT_START]//
import com.nds.core.epg.system.hd.HDControlImpl;
import com.nds.core.epg.system.hd.HDPortImpl;
//[FEATURE_HDSUPPORT_END]//

//[FEATURE_PASSIVE_STANDBY_START]//
import com.nds.core.epg.system.pmm.PassiveStandbyControlImpl;
//[FEATURE_PASSIVE_STANDBY_END]//
import com.nds.core.epg.system.transportstream.CableDeliveryDescriptorImpl;
import com.nds.core.epg.system.transportstream.IPDeliveryDescriptorImpl;
import com.nds.core.epg.system.transportstream.ISDBTNetworkInformationImpl;
import com.nds.core.epg.system.transportstream.LNBConfigImpl;
import com.nds.core.epg.system.transportstream.LNBConnectionConfigImpl;
import com.nds.core.epg.system.transportstream.NetworkConfigImpl;
import com.nds.core.epg.system.transportstream.NetworkInformationImpl;
import com.nds.core.epg.system.transportstream.PreSetCableNetworkInformationImpl;
import com.nds.core.epg.system.transportstream.SatelliteDeliveryDescriptorImpl;
import com.nds.core.epg.system.transportstream.SatelliteNetworkInformationImpl;
import com.nds.core.epg.system.transportstream.Terrestrial2DeliveryDescriptorImpl;
import com.nds.core.epg.system.transportstream.TerrestrialDeliveryDescriptorImpl;
import com.nds.core.epg.system.transportstream.TerrestrialNetworkInformationImpl;
import com.nds.core.epg.system.transportstream.TransportStreamImpl;
import com.nds.core.epg.system.transportstream.TransportStreamManagerImpl;
import com.nds.core.epg.user.BlockedServiceListImpl;
import com.nds.core.epg.user.FavouriteServiceImpl;
import com.nds.core.epg.user.FavouriteServiceListImpl;
import com.nds.core.epg.user.SuperUserImpl;
import com.nds.core.epg.user.UserImpl;
//[FEATURE_IP_PDL_START]//
import com.nds.core.ip.OCTServerInfo;
import com.nds.core.ip.OCTServerInfoImpl;
//[FEATURE_IP_PDL_END]//
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
//[FEATURE_GIRGIT_1_0_START]//
import com.nds.epg.girgit.ThemeInfo;
//[FEATURE_GIRGIT_1_0_END]//
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.EPGServiceListInfo;
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.system.AudioControl;
//[FEATURE_AUTO_STANDBY_START]//
import com.nds.epg.system.AutoStandbyControl;
//[FEATURE_AUTO_STANDBY_END]//
import com.nds.epg.system.ClientProfile;
import com.nds.epg.system.DiskControl;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.DolbyDigitalException;
import com.nds.epg.system.IPConfigControl;
import com.nds.epg.system.LocaleControl;
import com.nds.epg.system.MediaControl;
import com.nds.epg.system.ModemControl;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.PinControl;
import com.nds.epg.system.PlaybackControl;
import com.nds.epg.system.ReturnPathConfiguration;
import com.nds.epg.system.ScartControl;
import com.nds.epg.system.ScreenSaverSettings;
import com.nds.epg.system.SecondaryPinControl;
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]//
import com.nds.epg.system.UPNPDeviceSettings;
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]//
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.hd.HDControl;
import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.persistentstore.NvramVersionInfo;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.pmm.PassiveStandbyControl;
import com.nds.epg.system.transportstream.DeliveryDescriptor;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.LNBConfig;
import com.nds.epg.system.transportstream.LNBConnectionConfig;
import com.nds.epg.system.transportstream.LNBMode;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.UserBandConfig;
import com.nds.epg.user.BlockedServiceList;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.OtherNetworkServiceList;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.User;
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
import com.nds.core.epg.system.transportstream.ATSCTerrestrialNetworkInformationImpl;
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//
//[FEATURE_BISS_START]//
import com.nds.epg.videoguard.biss.BISSConfig;
import com.nds.epg.videoguard.biss.BISSConfigFilter;
//[FEATURE_BISS_END]//
//[FEATURE_EPG_ADS_START]//
import com.nds.core.epg.epgads.AdConfigImpl;
import com.nds.epg.epgads.AdConfig;
//[FEATURE_EPG_ADS_END]//
import com.nds.epg.user.BlockedServiceCategoryList;
import com.nds.core.epg.user.BlockedServiceCategoryListImpl;
//[FEATURE_TIME_BASED_BLOCK_START]//
import com.nds.epg.system.TimeBasedBlockConfig;
import com.nds.core.epg.system.TimeBasedBlockConfigImpl;
//[FEATURE_TIME_BASED_BLOCK_END]//
//[FEATURE_PERIODIC_REBOOT_START]//
import com.nds.epg.system.PeriodicRebootInfo;
import com.nds.core.epg.system.PeriodicRebootInfoImpl;
//[FEATURE_PERIODIC_REBOOT_END]//


/**
 * <code>PersistentStoreImpl</code>
 *
 */
public class PersistentStoreManagerImpl extends PersistentStoreManager {

	private static final boolean featureEnabled = true;

	private static final byte GET = 0;

	private static final byte SET = 1;

	private int MAX_EPG_BUFFER_SIZE = 20;

	/**
	 * Method to know whether it is a new version of NVRAM e.g. the first boot
	 * up or bootup after NVRAM reset.
	 *
	 * @return false if it is a new version of NVRAM and requires setup
	 */
	public boolean isSetupDone() {
		boolean setupDone = true;
		setupDone = natIsSetupDone();

		return setupDone;
	}

	/**
	 * This method must be called when the setup is done by the application.
	 *
	 * @throws PersistentStoreException
	 *             if the setup done bit was unable to be set
	 */
	public void setupDone(final boolean updateSetup)
			throws PersistentStoreException {
		int ret = JNI.ERROR;
		ret = natSetupDone(updateSetup);
		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set setupDone in PersistentStore");
		}
	}

	/**
	 * Deprecated this interface and hence made the implementation throw error
	 * always. This method resets the settings based on the settings mask.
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
	 */
	public void resetSettings(final int settingsMask)
			throws PersistentStoreException {
		throw new PersistentStoreException(
				PersistentStoreException.NVRAM_SET_FAILED,
				"Unable to reset the settings ");
	}

	/**
	 * This method resets the settings based on the settings array given as
	 * input.
	 *
	 * NOTE: NV_ALL_ITEM clears the Persistent store and this change is
	 * reflected only after the box restart.
	 *
	 * @param nvramItemArray
	 *            The nvramItemArray could contains values from
	 *            NvramItemType.java constants, where it could be wrt number of
	 *            items to be reset
	 * @link com.nds.epg.system.persistentstore.NvramItemType
	 * @throws PersistentStoreException
	 *             If an error occured
	 */
	public void resetSettings(final int[] nvramItemArray)
			throws PersistentStoreException, InvalidParameterException {

		int ret = JNI.ERROR;
		if (nvramItemArray == null) {
			throw new InvalidParameterException(0);
		}

		ret = natResetSettings(nvramItemArray);
		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to reset the settings ");
		}
	}

	// Get the Audio Control from NVRAM
	public AudioControl getAudioControl(final byte audioDeviceType)
			throws PersistentStoreException {
		final AudioControlImpl audioControl = new AudioControlImpl(
				audioDeviceType);
		if (natGetAudioControl(audioControl) != JNI.OK)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getAudioControl ");
		return audioControl;
	}

	// Set the Audio Control to NVRAM
	public void setAudioControl(final AudioControl audioControl)
			throws PersistentStoreException {
		final int commitMask = ((AudioControlImpl) audioControl)
				.getCommitMask();
		if (commitMask != 0) {
			if (natSetAudioControl((AudioControlImpl) audioControl) != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to setAudioControl ");
			}
		}
	}

	// Get the DisplayControl from NVRAM
	public DisplayControl getDisplayControl() throws PersistentStoreException {
		final DisplayControlImpl osdControl = new DisplayControlImpl();
		if (natGetOSDControl(osdControl) != JNI.OK)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getOSDControl");
		return osdControl;
	}

	// Set the DisplayControl to NVRAM
	public void setDisplayControl(final DisplayControl osdControl)
			throws PersistentStoreException {
		final int commitMask = ((DisplayControlImpl) osdControl)
				.getCommitMask();
		if (commitMask != 0) {
			if (natSetOSDControl((DisplayControlImpl) osdControl) != JNI.OK)
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to getOSDControl ");
		}
	}

	// Get the ScreenSaver settings from NVRAM.
	public ScreenSaverSettings getScreenSaverSettings()
			throws PersistentStoreException {
		final ScreenSaverSettings screenSaverSettings = new ScreenSaverSettingsImpl();
		if (natGetScreenSaverSettings((ScreenSaverSettingsImpl) screenSaverSettings) != JNI.OK)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get ScreenSaver Settings from NVRAM");
		return screenSaverSettings;
	}

	// Set ScreenSaver settings to NVRAM.
	public void setScreenSaverSettings(
			final ScreenSaverSettings screenSaverSettings)
			throws PersistentStoreException {
		final int commitMask = ((ScreenSaverSettingsImpl) screenSaverSettings)
				.getCommitMask();
		if (commitMask != 0) {
			if (natSetScreenSaverSettings((ScreenSaverSettingsImpl) screenSaverSettings) != JNI.OK)
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to set ScreenSaver Settings to NVRAM");
		}
	}

	/*
	 * Method to set the ServiceListMode in the PersistentStore
	 *
	 * @param serviceListMode
	 *
	 * @throws PersistentStoreException If servicelistMode could not be set in
	 * Persistent Store.
	 */
	public void setServiceListMode(final byte serviceListMode)
			throws PersistentStoreException {

		int ret = JNI.ERROR;

		ret = natSetServiceListMode(serviceListMode);
		if (ret != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	/*
	 * Method to get ServiceListMode from PersistentStore
	 *
	 * @throws PersistentStoreException If ServiceListMode could not be
	 * retrieved from PersistentStore.
	 */
	public byte getServiceListMode() throws PersistentStoreException {

		byte serviceListMode = 0;

		serviceListMode = natGetServiceListMode();
		if (serviceListMode == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return serviceListMode;
	}

	/* Get front end type from NVRAM */
	public int[] getSelectedFrontEndTypes(final int configType)
			throws PersistentStoreException {
		int frontEndTypes[] = null;

		frontEndTypes = natGetSelectedFrontEndTypes(configType);

		if (frontEndTypes == null)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		return frontEndTypes;
	}

	/* Set front end types to NVRAM */
	public void setSelectedFrontEndTypes(final int[] frontEndTypes,
			final boolean persist) throws PersistentStoreException {
		if (natSetSelectedFrontEndTypes(frontEndTypes, persist) == JNI.ERROR)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
	}

	/* Get the Installation Mode from NVRAM*/
	public int getInstallationMode() throws PersistentStoreException {
		int installationMode = natGetInstallationMode();
		if (installationMode == JNI.ERROR)
			throw new PersistentStoreException(PersistentStoreException.NVRAM_GET_FAILED);
		return installationMode;
	}

	/* Set the Installation Mode to NVRAM */
	public void setInstallationMode(int installMode) throws PersistentStoreException {
		if (natSetInstallationMode(installMode) == JNI.ERROR)
			throw new PersistentStoreException(PersistentStoreException.NVRAM_SET_FAILED);
	}

	// Get the LocaleControl from NVRAM
	public LocaleControl getLocaleControl() throws PersistentStoreException {
		final LocaleControlImpl localeControl = new LocaleControlImpl();
		if (natGetLocaleControl(localeControl) != JNI.OK)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getLocaleControl");

		return localeControl;

	}

	// Set the LocaleControl to NVRAM
	public void setLocaleControl(final LocaleControl localeControl)
			throws PersistentStoreException {
		if (natSetLocaleControl((LocaleControlImpl) localeControl) != JNI.OK)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setLocaleControl");
	}

	// Set Pin Control to NVRAM
	public void setPinControlInfo(final PinControl pinControl)
			throws PersistentStoreException {
		final int commitMask = ((PinControlImpl) pinControl).getCommitMask();
		if (commitMask != 0) {
			if (natSetPinControlInfo((PinControlImpl) pinControl) != JNI.OK)
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Persistantstore set failed");
		}
	}

	// Get Pin Control from NVRAM
	public PinControl getPinControlInfo() throws PersistentStoreException {
		final PinControlImpl pinControl = new PinControlImpl();
		if (natGetPinControlInfo(pinControl) != JNI.OK)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Persistantstore Get failed");
		return pinControl;
	}

	// Get the VideoGuardControl from NVRAM
	public VideoGuardControl getVideoGuardControl()
			throws PersistentStoreException {
		final VideoGuardControlImpl videoGuardControl = new VideoGuardControlImpl();
		if (natGetVideoGuardControl(videoGuardControl) != JNI.OK)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getVideoGuardControl");
		return videoGuardControl;
	}

	// Set the VideoGuardControl to NVRAM
	public void setVideoGuardControl(final VideoGuardControl videoGuardControl)
			throws PersistentStoreException {
		final int commitMask = ((VideoGuardControlImpl) videoGuardControl)
				.getCommitMask();
		if (commitMask != 0) {
			if (natSetVideoGuardControl((VideoGuardControlImpl) videoGuardControl) != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to setVideoGuardControl");
			}
		}
	}

	//[FEATURE_PSTN_CALLBACK_START]//
	// Get the ModemControl from NVRAM
	public ModemControl getModemControl() throws PersistentStoreException {
		final ModemControlImpl modemControl = new ModemControlImpl();
		if (natGetModemControl(modemControl) != JNI.OK)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getModemControl");
		return modemControl;
	}

	// Set the ModemControl to NVRAM
	public void setModemControl(final ModemControl modemControl)
			throws PersistentStoreException {
		if (natSetModemControl((ModemControlImpl) modemControl) != JNI.OK)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setModemControl");
	}

	//[FEATURE_PSTN_CALLBACK_END]//

	// Get the VideoControl from NVRAM
	public VideoControl getVideoControl() throws PersistentStoreException {
		final VideoControlImpl videoControl = new VideoControlImpl();
		if (natGetVideoControl(videoControl) != JNI.OK)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getVideoControl");
		return videoControl;
	}

	// Set the VideoControl to NVRAM
	public void setVideoControl(final VideoControl videoControl)
			throws PersistentStoreException {
		final int commitMask = ((VideoControlImpl) videoControl)
				.getCommitMask();
		if (commitMask != 0) {
			if (natSetVideoControl((VideoControlImpl) videoControl) != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to setVideoControl");
			}
		}
	}

	// Get the XTVControl from PSC Database
	public PVRControl getXTVControl() throws PersistentStoreException {
		final PVRControlImpl xtvControl = new PVRControlImpl();
		if (natGetXTVControl(xtvControl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get XTVControl");
		}
		return xtvControl;
	}

	// Set the XTVControl Object to PSC Database
	public void setXTVControl(final PVRControl xtvControl)
			throws PersistentStoreException {
		final int commitMask = ((PVRControlImpl) xtvControl).getCommitMask();
		if (commitMask != 0) {
			if (natSetXTVControl((PVRControlImpl) xtvControl) != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to set XTVControl");
			}
		}
	}

	// Get the XTVDiskControl from Native
	public DiskControl getXTVDiskControl() throws PersistentStoreException {

		final DiskControlImpl xtvDiskControl = new DiskControlImpl();

		if (natGetXTVDiskControl(xtvDiskControl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get XTVControl");
		}
		return xtvDiskControl;
	}

	//[FEATURE_HDSUPPORT_START]//
	public HDControl getHDControl() throws PersistentStoreException {

		final HDControlImpl hdControl = new HDControlImpl();

		if (natGetHDControl(hdControl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get HDControl object");
		}
		return hdControl;
	}

	public void setHDControl(final HDControl hdControl)
			throws PersistentStoreException {
		if (natSetHDControl((HDControlImpl) hdControl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set HDControl object");
		}
	}

	public void loadHDPortSettings(final HDPortImpl hdPort)
			throws PersistentStoreException {
		if (natLoadHDPortSettings(hdPort) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set HDControl object");
		}
	}

	public void setPbitDCRes(final int resolution)
			throws PersistentStoreException {
		if (natSetPbitDCRes(resolution) == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set pbit down conversion resolution");
		}
	}

	public int getPbitDCRes() throws PersistentStoreException {
		final int resolution = natGetPbitDCRes();
		if (resolution == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get pbit down conversion resolution");
		}
		return resolution;
	}
	
	public void saveHDPortSettings(final HDPortImpl hdPort)
			throws PersistentStoreException {
		final int commitMask = hdPort.getHDPortCommitMask();

		if (commitMask != hdPort.COMMIT_NONE_MASK) {
			if (natSaveHDPortSettings(hdPort) != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to set HDControl object");
			}
			hdPort.clearHDPortCommitMask();
		}
	}

	//[FEATURE_HDSUPPORT_END]//

//[FEATURE_IP_SUPPORT_START]//
	// Get the IPConfigControl from NVRAM
	public IPConfigControl getIPConfigControl() throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		final IPConfigControlImpl ipConfigControl = new IPConfigControlImpl();
		jRetValue = natGetIPConfigControl(ipConfigControl);
		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException(jRetValue);
		}
		return ipConfigControl;
	}

	public IPConfigControl getIPConfigControl(byte deviceType)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		final IPConfigControlImpl ipConfigControl = new IPConfigControlImpl();
		ipConfigControl.setDeviceType(deviceType);
		jRetValue = natGetIPConfigControl(ipConfigControl);
		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException(jRetValue);
		}
		return ipConfigControl;
	}

	// Set the IPConfigControl to NVRAM
	public void setIPConfigControl(final IPConfigControl ipConfigControl)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetIPConfigControl(ipConfigControl);
		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException(jRetValue);
		}
	}
//[FEATURE_IP_SUPPORT_END]//

	// Set the XTVDiskControl Object to Native
	public void setXTVDiskControl(final DiskControl xtvDiskControl)
			throws PersistentStoreException {
		final int commitMask = ((DiskControlImpl) xtvDiskControl)
				.getCommitMask();
		if (commitMask != 0) {
			if (natSetXTVDiskControl((DiskControlImpl) xtvDiskControl) != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to set XTVDiskControl");
			}
		}
	}

	// Get the PlaybackControl from Native
	public PlaybackControl getPlaybackControl() throws PersistentStoreException {

		final PlaybackControlImpl playbackcontrol = new PlaybackControlImpl();

		if (natGetPlaybackControl(playbackcontrol) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return playbackcontrol;
	}

	// Set the PlaybackControl Object to Native
	public void setPlaybackControl(final PlaybackControl playbackcontrol)
			throws PersistentStoreException {
		final int commitMask = ((PlaybackControlImpl) playbackcontrol)
				.getCommitMask();
		if (commitMask != 0) {
			if (natSetPlaybackControl((PlaybackControlImpl) playbackcontrol) != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED);
			}
		}
	}

	// Get the count of stored Transport Stream in the NVRAM.
	public int getNumberOfTransportStream() throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natGetTotalTransportStream();
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException();
		}
		return jRetValue;
	}

	// Get the TransportStream Object from NVRAM
	public TransportStream getTransportStream(final int index, final int src,
			final int frontEndType) throws PersistentStoreException,
			InvalidParameterException {
		int deliveryTag = JNI.ERROR;
		TransportStreamImpl TSObj = null;
		DeliveryDescriptor deliveryDesc = null;

		switch (frontEndType) {

		case FrontEndType.SATELLITE:

			deliveryDesc = new SatelliteDeliveryDescriptorImpl();
			break;

		case FrontEndType.CABLE:

			deliveryDesc = new CableDeliveryDescriptorImpl();
			break;

		case FrontEndType.IP:

			deliveryDesc = new IPDeliveryDescriptorImpl(index);
			break;

		case FrontEndType.TERRESTRIAL:
			deliveryTag = natGetDeliveryTagAtIndex(index);
			if (deliveryTag == TransportStream.TS_TYPE_TERRESTRIAL) {
				deliveryDesc = new TerrestrialDeliveryDescriptorImpl();
			} else if (deliveryTag == TransportStream.TS_TYPE_TERRESTRIAL_2) {
				deliveryDesc = new Terrestrial2DeliveryDescriptorImpl();
			}
			break;

		default:
			throw new InvalidParameterException(0,
					"Invalid transportStreamType");

		}
		TSObj = new TransportStreamImpl(index);
		TSObj.setDeliveryDescriptorEx(deliveryDesc);

		if (natGetTransportStream(index, src, TSObj, frontEndType) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_INVALID_DATA,
					"Invalid Transport Stream read");
		}

		if (natGetDeliveryDescriptor(index, src, deliveryDesc, frontEndType) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_INVALID_DATA,
					"Invalid Delivery Desc read");
		}

		TSObj.setDeliveryDescriptorEx(deliveryDesc);
		return TSObj;
	}

	// Set the TransportSTream Object to NVRAM
	public void setTransportStream(final int index, final TransportStream TSObj)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetTransportStream(index, (TransportStreamImpl) TSObj);
		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setTransportStream");
		}
	}

	// Get the count of stored LNB's in the NVRAM.
	public int getNumberOfLNBConfigSettings() throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natGetTotalLNBSettings();
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException();
		}
		return jRetValue;
	}

	// Set LNBConfigSettings from NVRAM
	public void setLNBConfigSettings(final int index,
			final LNBConfig LNBSettings) throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetLNBSettings(index, (LNBConfigImpl) LNBSettings);
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setLNBConfigSettings ");
		}
	}

	public void setActiveNumOfLnbs(final int numOfLnb)
			throws PersistentStoreException {
		if (natSetActiveNumOfLnbs(numOfLnb) == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setActiveNumOfLnbs");
		}
	}

	public int getActiveNumOfLnbs() throws PersistentStoreException {
		final int ret = natGetActiveNumOfLnbs();

		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getActiveNumOfLnbs");
		}
		return ret;
	}

	// Get LNBConfigSettings to NVRAM
	public LNBConfig getLNBConfigSettings(final int index)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		final LNBConfigImpl LNBSettings = new LNBConfigImpl();
		jRetValue = natGetLNBSettings(index, LNBSettings);
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getLNBConfigSettings ");
		}
		return LNBSettings;
	}

	// Set LNB Connection Configuration to NVRAM.
	public void setLNBConnectionConfiguration(
			final LNBConnectionConfig connectionConfig)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natLNBConnectionConfig(SET,(LNBConnectionConfigImpl) connectionConfig);

		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	// Get LNB Connection Configuration from NVRAM
	public LNBConnectionConfig getLNBConnectionConfiguration()
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		final LNBConnectionConfigImpl connectionConfig = new LNBConnectionConfigImpl();
		jRetValue = natLNBConnectionConfig(GET,connectionConfig);

		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return connectionConfig;
	}

	// Get the count of stored NetworkInfo's in the NVRAM.
	public int getNumberOfNetworkInfoSettings() throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natGetTotalNetworkInfoSettings(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException();
		}
		return jRetValue;
	}

	// Get the count of stored NetworkInfo's in the NVRAM.
	public int getNumberOfNetworkInfoSettings(final int nwInfoType)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;

		jRetValue = natGetTotalNetworkInfoSettings(nwInfoType);
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException();
		}
		return jRetValue;
	}

	// Set NetworkInfo from NVRAM
	public void setNetworkInfoSettings(final int index,
			final NetworkInformation networkInfoSettings)
			throws PersistentStoreException, InvalidParameterException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetNetworkInfoSettings(index,
				(NetworkInformationImpl) networkInfoSettings);

		if (jRetValue == JNI.PARAM_ERROR) {
			throw new InvalidParameterException(0, "Invalid tuning parameters");
		}
		if (jRetValue == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setDiSeqcConfigSettings ");
		}

	}

	// Get NetworkInformation from NVRAM if entry point else from client
	public NetworkInformation getNetworkInfoSettings(final int index)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		final NetworkInformationImpl networkInfoSettings = new SatelliteNetworkInformationImpl();
		jRetValue = natGetNetworkInfoSettings(index, networkInfoSettings);
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to get NetworkInformation ");
		}

		return networkInfoSettings;
	}

	// Set NetworkInfo from NVRAM
	public NetworkInformation getNetworkInfoSettings(final int nwInfoType,
			final int index) throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		NetworkInformationImpl networkInfoSettings = null;

		switch (nwInfoType) {
		case NetworkInformation.NETWORK_INFO_TYPE_SATELLITE:
			networkInfoSettings = new SatelliteNetworkInformationImpl();
			break;
		case NetworkInformation.NETWORK_INFO_TYPE_CABLE_PRESET:
			networkInfoSettings = new PreSetCableNetworkInformationImpl();
			break;
		case NetworkInformation.NETWORK_INFO_TYPE_TERRESTRIAL:
			networkInfoSettings = new TerrestrialNetworkInformationImpl();
			break;
		case NetworkInformation.NETWORK_INFO_TYPE_ISDB_TERRESTRIAL:
			networkInfoSettings = new ISDBTNetworkInformationImpl();
			break;

//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
		case NetworkInformation.NETWORK_INFO_TYPE_ATSC_TERRESTRIAL:
			networkInfoSettings = new ATSCTerrestrialNetworkInformationImpl();
			break;
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//

		default:
			break;
		}

		jRetValue = natGetNetworkInfoSettings(index, networkInfoSettings);
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setDiSeqcConfigSettings ");
		}

		return networkInfoSettings;
	}

	// Get the count of stored NetworkConfig's in the NVRAM.
	public int getNumberOfNetworkConfigSettings()
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natGetTotalNetworkConfigSettings(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException();
		}
		return jRetValue;
	}

	// Set NetworkInfo from NVRAM
	public void setNetworkConfigSettings(final int index,
			final NetworkConfig networkConfigSettings)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetNetworkConfigSettings(index,
				(NetworkConfigImpl) networkConfigSettings);
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setDiSeqcConfigSettings ");
		}
	}

	// Set NetworkInfo from NVRAM
	public NetworkConfig getNetworkConfigSettings(final int index)
			throws PersistentStoreException {
		// TODO_ : get the delivery descriptor from the native as per the
		// current
		// implementation we can assume its only satelite
		int retValue = JNI.ERROR;
		final NetworkConfigImpl netConfig = new NetworkConfigImpl(
				((TransportStreamManagerImpl) TransportStreamManager
						.getInstance()).constructEmptyTransportStream());
		retValue = natGetNetworkConfigSettings(index, netConfig);
		if (retValue != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setDiSeqcConfigSettings ");
		}
		return netConfig;
	}

	// Get the default TransportStream from NVRAM
	public TransportStream getDefaultTransportStream(final int frontEndType)
			throws PersistentStoreException, InvalidParameterException {
		int ret = JNI.ERROR;
		final Integer epIndex = new Integer(-1);
		final Integer epSource = new Integer(-1);

		ret = natGetStratupEntryPointIndex(frontEndType, epIndex, epSource);
		if (ret < 0) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED, "Invalid index");
		}
		return this.getTransportStream(epIndex.intValue(), epSource.intValue(),
				frontEndType);
	}

	// Get the default TransportStream index from NVRAM
	public int getDefaultTransportStreamIndex(final int frontEndType)
			throws PersistentStoreException, InvalidParameterException {
		int ret = JNI.ERROR;
		final Integer epIndex = new Integer(-1);
		final Integer epSource = new Integer(-1);

		ret = natGetStratupEntryPointIndex(frontEndType, epIndex, epSource);
		if (ret < 0) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED, "Invalid index");
		}
		if (epSource.intValue() != TransportStreamManager.ENTRY_POINT_LIST_SRC_NVRAM) {
			throw new PersistentStoreException(
					PersistentStoreException.ACTIVE_ENTRY_POINT_NOT_AVAILABLE_IN_NVRAM,
					"Active entry point is not available in the entry point list stored in NVRAM");
		}
		return epIndex.intValue();
	}

	// Get the default TransportStream index from the given source
	public int getDefaultTransportStreamIndex(final int frontEndType,
			final int entryPointListSrc) throws PersistentStoreException,
			IllegalArgumentException {
		int ret = JNI.ERROR;
		final Integer epIndex = new Integer(-1);
		final Integer epSource = new Integer(-1);

		ret = natGetStratupEntryPointIndex(frontEndType, epIndex, epSource);
		if (ret < 0) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED, "Invalid index");
		}
		/*
		 * check if there is mismatch b/w given entry point source and actual
		 * source
		 */
		if (epSource.intValue() != entryPointListSrc) {
			if (TransportStreamManager.ENTRY_POINT_LIST_SRC_NVRAM == entryPointListSrc) {
				throw new PersistentStoreException(
						PersistentStoreException.ACTIVE_ENTRY_POINT_NOT_AVAILABLE_IN_NVRAM,
						"Active entry point is not available in the entry point list stored in NVRAM");
			} else if (TransportStreamManager.ENTRY_POINT_LIST_SRC_CLIENT == entryPointListSrc) {
				throw new PersistentStoreException(
						PersistentStoreException.ACTIVE_ENTRY_POINT_NOT_AVAILABLE_IN_CLIENT,
						"Active entry point is not available in the entry point list given in Client");
			}
		}
		return epIndex.intValue();
	}

	// Set the default TransportStream to NVRAM
	public void setDefaultTransportStream(final int index,
			final int frontEndType, final TransportStream TSObj)
			throws PersistentStoreException {

		/* Set the default entry point index to the given index */
		if (natSetStartupEntryPointIndex(index, frontEndType) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setDefaultTransportStream");
		}
		/* First set the TransportStreamObject at the given index */
		this.setTransportStream(index, TSObj);
	}

	/** Favourites * */

	// Get the Favourite User from NVRAM
	public User getUser(final int index) throws PersistentStoreException {

		final UserImpl favUserImpl = new UserImpl(index);

		// Get the Favourite User at the given index
		if (natGetUser(index, favUserImpl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get Favourites from NVRAM ");
		}

		return (User) favUserImpl;
	}

	// Gets the super user from NVRAM
	public SuperUser getSuperUser() throws PersistentStoreException {

		final SuperUserImpl superUserImpl = new SuperUserImpl();

		// Get the User at the index 0 , which is the super user
		if (natGetUser(0, superUserImpl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get super user from NVRAM ");
		}

		return (SuperUser) superUserImpl;
	}

	// Get the Favourite User from NVRAM
	public User getActiveUser() throws PersistentStoreException {

		final UserImpl favUserImpl = new UserImpl();

		// Get the Favourite User at the given index
		if (natGetActiveUser(favUserImpl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get Favourites from NVRAM ");
		}
		return (User) favUserImpl;
	}

	// Get the Favourite User from NVRAM
	public void setActiveUser(final int userID) throws PersistentStoreException {

		// Get the Favourite User at the given index
		if (natSetActiveUser(userID) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set Acitve user in NVRAM ");
		}
	}

	// Set the Favourite User to NVRAM
	public void setUser(final User user,
			final FavouriteServiceList favServiceList)
			throws PersistentStoreException {

		int ret = JNI.OK;
		int favServiceListSize = 0;
		Object[] favouriteServiceImpl = null;

		if (favServiceList != null) {
			favServiceListSize = favServiceList.size();

			favouriteServiceImpl = ((FavouriteServiceListImpl) favServiceList)
					.getFavouriteServicesArray();
		}
		ret = natSetUser(user.getID(), (UserImpl) user, favouriteServiceImpl,
				favServiceListSize);

		if ((ret == JNI.ERROR) && (favServiceListSize > 0)) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get Favourites from NVRAM ");
		}
	}

//[FEATURE_WISHLIST_START]//
	// Saves the WishList to NVRAM
	public void setWishList(final Object[] obj) throws PersistentStoreException {
		int wishListSize = 0;

		if (obj != null) {
			wishListSize = obj.length;
			if (natSetWishList(obj, wishListSize) != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to save WishList to NVRAM");
			}
		}
	}
//[FEATURE_WISHLIST_END]//

	public boolean isValidUserProfileProperty(final int propertyMask) {
		return natIsValidUserProfileProperty(propertyMask);
	}

	// Get the favourite service list from NVRAM
	public Object[] getFavouriteServiceList(final int userID,
			final int favServiceListSize, final int filter)
			throws PersistentStoreException {

		FavouriteServiceImpl[] favouriteServiceImpl = new FavouriteServiceImpl[favServiceListSize];

		for (int i = 0; i < favServiceListSize; i++) {
			favouriteServiceImpl[i] = new FavouriteServiceImpl();
		}

		int status;
		status = natGetFavouriteServiceList(userID, favouriteServiceImpl,
				favServiceListSize, filter);

		if (status != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get the FavouriteServiceList");
		}

		return favouriteServiceImpl;
	}

	// Clone the favourite user including the favourite service list
	public void cloneUser(final int userID, final UserImpl user)
			throws PersistentStoreException {

		if (natCloneUser(userID, user) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to clone the favourite users list");
		}
	}

	// Remove the favourite user whose id is as given
	public void removeUser(final int index, final int favUserId)
			throws PersistentStoreException {

		if (natRemoveUserAtIndex(index, favUserId) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to clear NVRAM");
		}
	}

	/** Other Network Services ** */

	// Saves the Blocked Service List to NVRAM
	public void setOtherNetworkServiceList(
			final OtherNetworkServiceList otherNetworkServiceList)
			throws PersistentStoreException {

		int ret = JNI.ERROR;

		ret = natSetOtherNetworkServiceList(otherNetworkServiceList);

		if (ret != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to save OtherNetworkServiceList to NVRAM");
		}
	}

	/* Undo the changes made to Other Network Services after last commit call. */
	public void rollbackOtherNetworkServiceList()
			throws PersistentStoreException {
		int ret = JNI.ERROR;

		ret = natRollbackOtherNetworkServiceList();

		if (ret != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to Rollback OtherNetworkServiceList");
		}

	}

	/** Blocked Services *** */

	// Gets the Blocked Service List from NVRAM
	public Object[] getBlockedServiceList(final int size, final int filter)
			throws PersistentStoreException {

		// Get the favourite channels from NVRAM into an integer array
		final int[] blockedChannel = new int[size];

		if (natGetBlockedServiceList(blockedChannel, filter) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to save BlockedServiceList to NVRAM");
		}

		return getObjectArray(blockedChannel);
	}

	// Saves the Blocked Service List to NVRAM
	public void setBlockedServiceList(
			final BlockedServiceList blockedServiceList)
			throws PersistentStoreException {

		int[] blockedChannelList = null;

		// Get the list of channels that are blocked
		if (blockedServiceList != null) {
			blockedChannelList = ((BlockedServiceListImpl) blockedServiceList)
					.getBlockedChannelNumArray();
		}

		if (natSetBlockedServiceList(blockedChannelList) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to save BlockedServiceList to NVRAM");
		}
	}

	// Removes the service from the blocked service list at the give index
	public void removeBlockedService(final int index)
			throws PersistentStoreException {

		if (natRemoveBlockedChannelAtIndex(index) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to remove BlockedService from list");
		}

	}

	// Clears the blocked service list
	public void removeBlockedServiceList() throws PersistentStoreException {

		if (natRemoveAllBlockedService() != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to clear blocked service list");
		}
	}
	
	// Gets the Blocked Service Category List from NVRAM
	public Object[] getBlockedServiceCategoryList(int size)
			throws PersistentStoreException {

		final DVBServiceCategoryImpl[] blockedServiceCategory = new DVBServiceCategoryImpl[size];
		for (int i = 0; i < blockedServiceCategory.length; i++) {
			blockedServiceCategory[i] = new DVBServiceCategoryImpl();
		}

		if (natGetBlockedServiceCategoryList(blockedServiceCategory) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to save BlockedServiceCategoryList to NVRAM");
		}

		return blockedServiceCategory;
	}

	// Saves the Blocked Service Category List to NVRAM
	public void setBlockedServiceCategoryList(
			final BlockedServiceCategoryList blockedServiceCategoryList)
			throws PersistentStoreException {

		if (natSetBlockedServiceCategoryList(((BlockedServiceCategoryListImpl)blockedServiceCategoryList).getServiceCategoryObjectArray(),
				blockedServiceCategoryList.size()) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to save BlockedServiceCategoryList to NVRAM");
		}
	}

	/** ******** Util methods *********** */

	// Gets the list of channel numbers and stores them as array of integers
	public int[] getIntegerArray(final Object[] objectArray) {

		int[] intArray = new int[objectArray.length];

		for (int i = 0; i < objectArray.length; i++) {
			intArray[i] = ((Integer) objectArray[i]).intValue();
		}

		return intArray;
	}

	// Private method that converts an integer array to Object Array
	private Object[] getObjectArray(final int[] intArray) {

		// Create an object array from the integer array
		Object[] objArray = new Object[intArray.length];

		for (int i = 0; i < intArray.length; i++) {
			objArray[i] = new Integer(intArray[i]);
		}

		return objArray;
	}

	/**
	 * Set the given data into the EPG byte buffer in persistent store. This
	 * buffer is very limited in size. Application can use this buffer to store
	 * in Persistance. Note current maximum length supported is 20 bytes.
	 *
	 * Example: Applicatio want to store 5 bytes and they want to start from 4
	 * index then pass the bufferLength =5 and bufferStartIndex =4.
	 *
	 * @param bufferIn
	 *            The buffer containing the data to be written
	 * @param startIndex
	 *            The starting index of buffer
	 * @param bufferLength
	 *            The length of the data in the buffer
	 *
	 * @return
	 *
	 * @throws PersistentStoreException
	 * @throws InvalidParameterException
	 */
	public void setEPGBuffer(final byte[] bufferIn, final int startIndex,
			final int bufferLength) throws PersistentStoreException,
			InvalidParameterException {

		if (bufferLength > 0 && startIndex >= 0
				&& (startIndex + bufferLength) <= MAX_EPG_BUFFER_SIZE) {
			if (JNI.OK != natSetEPGBuffer(bufferIn, startIndex, bufferLength)) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to Set EPGBuffer");
			}
		} else {
			throw new InvalidParameterException(0);
		}
	}

	/**
	 * Get the EPG byte data from persistent store into the passed buffer The
	 * buffer is limited in size and will get a maximum of 20 bytes
	 *
	 * Example: Applicatio want to get 5 bytes and they want to start from 4
	 * index then pass the bufferLength =5 and bufferStartIndex =4.
	 *
	 * @param startIndex
	 *            The starting index of buffer
	 * @param length
	 *            The size of the buffer
	 *
	 * @return Byte Array of EPG Buffer
	 *
	 * @throws PersistentStoreException
	 * @throws InvalidParameterException
	 */
	public byte[] getEPGBuffer(final int startIndex, final int length)
			throws PersistentStoreException, InvalidParameterException {

		byte[] bufferOut = null;

		if (length > 0 && startIndex >= 0
				&& (startIndex + length) <= MAX_EPG_BUFFER_SIZE) {
			bufferOut = new byte[length];
			if (JNI.OK != natGetEPGBuffer(bufferOut, startIndex, length)) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_GET_FAILED,
						"Unable to Get EPGBuffer");
			}
		} else {
			throw new InvalidParameterException(0);
		}

		return bufferOut;
	}

	/** ****************************************************************** ***/

	public int getDolbyDigitalAudioPreference() {
		return natGetDolbyDigitalPreferenceStatus();
	}

	public int getDolbyDigitalOutputMode() {
		return natGetDolbyDigitalOutputMode();
	}

	public int getAudioDeviceOutputMode(final byte audioDeviceType) {
		return natGetAudioDeviceOutputMode(audioDeviceType);
	}

	public void setDolbyDigitalOutputMode(final int outputmode)
			throws DolbyDigitalException {
		if (natSetDolbyDigitalOutputMode(outputmode) == JNI.ERROR) {
			throw new DolbyDigitalException(
					DolbyDigitalException.UNABLE_TO_SET_DOLBY_DIGITAL_OUTPUT);
		}
	}

	public void setAudioDeviceOutputMode(final byte audioDeviceType,
			final int outputMode) throws DolbyDigitalException {
		final int ret = natSetAudioDeviceOutputMode(audioDeviceType, outputMode);
		if (ret == JNI.ERROR) {
			throw new DolbyDigitalException(
					DolbyDigitalException.UNABLE_TO_SET_AUDIO_OUTPUT_PREFERENCE);

		}
		if (ret == JNI.PARAM_ERROR) {
			throw new DolbyDigitalException(
					DolbyDigitalException.INVALID_AUDIO_OUTPUT_PREFERENCE);

		}
	}

	public void setDolbyDigitalAudioPreference(
			final int dolbyDigitalAudioPreference) throws DolbyDigitalException {
		if (natSetDolbyDigitalPreferenceStatus(dolbyDigitalAudioPreference) == JNI.ERROR) {
			throw new DolbyDigitalException(
					DolbyDigitalException.UNABLE_TO_SET_AUDIO_PREFERENCE);
		}
	}

	/**
	 * Sets the broadcaster's network ID in persistent store
	 *
	 * @param networkId
	 * @throws InvalidParameterException
	 * @throws PersistentStoreException
	 */
	public void setBroadcasterNetworkId(final int networkId)
			throws InvalidParameterException, PersistentStoreException {

		int ret = JNI.ERROR;

		if (networkId <= 0) {
			throw new InvalidParameterException(0,
					"Invalid network Id. Network id should be greater than 0");
		}
		ret = natSetBroadcasterNetworkId(networkId);
		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set network ID in PersistentStore");
		}
	}

	/**
	 * Gets the broadcaster's network ID from PersistentStore
	 *
	 * @return
	 * @throws PersistentStoreException
	 */
	public int getBroadcasterNetworkId() throws PersistentStoreException {

		int networkId = 0;

		networkId = natGetBroadcasterNetworkId();
		if (networkId == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to retrieve network ID from PersistentStore");
		}
		return networkId;
	}

	// Set LNBMode to NVRAM

	public void setLNBModeType(final int mode) throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetLNBModeType(mode);
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set LNBModeType");
		}
	}

public void setSwitchModes(final int[] mode) throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetSwitchModes(mode);
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set LNBModeType");
		}
	}


	// Get LNBMode from NVRAM
	public int getLNBModeType() throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natGetLNBModeType();
		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get LNBModeType ");
		}
		return jRetValue;
	}

	// Set satCR Config UB Set to NVRAM
	public void setSatCRConfigUBSet(final int satCRConfigUBSet) throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetSatCrUBConfigSet(satCRConfigUBSet);
		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set SatCR Config UB Set ");
		}
	}

	// Get satCR Config UB Set from NVRAM
	public int getSatCRConfigUBSet() throws PersistentStoreException {
		int jsatCRConfigUBSet = -1; /*invalid config UB set */
		jsatCRConfigUBSet = natGetSatCrUBConfigSet();
		if (jsatCRConfigUBSet == -1) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get SatCR Config UB Set ");
		}
		return jsatCRConfigUBSet;
	}

	public int[] getSwitchModes() throws PersistentStoreException {
		int[] switchModes = null;
		switchModes = natGetSwitchModes();
		if (switchModes == null){
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return switchModes;
	}



	public void getActiveUserbandInfo(final int tunerId,
		final UserBandConfig userbandConfig, final int satcrIdx)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
	jRetValue = natGetActiveUserbandInfo(tunerId, userbandConfig,satcrIdx);

		if (jRetValue < 0) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Persistantstore Get failed");
		}
	}

	public void setActiveUserbandInfo(final int tunerId,
			final UserBandConfig userbandConfig, final int satcrIdx)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetActiveUserbandInfo(tunerId, userbandConfig, satcrIdx);
		if (jRetValue < 0) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Persistantstore set failed");
		}
	}

	public void getSatCrConfig(final int index, final NetworkConfig info)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;

		jRetValue = natGetSatCrConfig(index, info);
		if (jRetValue < 0) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Persistantstore Get failed");
		}
	}
	

	public void setSatCrConfig(final int satcrIndex, final NetworkConfig network)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetSatCrConfig(satcrIndex, network);
		if (jRetValue < 0) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Persistantstore set failed");
		}
	}

	// Saves the userband List to NVRAM
	public void getUserbandConfigList(final Object[] userbandList,
			final int startindex, final int endValue)
			throws PersistentStoreException {
		int ret = JNI.ERROR;
		final int idx = 0;

		ret = natGetUserbandConfigList(userbandList, startindex, endValue,
				LNBMode.SATCR_DEVICE_1, idx);

		if (ret != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get user band configuration list from NVRAM");
		}
	}

	public void getUserbandConfigList(final Object[] userbandList,
			final int startindex, final int endValue, final int satcrDevice, final int satcrIdx)
			throws PersistentStoreException {
		int ret = JNI.ERROR;

		ret = natGetUserbandConfigList(userbandList, startindex, endValue,
				satcrDevice, satcrIdx);

		if (ret != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get user band configuration list from NVRAM");
		}
	}

	// Saves the userband List to NVRAM
	public void setUserbandConfigList(final Object[] userbandList,
			final int startindex, final int endValue, final int satcrIdx)
			throws PersistentStoreException {
		int ret = JNI.ERROR;
		ret = natSetUserbandConfigList(userbandList, startindex, endValue,
				satcrIdx);

		if (ret != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set user band configuration list to NVRAM");
		}
	}

	/**
	 * Sets the active IR unit protocol in persistent store
	 *
	 * @param irUnit
	 * @throws PersistentStoreException
	 */
	public void setActiveIRUnitProtocol(final int irUnit)
			throws PersistentStoreException {
		if (natSetActiveIRUnitProtocol(irUnit) == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to setActiveIRUnit");
		}
	}

	/**
	 * Gets the Active IR unit protocol value from persistent store
	 *
	 * @throws PersistentStoreException
	 */
	public int getActiveIRUnitProtocol() throws PersistentStoreException {
		final Integer activeIRUnit = new Integer(0);

		if (natGetActiveIRUnitProtocol(activeIRUnit) == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getActiveIRUnit");
		}
		return activeIRUnit.intValue();
	}

	//[FEATURE_AUTO_STANDBY_START]//
	// Get the AutoStandbyControl from NVRAM
	public AutoStandbyControl getAutoStandbyControl()
			throws PersistentStoreException {

		final AutoStandbyControlImpl autoStandbyControl = new AutoStandbyControlImpl();
		if (natGetAutoStandbyControl(autoStandbyControl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getAutoStandbyControl");
		}

		return autoStandbyControl;
	}

	// Set the AutoStandbyControl to NVRAM
	public void setAutoStandbyControl(
			final AutoStandbyControl autoStandbyControl)
			throws PersistentStoreException {
		int ret = JNI.ERROR;

		ret = natSetAutoStandbyControl((AutoStandbyControlImpl) autoStandbyControl);

		if (ret != JNI.OK) {
			if (ret == JNI.ERROR) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Exception at setAutoStandbyControl ");
			} else {
				throw new PersistentStoreException(ret);
			}
		}
	}

	//[FEATURE_AUTO_STANDBY_END]//

	/* Get the transportstream entry type */
	public int getEntryType() {
		return natGetTransportStreamType();
	}

	/* Get the list of favouriteuserids for the given channelNum */
	public int[] getUserIdsOfFavCh(final int serviceChannelNum)
			throws PersistentStoreException {
		int[] usersArray = null;
		int ret = 0;

		// Create the Service Cache list.
		ret = natCreateUserListCache(serviceChannelNum);

		if (ret == 0) {
			throw new NoSuchElementException(
					"required service isnt there in the favourites list");
		} else if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get the FavouriteServiceList");
		}
		usersArray = new int[ret];
		ret = natGetUserList(serviceChannelNum, usersArray, 0, ret);

		if (ret != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get the FavouriteServiceList");
		}

		return usersArray;
	}

	/**
	 * Get Nvram Version information from PersistentStore
	 *
	 * @return NvramVersionInfo object
	 */
	public NvramVersionInfo getNvramVersionInfo()
			throws PersistentStoreException {

		int jRetValue = JNI.ERROR;
		final NvramVersionInfoImpl nvramVerInfo = new NvramVersionInfoImpl();
		jRetValue = natGetNvramVersionInfo(nvramVerInfo);
		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get NvramVersionInfo.");
		}
		return nvramVerInfo;
	}

	//[FEATURE_CALLER_ID_SUPPORT_START]//
	// Get the CallerIDDisplayDuration from Persistent Store
	public int getCallerIDDisplayDuration() throws PersistentStoreException {
		int duration = 0;

		duration = natGetCallerIDDisplayDuration();
		if (duration == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getCallerIDDisplayDuration");
		}
		return duration;
	}

	/**
	 * Set the callerID display duration to Persistent Store
	 *
	 * @param duration
	 * @throws InvalidParameterException
	 * @throws PersistentStoreException
	 */
	public void setCallerIDDisplayDuration(final int duration)
			throws InvalidParameterException, PersistentStoreException {

		int ret = JNI.ERROR;

		if (duration < 0) {
			throw new InvalidParameterException(0,
					"Invalid CallerID Display Duration. Duration should be greater than 0");
		}
		ret = natSetCallerIDDisplayDuration(duration);
		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set CallerID Display Duration in PersistentStore");
		}
	}

	//[FEATURE_CALLER_ID_SUPPORT_END]//

	public void commit(final int listCategory) throws PersistentStoreException,
			InvalidParameterException {
		int ret = JNI.ERROR;
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if ((listCategory == EPGServiceList.LIST_CATEGORY_FAVORITE)
					|| (listCategory == EPGServiceList.LIST_CATEGORY_BLOCK)
					|| (listCategory == EPGServiceList.LIST_CATEGORY_OTHER_NETWORK_STORED)
					|| (listCategory == EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES)
					|| (listCategory == EPGServiceList.LIST_CATEGORY_SKIPPED_SERVICES)) {  // bnatikar
				ret = natCommitEPGServiceList(listCategory);
				if (ret != JNI.OK) {
					throw new PersistentStoreException(
							PersistentStoreException.NVRAM_SET_FAILED,
							"Unable to commit EPGServiceList");
				}
			} else {
				throw new InvalidParameterException(0,
						"List is Non Modifiable list");
			}
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	public void commit(final EPGServiceList serviceList, final int operMask)
			throws PersistentStoreException, InvalidParameterException {
		int ret = JNI.ERROR;
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			ret = natCommitEPGServiceList(serviceList, operMask);
			if (ret != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to commit EPGServiceList");
			}
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	public void rollback(final int listCategory)
			throws PersistentStoreException, InvalidParameterException {
		int ret = JNI.ERROR;
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if ((listCategory == EPGServiceList.LIST_CATEGORY_FAVORITE)
					|| (listCategory == EPGServiceList.LIST_CATEGORY_BLOCK)
					|| (listCategory == EPGServiceList.LIST_CATEGORY_OTHER_NETWORK_STORED)
					|| (listCategory == EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES)
					|| (listCategory == EPGServiceList.LIST_CATEGORY_SKIPPED_SERVICES)) {  // bnatikar
				ret = natRollBackEPGServiceList(listCategory);
				if (ret != JNI.OK) {
					throw new PersistentStoreException(
							PersistentStoreException.NVRAM_SET_FAILED,
							"Unable to commit EPGServiceList");
				}
			} else {
				throw new InvalidParameterException(0,
						"List is Non Modifiable list");
			}
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	// Get Pin Control from NVRAM
	public SecondaryPinControl getSecondaryPinControl(final int secondaryPinID)
			throws PersistentStoreException {

		int ret = JNI.ERROR;
		SecondaryPinControlImpl pinControl = null;

		ret = natCheckSecondaryPinControlStatus(secondaryPinID);

		if (ret != JNI.ERROR)
			pinControl = new SecondaryPinControlImpl(secondaryPinID);

		if (pinControl == null)
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Persistantstore Get failed");

		return pinControl;
	}

	public ScartControl getScartControl(final int commitMode)
			throws PersistentStoreException {

		final ScartControlImpl scartControl = new ScartControlImpl(commitMode);

		if (natGetScartControl(scartControl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get ScartControl object");
		}
		return scartControl;
	}

	public void setScartControl(final ScartControl scartControl)
			throws PersistentStoreException {

		if (natSetScartControl((ScartControlImpl) scartControl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set ScartControl object");
		}
	}

	//[FEATURE_IP_PDL_START]//
	/**
	 * Get the OIG/SNTP/PAS server name and port number from persistent store.
	 *
	 * @param serverType
	 *            The int value defined in OCTServerInfo interface for different
	 *            servers.
	 *
	 * @return OCTServerInfo object
	 *
	 * @throws PersistentStoreException
	 */

	public OCTServerInfo getOCTServerInfo(final int serverType)
			throws PersistentStoreException {

		final OCTServerInfo octServerInfo = new OCTServerInfoImpl();

		if (natGetOCTServerInfo(serverType, (OCTServerInfoImpl) octServerInfo) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}

		return octServerInfo;
	}

	//[FEATURE_IP_PDL_END]//

	//[FEATURE_GIRGIT_1_0_START]//
	public ThemeInfo getThemeInfo() throws PersistentStoreException {

		final ThemeInfoImpl themeInfo = new ThemeInfoImpl();

		if (natGetThemeInfo(themeInfo) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return themeInfo;
	}

	public void setThemeInfo(final ThemeInfoImpl themeInfo)
			throws PersistentStoreException {
		if (natSetThemeInfo(themeInfo) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	//[FEATURE_GIRGIT_1_0_END]//

	//[FEATURE_PASSIVE_STANDBY_START]//
	/* Get the AutoStandbyControl from NVRAM */
	public PassiveStandbyControl getPassiveStandbyControl()
			throws PersistentStoreException {

		final PassiveStandbyControlImpl passiveStandbyControl = new PassiveStandbyControlImpl();
		if (natGetPassiveStandbyControl(passiveStandbyControl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Exception at getPassiveStandbyControl");
		}

		return passiveStandbyControl;
	}

	/* Set the AutoStandbyControl to NVRAM */
	public void setPassiveStandbyControl(
			final PassiveStandbyControl passiveStandbyControl)
			throws PersistentStoreException {

		if (natSetPassiveStandbyControl((PassiveStandbyControlImpl) passiveStandbyControl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Exception at setPassiveStandbyControl ");
		}
	}

	//[FEATURE_PASSIVE_STANDBY_END]//

	//[FEATURE_SELECT_NETWORK_INTERFACE_START]// || //[FEATURE_DYNAMIC_RETURNPATH_START]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_START]// 

	// Get the IPConfigControl from NVRAM
	public ReturnPathConfiguration getReturnPathConfiguration()
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		final ReturnPathConfigurationImpl rpathConfig = new ReturnPathConfigurationImpl();
		jRetValue = natGetReturnPathConfiguration(rpathConfig);
		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException(jRetValue);
		}
		return rpathConfig;
	}

	//[FEATURE_SELECT_NETWORK_INTERFACE_END]// || //[FEATURE_DYNAMIC_RETURNPATH_END]// ||  //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_END]// 

	//[FEATURE_SELECT_NETWORK_INTERFACE_START]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_START]// 
	// Set the ReturnPathConfiguration to NVRAM
	public void setReturnPathConfiguration(
			final ReturnPathConfiguration rpathConfig)
			throws PersistentStoreException {
		int jRetValue = JNI.ERROR;
		jRetValue = natSetReturnPathConfiguration(rpathConfig);
		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException(jRetValue);
		}
	}

	//[FEATURE_SELECT_NETWORK_INTERFACE_END]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_END]// 

	//[FEATURE_AUTO_FAVOURITES_START]//
	// Method to retrieve Auto Favourite Service Suppression List from NVRAM.
	public ServiceLocator[] getAutoFavServiceSuppressionList()
			throws PersistentStoreException {

		int ret = JNI.ERROR;
		ServiceLocator[] serviceSuppressionList = null;
		final int suppressedServiceListSize = natGetAutoFavSupressionServiceListSize();

		if (suppressedServiceListSize < 0) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Suppressed Service List for Auto Favourites is Empty.");
		}

		serviceSuppressionList = new DVBServiceLocatorImpl[suppressedServiceListSize];

		if (suppressedServiceListSize > 0) {
			for (int i = 0; i < suppressedServiceListSize; i++) {
				serviceSuppressionList[i] = new DVBServiceLocatorImpl();
			}

			ret = natGetAutoFavSupressionServiceList(serviceSuppressionList,
					suppressedServiceListSize);

			if (ret == JNI.ERROR) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_GET_FAILED,
						"Unable to get the Suppressed Service List for Auto Favourites.");
			}
		}

		return serviceSuppressionList;
	}

	// Method to set Auto Favourite Service Suppression List into NVRAM.
	public void setAutoFavServiceSuppressionList(
			final ServiceLocator[] autoFavSvcSuppressionList)
			throws PersistentStoreException {

		int ret = JNI.ERROR;
		int svcSuppresionListSize = 0;

		svcSuppresionListSize = autoFavSvcSuppressionList.length;

		ret = natSetAutoFavSupressionServiceList(autoFavSvcSuppressionList,
				svcSuppresionListSize);

		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set Auto Favourites Service Suppression list to NVRAM.");
		}
	}

	// Method to retrieve Auto Favourite Genre Suppression List from NVRAM.
	public ServiceCategory getAutoFavGenreSuppressionList()
			throws PersistentStoreException {

		int ret = JNI.ERROR;
		final ServiceCategory autoFavSuppressedGenres = new DVBServiceCategoryImpl();

		ret = natGetAutoFavGenreSupressionList(autoFavSuppressedGenres);

		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get the Suppressed Genre List for Auto Favourites.");
		}

		return autoFavSuppressedGenres;
	}

	// Method to set Auto Favourite Genre Suppression List into NVRAM.
	public void setAutoFavGenreSuppressionList(
			final ServiceCategory autoFavSuppressedGenres)
			throws PersistentStoreException {

		int ret = JNI.ERROR;

		ret = natSetAutoFavGenreSupressionList(autoFavSuppressedGenres);

		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set Auto Favourites Genre Suppression list to NVRAM.");
		}
	}

	//[FEATURE_AUTO_FAVOURITES_END]//

	public MediaControl getMediaControl() throws PersistentStoreException {
		final MediaControlImpl mediaControl = new MediaControlImpl();

		if (natGetMediaControl(mediaControl) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}

		return mediaControl;
	}

	public void setMediaControl(final MediaControlImpl mediaControl)
			throws PersistentStoreException {
		final int commitMask = ((MediaControlImpl) mediaControl)
				.getCommitMask();

		if (commitMask != 0) {
			if (natSetMediaControl(mediaControl) != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED);
			}
		}
	}

	/* Get the EPG servic elist information from NVARM at passed index */

	public EPGServiceListInfo getEPGServiceListInfo(
			final int epgServiceListIndex) throws PersistentStoreException,
			IllegalArgumentException {

		final int maxServiceListcount = ((ClientProfileImpl) (ClientProfile
				.getInstance())).getClientMaxPersistEPGServiceListInfoCount();

		if (epgServiceListIndex < 0
				|| epgServiceListIndex >= maxServiceListcount)
			throw new IllegalArgumentException("Invalid Service List Index");

		final EPGServiceListInfo listInfoObj = new EPGServiceListInfoImpl();

		final int ret = natGetEPGServiceListInfo(epgServiceListIndex,
				listInfoObj);
		if (ret != JNI.OK) {
			throw new PersistentStoreException(ret);
		}
		return listInfoObj;
	}

	/* Set the EPG service list information in NVARM at passed index */

	public void setEPGServiceListInfo(
			final EPGServiceListInfo epgServiceListInfo,
			final int epgServiceListIndex) throws PersistentStoreException,
			IllegalArgumentException {

		final int maxServiceListcount = ((ClientProfileImpl) (ClientProfile
				.getInstance())).getClientMaxPersistEPGServiceListInfoCount();

		if (epgServiceListIndex < 0
				|| epgServiceListIndex >= maxServiceListcount)
			throw new IllegalArgumentException("Invalid Service List Index");

		if (epgServiceListInfo == null)
			throw new IllegalArgumentException(
					"EPGServiceListInfo obejct is null");

		final int ret = natSetEPGServiceListInfo(epgServiceListIndex,
				epgServiceListInfo);

		if (ret != JNI.OK) {
			throw new PersistentStoreException(ret);
		}
	}

	public int getStartupChannelNum() throws PersistentStoreException {
		final int pseudoChannelNum = natGetStartUpChannelNum();
		if (pseudoChannelNum == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}

		return pseudoChannelNum;
	}

	//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]//
	public UPNPDeviceSettings getUPNPDeviceSettings()
			throws PersistentStoreException {
		final UPNPDeviceSettingsImpl upnpSettings = new UPNPDeviceSettingsImpl();

		if (JNI.OK != natGetUpnpDeviceSettings(upnpSettings)) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}

		return upnpSettings;
	}

	public void setUPNPDeviceSettings(final UPNPDeviceSettingsImpl upnpSettings)
			throws PersistentStoreException {
		final int commitMask = ((UPNPDeviceSettingsImpl) upnpSettings)
				.getCommitMask();

		if (commitMask != 0) {
			if (natSetUpnpDeviceSettings(upnpSettings) != JNI.OK) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED);
			}
		}
	}

	//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]//
	
	//[FEATURE_BLUETOOTH_START]//
	public BluetoothAdapterPersistence getBluetoothAdapterPersistence() throws PersistentStoreException {
		final BluetoothAdapterPersistenceImpl bluetoothAdapterPersistence = new BluetoothAdapterPersistenceImpl();

		if (JNI.OK != natGetBluetoothAdapterPersistence(bluetoothAdapterPersistence)) {
			throw new PersistentStoreException(PersistentStoreException.NVRAM_GET_FAILED);
		}

		return bluetoothAdapterPersistence;
	}

	public void setBluetoothAdapterPersistence(final BluetoothAdapterPersistenceImpl bluetoothAdapterPersistence)
			throws PersistentStoreException {
		final int commitMask = ((BluetoothAdapterPersistenceImpl) bluetoothAdapterPersistence).getCommitMask();

		if (commitMask != 0) {
			if (natSetBluetoothAdapterPersistence(bluetoothAdapterPersistence) != JNI.OK) {
				throw new PersistentStoreException(PersistentStoreException.NVRAM_SET_FAILED);
			}
		}
	}
	//[FEATURE_BLUETOOTH_END]//

	public int getSubtitlePreference() throws PersistentStoreException {

		int jRetValue = JNI.ERROR;

		jRetValue = natGetSubtitlePreference();

		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException();
		}
		return jRetValue;
	}

	public void setSubtitlePreference(final int type)
			throws PersistentStoreException {
		if (natSetSubtitlePreference(type) < JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public int getSubtitleTypePreference() throws PersistentStoreException {

		int jRetValue = JNI.ERROR;

		jRetValue = natGetSubtitleTypePreference();

		if (jRetValue < JNI.OK) {
			throw new PersistentStoreException();
		}
		return jRetValue;
	}

	public void setSubtitleTypePreference(final int type)
			throws PersistentStoreException {
		if (natSetSubtitleTypePreference(type) < JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public byte[] getCUGGroupId() throws PersistentStoreException {

		final byte[] groupInfo = natGetCUGGroupId();

		if (groupInfo == null) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return groupInfo;
	}

	public void setServerUrl(final int serverType, final String url)
			throws PersistentStoreException {
		if (natSetServerUrl(serverType, url) == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public String getServerUrl(final int serverType)
			throws PersistentStoreException {
		final String url = natGetServerUrl(serverType);
		if (url == null) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return url;
	}

    //[FEATURE_GENERIC_QR_CODE_SUPPORT_START]//
    public void setQrcodeUrl(final String url)
            throws PersistentStoreException {
        if (natSetQrcodeUrl(url) == JNI.ERROR) {
            throw new PersistentStoreException(
                    PersistentStoreException.NVRAM_SET_FAILED);
        }
    }

    public String getQrcodeUrl()
            throws PersistentStoreException {
        final String url = natGetQrcodeUrl();
        if (url == null) {
            throw new PersistentStoreException(
                    PersistentStoreException.NVRAM_GET_FAILED);
        }
        return url;
    }
//[FEATURE_GENERIC_QR_CODE_SUPPORT_END]//

           //[FEATURE_BISS_START]//
	public void commitBissConfigList(final BISSConfig[] bissConfigArray,final BISSConfigFilter filter)
	 		 throws PersistentStoreException {
		 if (natCommitBISSConfigList(bissConfigArray, bissConfigArray.length, filter) != JNI.OK) {
			 throw new PersistentStoreException(
					 PersistentStoreException.NVRAM_SET_FAILED);
		 }
	 }
              //[FEATURE_BISS_END]//

	//[FEATURE_EPG_ADS_START]//
	public AdConfig getAdConfig() {
		final AdConfigImpl adConfig = new AdConfigImpl();
		natGetAdConfig(adConfig);
		
		return adConfig;
	}

	public void setAdConfig(AdConfig adConfig) throws PersistentStoreException,
			IllegalArgumentException {
		if (null == adConfig) {
			throw new IllegalArgumentException();
		}

		if (JNI.OK != natSetAdConfig(adConfig)) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}
	
	//[FEATURE_EPG_ADS_END]//
	
	public void setEDIDConfig(byte mode) throws PersistentStoreException,
				IllegalArgumentException {
			int ret = JNI.ERROR;
	
			if ((mode < 0) || (mode >1)) {
				throw new IllegalArgumentException("Invalid EDID mode");
			}
			ret = natSetEDIDConfig(mode);
			if (ret == JNI.ERROR) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_SET_FAILED,
						"Unable to set EDID in PersistentStore");
			}		
		}
	
		public int getEDIDConfig() throws PersistentStoreException {
			int mode = 0;
	
			mode = natGetEDIDConfig();
			if (mode == JNI.ERROR) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_GET_FAILED,
						"Unable to retrieve EDID from PersistentStore");
			}
			return mode;
		}

	public String getCountryCode() throws PersistentStoreException {

		final String countryCode = natGetCountryCode();

		if (countryCode == null) {
			throw new PersistentStoreException(PersistentStoreException.COUNTRY_CODE_RETRIEVAL_FAILED);
		}
		return countryCode;

	}
	
	//[FEATURE_TIME_BASED_BLOCK_START]//
	public TimeBasedBlockConfig getTimeBasedServiceBlockConfig() throws PersistentStoreException {
		
		final TimeBasedBlockConfigImpl timeBasedBlockConfig = new TimeBasedBlockConfigImpl();
		if (natGetTimeBasedServiceBlockConfig(timeBasedBlockConfig) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get ServiceBlockTimeConfig");
		}
		return timeBasedBlockConfig;		
	}

	public void setTimeBasedServiceBlockConfig(TimeBasedBlockConfig timeBasedBlockConfig) throws PersistentStoreException {
		if (natSetTimeBasedServiceBlockConfig((TimeBasedBlockConfigImpl) timeBasedBlockConfig) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set ServiceBlockTimeConfig");
		}
	}
	//[FEATURE_TIME_BASED_BLOCK_END]//

	public int getEPGTransparencyLevel() throws PersistentStoreException {

		int jRetValue = JNI.ERROR;
		final Integer epgTranspLevel = new Integer(-1);
		jRetValue = natGetEPGTransparencyLevel(epgTranspLevel);
		if (jRetValue != JNI.OK) {
			throw new PersistentStoreException();
		}
		return epgTranspLevel.intValue();
	}

	public void setEPGTransparencyLevel(final int level)
			throws PersistentStoreException {
		if (natSetEPGTransparencyLevel(level) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public int getDCSSNITPID() throws PersistentStoreException {
		final int ret = natGetDCSSNITPID();

		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return ret;
	}

	public void setDCSSNITPID(final int nitPid) throws PersistentStoreException {
		if (natSetDCSSNITPID(nitPid) == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public int getDCSSMigrationID() throws PersistentStoreException {
		final int ret = natGetDCSSMigrationID();

		if (ret == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return ret;
	}

	public void setDCSSMigrationID(final int migId) throws PersistentStoreException {
		if (natSetDCSSMigrationID(migId) == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	//[FEATURE_PERIODIC_REBOOT_START]//
	public void setPeriodicRebootFeatureStatus(final int status) throws PersistentStoreException {
		if (natSetPeriodicRebootFeatureStatus(status) == JNI.ERROR) {
			throw new PersistentStoreException(PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public PeriodicRebootInfo getPeriodicRebootFeatureInfo() throws PersistentStoreException {
		PeriodicRebootInfoImpl prInfo = new PeriodicRebootInfoImpl();
		final int jRet = natGetPeriodicRebootInfo(prInfo);
		if (JNI.OK != jRet) {
			throw new PersistentStoreException(PersistentStoreException.NVRAM_GET_FAILED);
		}

		return prInfo;
	}
	//[FEATURE_PERIODIC_REBOOT_END]//

	/*
	 * **************** Native functions ****************
	 */
	private static native int natGetEPGServiceListInfo(int index,
			EPGServiceListInfo obj);

	private static native int natSetEPGServiceListInfo(int index,
			EPGServiceListInfo obj);

	private static native int natCheckSecondaryPinControlStatus(
			int secondaryPinID);

	private static native int natGetActiveUserbandInfo(int tunerId,
			UserBandConfig userband, int satcrIdx);

	private static native int natSetActiveUserbandInfo(int tunerId,
			UserBandConfig userband, int satcrIdx);
	
	private static native int natGetSatCrConfig(int index,
			NetworkConfig info);

	private static native int natSetSatCrConfig(int index,
			NetworkConfig info);

	private static native int natGetUserbandConfigList(Object[] userbandList,
			int startindex, int endValue, int satcrDevice, int satcrIdx);

	private static native int natSetUserbandConfigList(Object[] userbandList,
			int startindex, int endValue, int satcrIdx);

	/* Native function that loads default settings on reset */
	private static native int natResetSettings(int[] nvramItemArray);

	/* Native method that checks if the NVRAM is completely filled */
	private static native boolean natIsSetupDone();

	/* Native function that ensures that the NVRAM is written */
	private static native int natSetupDone(boolean updateSetup);

	// AudioControl Settings
	private static native int natGetAudioControl(AudioControlImpl audioControl);

	private static native int natSetAudioControl(AudioControlImpl audioControl);

	// LocaleControl Settings

	private static native int natGetLocaleControl(
			LocaleControlImpl localeControl);

	private static native int natSetLocaleControl(
			LocaleControlImpl localeControl);

	// OSDControl Settings

	private static native int natGetOSDControl(DisplayControlImpl osdControl);

	private static native int natSetOSDControl(DisplayControlImpl osdControl);

	// ScreenSaver Settings
	private static native int natGetScreenSaverSettings(
			ScreenSaverSettingsImpl screenSaverSettings);

	private static native int natSetScreenSaverSettings(
			ScreenSaverSettingsImpl screenSaverSettings);

	// ServiceListMode

	private static native int natSetServiceListMode(byte serviceListMode);

	private static native byte natGetServiceListMode();

	// VideoControl Settings

	private static native int natGetVideoControl(VideoControlImpl videoControl);

	private static native int natSetVideoControl(VideoControlImpl videoControl);

	// VideoGuardControl Settings

	private static native int natGetVideoGuardControl(
			VideoGuardControlImpl videoGuardControl);

	private static native int natSetVideoGuardControl(
			VideoGuardControlImpl videoGuardControl);

	//[FEATURE_PSTN_CALLBACK_START]//
	// ModemControl Settings

	private static native int natGetModemControl(ModemControlImpl modemControl);

	private static native int natSetModemControl(ModemControlImpl modemControl);

	//[FEATURE_PSTN_CALLBACK_END]//

	// XTVControl settings

	private static native int natGetXTVControl(PVRControlImpl xtvControl);

	private static native int natSetXTVControl(PVRControlImpl xtvControl);

	// XTVControl settings

	private static native int natGetXTVDiskControl(
			DiskControlImpl xtvDiskControl);

	private static native int natSetXTVDiskControl(
			DiskControlImpl xtvDiskControl);

	// PlaybackControl settings

	private static native int natGetPlaybackControl(
			PlaybackControlImpl playbackControl);

	private static native int natSetPlaybackControl(
			PlaybackControlImpl playbackControl);

	// Delivery Descriptor

	private static native int natGetDeliveryDescriptor(int index, int src,
			DeliveryDescriptor deliveryDescriptor, int frontEndType);

	// Network Settings

	private static native int natGetTotalNetworkInfoSettings(int nwInfoType);

	private static native int natSetNetworkInfoSettings(int index,
			NetworkInformationImpl networkInfoSettings);

	private static native int natGetNetworkInfoSettings(int index,
			NetworkInformationImpl networkInfoSettings);

	private static native int natGetTotalNetworkConfigSettings(int nwInfoType);

	private static native int natSetNetworkConfigSettings(int index,
			NetworkConfigImpl networkConfigSettings);

	private static native int natGetNetworkConfigSettings(int index,
			NetworkConfigImpl networkConfigSettings);

	// LNB Settings

	private static native int natGetTotalLNBSettings();

	private static native int natSetLNBSettings(int index,
			LNBConfigImpl LNBSettings);

	private static native int natGetLNBSettings(int index,
			LNBConfigImpl LNBSettings);

	private static native int natSetLNBModeType(int mode);

	private static native int natGetLNBModeType();

	// SatCr ConfigSet
	private static native int natSetSatCrUBConfigSet(int satcr_ub_config_set);

	private static native int natGetSatCrUBConfigSet();

	private static native int[] natGetSwitchModes();

	private static native int natSetSwitchModes(int[] mode);

	// TransportStream
	private static native int natGetTotalTransportStream();

	private static native int natGetTransportStreamType();

	private static native int natGetTransportStream(int index, int src,
			TransportStreamImpl TSObj, int frontEndType);

	private static native int natSetTransportStream(int index,
			TransportStreamImpl TSObj);

	private static native int natGetStratupEntryPointIndex(int frontEndType,
			Object index, Object source);

	private static native int natSetStartupEntryPointIndex(int index,
			int frontEndType);

	private static native int natGetDeliveryTagAtIndex(int index);

	// User related

	private static native int natGetUser(int index, UserImpl favUserImpl);

	private static native int natGetActiveUser(UserImpl favUserImpl);

	private static native int natSetActiveUser(int userID);

	private static native int natSetUser(int userID, UserImpl favUser,
			Object[] favList, int size);

	private static native boolean natIsValidUserProfileProperty(int propertyMask);

	private static native int natGetFavouriteServiceList(int favUserID,
			FavouriteServiceImpl[] favList, int size, int filter);

	private static native int natCloneUser(int favouriteUserID,
			UserImpl favouriteUser);

	private static native int natRemoveUserAtIndex(int index, int favUserId);

	private static native int natCreateUserListCache(int serviceChannelNum);

	private static native int natGetUserList(int serviceChannelNum,
			int[] userList, int startIndex, int listSize);

	// VideoGuard related

	// Other Network service related.

	private static native int natSetOtherNetworkServiceList(
			OtherNetworkServiceList otherNetworkServiceList);

	private static native int natRollbackOtherNetworkServiceList();

	//Region info related
	private static native String natGetCountryCode();
		
	// BlockedServiceList

	private static native int natSetBlockedServiceList(int[] blockedChannelList);
	
	private static native int natGetBlockedServiceList(
			int[] blockedChannelList, int filter);

	private static native int natRemoveBlockedChannelAtIndex(int index);

	private static native int natRemoveAllBlockedService();

	private static native int natGetBlockedServiceCategoryList(
			DVBServiceCategoryImpl[] blockedServiceCategoryList);

	private static native int natSetBlockedServiceCategoryList(Object[] blockedServiceCategoryList,int size);

	/*** ***************************************************************** ***/

	private static native int natSetDolbyDigitalPreferenceStatus(
			int dolbyDigitalAudioPreference);

	private static native int natSetAudioDeviceOutputMode(byte audioDeviceType,
			int outputPref);

	private static native int natSetDolbyDigitalOutputMode(int outputmode);

	private static native int natGetDolbyDigitalPreferenceStatus();

	private static native int natGetDolbyDigitalOutputMode();

	private static native int natGetAudioDeviceOutputMode(byte audioDeviceType);

	private static native int natSetEPGBuffer(byte[] bufferIn, int startIndex,
			int bufferLength);

	private static native int natGetEPGBuffer(byte[] bufferOut, int startIndex,
			int length);

	// Broadcaster Network ID

	private static native int natSetBroadcasterNetworkId(int networkId);

	private static native int natGetBroadcasterNetworkId();

	//[FEATURE_HDSUPPORT_START]//
	private static native int natGetHDControl(HDControlImpl hdControl);

	private static native int natSetHDControl(HDControlImpl hdControl);

	private static native int natLoadHDPortSettings(HDPortImpl hdPort);

	private static native int natSaveHDPortSettings(HDPortImpl hdPort);

	private static native int natSetPbitDCRes(int resolution);

	private static native int natGetPbitDCRes();

	//[FEATURE_HDSUPPORT_END]//

	private static native int natSetActiveNumOfLnbs(int numOfLnb);

	private static native int natGetActiveNumOfLnbs();

	private static native int natSetActiveIRUnitProtocol(int irUnit);

	private static native int natGetActiveIRUnitProtocol(Integer irUnit);

	// IPConfigControl Settings
//[FEATURE_IP_SUPPORT_START]//
	private static native int natGetIPConfigControl(
			IPConfigControl ipConfigControl);

	private static native int natSetIPConfigControl(
			IPConfigControl ipConfigControl);
//[FEATURE_IP_SUPPORT_END]//

	//[FEATURE_SELECT_NETWORK_INTERFACE_START]// || //[FEATURE_DYNAMIC_RETURNPATH_START]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_START]//

	// ReturnPathConfiguration Settings
	private static native int natGetReturnPathConfiguration(
			ReturnPathConfiguration ipConfigControl);

	//[FEATURE_SELECT_NETWORK_INTERFACE_END]// || //[FEATURE_DYNAMIC_RETURNPATH_END]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_END]// 

	//[FEATURE_SELECT_NETWORK_INTERFACE_START]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_START]// 

	private static native int natSetReturnPathConfiguration(
			ReturnPathConfiguration ipConfigControl);

	//[FEATURE_SELECT_NETWORK_INTERFACE_END]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_END]// 

	//[FEATURE_AUTO_STANDBY_START]//
	private static native int natGetAutoStandbyControl(
			AutoStandbyControlImpl autoStandbyControl);

	private static native int natSetAutoStandbyControl(
			AutoStandbyControlImpl autoStandbyControl);

	//[FEATURE_AUTO_STANDBY_END]//

	private static native int natSetPinControlInfo(PinControlImpl parentalConfig);

	private static native int natGetPinControlInfo(PinControlImpl parentalConfig);

	// NvramVersion Information
	private static native int natGetNvramVersionInfo(
			NvramVersionInfo nvramVerInfo);

	//[FEATURE_CALLER_ID_SUPPORT_START]//
	// CallerID
	private static native int natGetCallerIDDisplayDuration();

	private static native int natSetCallerIDDisplayDuration(int duration);

	//[FEATURE_CALLER_ID_SUPPORT_END]//

	//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
	private static native int natCommitEPGServiceList(int listCategory);

	private static native int natCommitEPGServiceList(
			EPGServiceList scanServiceList, int operMask);

	private static native int natRollBackEPGServiceList(int listCategory);

	//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//

	private static native int natGetScartControl(ScartControlImpl scartControl);

	private static native int natSetScartControl(ScartControlImpl scartControl);

	//[FEATURE_IP_PDL_START]//
	private static native int natGetOCTServerInfo(int serverType,
			OCTServerInfoImpl octServerInfo);

	//[FEATURE_IP_PDL_END]//

	//[FEATURE_GIRGIT_1_0_START]//
	private static native int natGetThemeInfo(ThemeInfoImpl themeInfo);

	private static native int natSetThemeInfo(ThemeInfoImpl themeInfo);

	//[FEATURE_GIRGIT_1_0_END]//
	/* Native method to get the Front end type */
	private static native int[] natGetSelectedFrontEndTypes(int configType);

	/* Native method to Set the Front end type */
	private static native int natSetSelectedFrontEndTypes(int[] frontEndTypes,
			boolean persist);

	/* Native method to Get the Installation mode type */
	private static native int natGetInstallationMode();

	/* Native method to Set the Installation mode type */
	private static native int natSetInstallationMode(int installMode);

	//[FEATURE_PASSIVE_STANDBY_START]//
	private static native int natGetPassiveStandbyControl(
			PassiveStandbyControlImpl passiveStandbyControl);

	private static native int natSetPassiveStandbyControl(
			PassiveStandbyControlImpl passiveStandbyControl);

	//[FEATURE_PASSIVE_STANDBY_END]//

	//[FEATURE_AUTO_FAVOURITES_START]//
	private static native int natGetAutoFavSupressionServiceListSize();

	private static native int natGetAutoFavSupressionServiceList(
			ServiceLocator[] autoFavSvcSuppressionList, int size);

	private static native int natSetAutoFavSupressionServiceList(
			ServiceLocator[] autoFavSvcSuppressionList, int size);

	private static native int natGetAutoFavGenreSupressionList(
			ServiceCategory autoFavSuppressedGenres);

	private static native int natSetAutoFavGenreSupressionList(
			ServiceCategory autoFavSuppressedGenres);

	//[FEATURE_AUTO_FAVOURITES_END]//
	private static native int natGetMediaControl(MediaControlImpl mediaControl);

	private static native int natSetMediaControl(MediaControlImpl mediaControl);

	private static native int natGetStartUpChannelNum();

	//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]//
	private static native int natGetUpnpDeviceSettings(
			UPNPDeviceSettingsImpl SettingsData);

	private static native int natSetUpnpDeviceSettings(
			UPNPDeviceSettingsImpl SettingsData);

	//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]//
	
	//[FEATURE_BLUETOOTH_START]//
	private static native int natGetBluetoothAdapterPersistence(
			BluetoothAdapterPersistenceImpl bluetoothAdapterPersistence);

	private static native int natSetBluetoothAdapterPersistence(
			BluetoothAdapterPersistenceImpl bluetoothAdapterPersistence);
	//[FEATURE_BLUETOOTH_END]//

	private static native int natGetSubtitlePreference();

	private static native int natSetSubtitlePreference(int type);

	private static native int natGetSubtitleTypePreference();

	private static native int natSetSubtitleTypePreference(int type);

	private static native byte[] natGetCUGGroupId();

//[FEATURE_WISHLIST_START]//
	private static native int natSetWishList(Object[] wishList, int size);
//[FEATURE_WISHLIST_END]//

        private static native int natSetServerUrl(int serverType, String url);

	private static native String natGetServerUrl(int serverType);
//[FEATURE_GENERIC_QR_CODE_SUPPORT_START]//
   private static native int natSetQrcodeUrl(String url);

   private static native String natGetQrcodeUrl();

//[FEATURE_GENERIC_QR_CODE_SUPPORT_END]//

	private static native int natLNBConnectionConfig(byte action, LNBConnectionConfigImpl connectionConfig);

	//[FEATURE_EPG_ADS_START]//
	/* Epg Ads Config */
	private static native void natGetAdConfig(AdConfigImpl adConfig);

	private static native int natSetAdConfig(AdConfig adConfig);
	//[FEATURE_EPG_ADS_END]//

          //[FEATURE_BISS_START]//
	private static native int natCommitBISSConfigList(
			BISSConfig[] bissConfigArray, int listSize, BISSConfigFilter filter);
        //[FEATURE_BISS_END]//
        
		/* EDID mode*/
		private static native int natSetEDIDConfig(byte mode);
		
		private static native int natGetEDIDConfig();
	//[FEATURE_TIME_BASED_BLOCK_START]//		
		private static native int natGetTimeBasedServiceBlockConfig(TimeBasedBlockConfigImpl timeBasedBlockConfig);
		
		private static native int natSetTimeBasedServiceBlockConfig(TimeBasedBlockConfigImpl timeBasedBlockConfig);		
	//[FEATURE_TIME_BASED_BLOCK_END]//		

     /*native function to get EPG transparency level from persistent memory*/
	private static native int natGetEPGTransparencyLevel(Integer level);

	/*native function to set EPG transparency level to persistent memory*/
	private static native int natSetEPGTransparencyLevel(int level);

	/*native function to get DCSS nit pid from persistent memory*/
	private static native int natGetDCSSNITPID();

	/*native function to set DCSS nit pid to persistent memory*/
	private static native int natSetDCSSNITPID(int nitPid);

	/*native function to get DCSS migration ID from persistent memory*/
	private static native int natGetDCSSMigrationID();

	/*native function to set DCSS migration ID to persistent memory*/
	private static native int natSetDCSSMigrationID(int migId);

	//[FEATURE_PERIODIC_REBOOT_START]//
	/* native function to set Periodic reboot feature status in persistent memory */
	private static native int natSetPeriodicRebootFeatureStatus(int status);

	/* native function to Get Periodic reboot feature info from persistent memory */
	private static native int natGetPeriodicRebootInfo(PeriodicRebootInfoImpl prinfo);
	//[FEATURE_PERIODIC_REBOOT_END]//
}
