/******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.core.epg.system                              *
 *  File Name           :  ClientProfileImpl.java                               *
 *  Author              :  Satish Ambati                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to client specific data                    *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:   1.4  $$Author:   sujaln  $$Date:   Jun 25 2007 16:33:52  $     *
 *                                                                              *
 ***********************************************************************************/

package com.nds.core.epg.system;

import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.core.epg.system.transportstream.NetworkConfigImpl;
import com.nds.core.event.EnhancedKeyConfig;
import com.nds.core.pluggable.device.BusInformation;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.ESATABusInformation;
//[FEATURE_PLUGGABLE_DEVICE_START]//
import com.nds.core.pluggable.device.ESATABusInformationImpl;
//[FEATURE_PLUGGABLE_DEVICE_END]//
import com.nds.core.pluggable.device.USBBusInformation;
//[FEATURE_PLUGGABLE_DEVICE_START]//
import com.nds.core.pluggable.device.USBBusInformationImpl;
//[FEATURE_PLUGGABLE_DEVICE_END]//
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.system.CNRInfo;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.system.PersonalBitInfo;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.transportstream.LNBMode;
import com.nds.epg.system.transportstream.LNBConfig;
import com.nds.core.epg.system.transportstream.LNBConfigImpl;

/**
 * The <code>ClientProfileImpl</code> is an implementation of ClientProfile
 * class
 *
 */
public class ClientProfileImpl extends ClientProfile {

	/**
	 * Data Members
	 */
	private int invalidChannelNo;

	private int maxBlockedServices;

	private int maxFavServices;

	private int maxOtherNWStoredServices;

	private int maxOtherNWScannedServices;

	private int minDeviceCapacity;

	private int maxNumUserTuners;

	private int maxParentalRating;

	private int hddDegradedModeSupported;

	private int whiteListUpdateEnabled;

	private int nonCertifiedDeviceAllowedForPVR;

	private int maxNumUsers;

	private int nearestDCASearchEnabled;

	private int maxEPGSrvListInfoCount;

	private int maxNumOfPasswordRetries;

	private static int GIGA_BYTES = 1000000000;

	private int frontPanelType;

	private int appStoreTimeOutValue;

	private int maxProfileServicesUser0;

	private int maxProfileServicesUser1;

	private int maxProfileServicesUser2;

	private int maxProfileServicesUser3;

	private int maxProfileServicesUser4;

	private int defaultLnbMode;

	private int maxSuppressedServices;

	private int maxSATCRDevicesSupported;

	private int terrestrialScanPreference;

	private int maxWishListSize;

	private int maxBissWordLength;

	private int maxUserEditableBissEntries;

	private int maxSkippedServicesUser0;

	private int maxSkippedServicesUser1;

	private int maxSkippedServicesUser2;

	private int maxSkippedServicesUser3;

	private int maxSkippedServicesUser4;

	private int restartLatency;

	private int superLNBEnabled;

	/**
	 * Constructor
	 */
	public ClientProfileImpl() {
		natGetClientProfile(this);
	}

	/**
	 * Get the client specific value from the define
	 * CLIENT_FIRST_INVALID_CHANNEL_NUMBER
	 *
	 * @return client first invalid pseudo channel number
	 */
	public int getClientFirstInvalidChannelNumber() {
		return this.invalidChannelNo;
	}

	/**
	 * Get the client specific value from the define
	 * EPGE_NV_MAX_BLOCKED_SERVICES
	 *
	 * @return client allowed max blocked services count
	 */
	public int getClientMaxNumBlockedServices() {
		return this.maxBlockedServices;
	}

	/**
	 * Get the client specific value from the define EPGE_NV_MAX_FAV_SERVICES
	 *
	 * @return client allowed max favorite services count
	 */
	public int getClientMaxNumFavouriteServices() {
		return this.maxFavServices;

	}

	public int getClientMaxNumOtherNetworkServices() {
		return this.maxOtherNWStoredServices;
	}

	/**
	 * Get the client specific value from the define
	 * EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED
	 *
	 * @return client allowed max Other Network scanned services count
	 *
	 */
	public int getClientMaxNumOtherNetworkScannedServices() {
		return this.maxOtherNWScannedServices;
	}

	public long getClientMinStorageDeviceCapacity() {
		long capacity = 0;

		capacity = this.minDeviceCapacity;

		/*
		 * conversion of disk size from GB to Byte and here 1GB = 1000000000
		 * bytes as some of the device manufacture treat the 1GB value as
		 * 1000000000 bytes not as 1073741824 bytes.
		 */

		capacity = (capacity * GIGA_BYTES);
		return capacity;
	}

	/*
	 * Method to get maximum number of user tuners. If macro
	 * (EPGE_MAX_NUM_TUNERS) is not defined then it returns 2.
	 */

	public int getClientMaxNumUserTuners() {
		return this.maxNumUserTuners;
	}

	public long getClientStorageDeviceCapacityForPVR(final int busType,
			final int deviceCapacity, final int functionality)
			throws IllegalArgumentException {

		if (deviceCapacity < MINIMUM_DISK_CAPACITY
				|| deviceCapacity > MAXIMUM_DISK_CAPACITY) {
			throw new IllegalArgumentException();
		}

		if (functionality != PVR_WITH_RB && functionality != PVR_WITHOUT_RB) {
			throw new IllegalArgumentException();
		}

		final long capacity = natGetStorageDevicecapacityforPVR(busType,
				deviceCapacity, functionality);

		return (capacity * GIGA_BYTES);
	}

	public boolean getClientHddDegradedModeSupported() {
		return ((this.hddDegradedModeSupported == JNI.TRUE) ? true : false);
	}

	/* Method to get max Parental rating supported. */

	public int getClientMaxParentalRating() {
		return this.maxParentalRating;
	}

	public boolean isClientNearestDCASearchEnabled() {
		return (this.nearestDCASearchEnabled == JNI.TRUE) ? true : false;

	}

	/**
	 * Method to get the client support status for White List Update.
	 *
	 * @return false - Disabled, true - Enabled.
	 *
	 */
	public boolean isClientWhiteListUpdateEnabled() {
		return ((this.whiteListUpdateEnabled == JNI.TRUE) ? true : false);
	}

	/**
	 * Method to get the client support status for allowing the non certified
	 * devices for PVR operation.
	 *
	 * @return false - Not allowed, true - Allowed.
	 *
	 */
	public boolean isClientNonCertifiedDeviceAllowedForPVR() {
		return ((this.nonCertifiedDeviceAllowedForPVR == JNI.TRUE) ? true
				: false);
	}

	/*
	 * Method to Get the client specific value from the define
	 * EPGE_NV_MAX_NUM_USERS
	 *
	 * @return client allowed max Number of Users.
	 */

	public int getClientMaxNumOfUsers() {
		return this.maxNumUsers;
	}

	public int getClientMaxSuppressedServices() {
		return this.maxSuppressedServices;
	}

	/*
	 * Method return the maximum number of slot allocated in persistent store to
	 * persist the EPG service info objects. specific define for same is
	 * EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT .
	 *
	 * @return maximum number of EPG service info objects that can be persist in
	 * nvram.
	 */
	public int getClientMaxPersistEPGServiceListInfoCount() {
		return this.maxEPGSrvListInfoCount;
	}

	public int getClientMaxNumOfPasswordRetries() {
		return this.maxNumOfPasswordRetries;
	}

	/*
	 * Method to Get the client specific value from the define
	 * CLIENT_FRONT_PANEL_DISPLAY_TYPE.
	 *
	 * @return client supported Front Panel Type.
	 */
	public int getClientFrontPanelType() {
		return this.frontPanelType;
	}

	/*
	 * Method to get the client specific value from the client define
	 * CLIENT_APPSTORE_ACTIVITY_TIME_OUT. If this client macro is not defined,
	 * then the default value will be 65 sec.
	 *
	 * @return client time out value for AppStore activity to complete.
	 */
	public int getClientAppStoreActivityTimeOut() {
		return this.appStoreTimeOutValue;
	}

	public BusInformation[] getClientWhiteListDevices(final DeviceFilter filter)
			throws IllegalArgumentException {
		int listSize = 0;
		BusInformation bus[] = null;

		if ((null == filter)
				|| !((filter.getBusType() == BusType.USB) || (filter
						.getBusType() == BusType.ESATA))) {
			throw new IllegalArgumentException();
		}

		listSize = natGetWhiteListedDeviceListSize(filter);
		switch (filter.getBusType()) {
		case BusType.USB:
			bus = new USBBusInformation[listSize];
			//[FEATURE_PLUGGABLE_DEVICE_START]//
			for (int i = 0; i < listSize; i++) {
				bus[i] = new USBBusInformationImpl();
			}
			//[FEATURE_PLUGGABLE_DEVICE_END]//
			break;

		case BusType.ESATA:
			bus = new ESATABusInformation[listSize];
			//[FEATURE_PLUGGABLE_DEVICE_START]//
			for (int i = 0; i < listSize; i++) {
				bus[i] = new ESATABusInformationImpl();
			}
			//[FEATURE_PLUGGABLE_DEVICE_END]//
			break;

		default:
			break;

		}
		if (listSize > 0) {
			natGetWhiteListedDeviceList(filter, bus);
		}

		return bus;
	}
	public LNBConfig[] getClientLNBConfig()
		throws IllegalArgumentException {
		int listSize = 0;
		LNBConfig lnbArray[] = null;
		listSize = natGetLnbConfigArray(null);
		if (listSize > 0) {
		lnbArray = new LNBConfig[listSize];
		for (int i = 0; i < listSize; i++) {
				lnbArray[i] = new LNBConfigImpl();
		}
		 	natGetLnbConfigArray(lnbArray);
		}
		return lnbArray;
		}

	/**
	 * Get the client specific value of maximum number of profile services for
	 * the requested used
	 *
	 * Note: This value should not be used to determine whether the profile
	 * feature is enabled or not. This function will only return the client
	 * configured value. Zero will be returned if value is not configured.
	 *
	 * @param userID
	 *            user id mask for which max profile services to be retrieved
	 *
	 * @return client allowed max profile services count for the requested user
	 *
	 * @exception IllegalArgumentException
	 *                if input userId is invalid
	 */
	public int getClientMaxNumProfileServices(final int userId)
			throws IllegalArgumentException {
		int maxProfileServices = 0;

		switch (userId) {
		case DVBService.USER_ID_1:
			maxProfileServices = this.maxProfileServicesUser0;
			break;

		case DVBService.USER_ID_2:
			maxProfileServices = this.maxProfileServicesUser1;
			break;

		case DVBService.USER_ID_3:
			maxProfileServices = this.maxProfileServicesUser2;
			break;

		case DVBService.USER_ID_4:
			maxProfileServices = this.maxProfileServicesUser3;
			break;

		case DVBService.USER_ID_5:
			maxProfileServices = this.maxProfileServicesUser4;
			break;

		default:
			throw new IllegalArgumentException();
		}

		return maxProfileServices;
	}


    public int getClientMaxNumSkippedService(final int userId)
				throws IllegalArgumentException {
			int maxSkippedServices = 0;

			switch (userId) {
			case DVBService.USER_ID_1:
				maxSkippedServices = this.maxSkippedServicesUser0;
				break;

			case DVBService.USER_ID_2:
				maxSkippedServices = this.maxSkippedServicesUser1;
				break;

			case DVBService.USER_ID_3:
				maxSkippedServices = this.maxSkippedServicesUser2;
				break;

			case DVBService.USER_ID_4:
				maxSkippedServices = this.maxSkippedServicesUser3;
				break;

			case DVBService.USER_ID_5:
				maxSkippedServices = this.maxSkippedServicesUser4;
				break;

			case DVBService.USER_ALL:
				maxSkippedServices = this.maxSkippedServicesUser0 + this.maxSkippedServicesUser1
					                 + this.maxSkippedServicesUser2 + this.maxSkippedServicesUser3
					                 + this.maxSkippedServicesUser4;
				break;

			default:
				throw new IllegalArgumentException();
			}

			return maxSkippedServices;
	}


	/**
	 * Method to get default LNB mode
	 *
	 * Note : if mode is zero then it is Universal and non zero mode is assumed
	 * to be SAT-CR
	 *
	 */
	public int getClientDefaultLNBMode() {
		int lnbMode = LNBMode.UNIVERSAL;
		if (this.defaultLnbMode != 0) {
			lnbMode = LNBMode.SATCR;
		}
		return lnbMode;
	}

	/*
	 * Method to Get the client specific default key config for requested
	 * keyCode
	 *
	 * @param keyCode {@link : CoreEventCodes}
	 *
	 * @return configObj {@link EnhancedKeyConfig}
	 */
	public EnhancedKeyConfig getDefaultClientKeyConfig(final int keyCode)
			throws IllegalArgumentException {
		if (keyCode < 0) {
			throw new IllegalArgumentException();
		}

		EnhancedKeyConfig configObj = new EnhancedKeyConfig(keyCode);
		if (natGetClientEnhancedKeyConfig(configObj) != JNI.OK) {
			configObj = null;
		}
		return configObj;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.system.ClientProfile#getSupportedSATCRDevicesId()
	 */
	public int[] getSupportedSATCRDevicesId() {
		int[] satcrDevicesId = null;
		if ((maxSATCRDevicesSupported > 0)
				&& (maxSATCRDevicesSupported <= LNBMode.SUPER_SATCR_EN50607)) {
			satcrDevicesId = new int[maxSATCRDevicesSupported];
			if(natGetSupportedSATCRDevicesId(satcrDevicesId) != JNI.OK){
				satcrDevicesId = null;
			}
		}
		return satcrDevicesId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.system.ClientProfile#isChannelStackingLNBFSupportEnabled()
	 */
	public boolean isChannelStackingLNBFSupportEnabled(){
		return (this.superLNBEnabled == JNI.TRUE) ? true : false;
	}
	
	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.system.ClientProfile#getClientMaxWishListSize()
	 */
	public int getClientMaxWishListSize() {
		return this.maxWishListSize;
	}

	/**
	 * Method to get the type of terrestrial scanning supported by engine. The
	 * information is retrieved from the client macro
	 * CLIENT_TERRESTRIAL_SCAN_PREFERENCE Use Case: This will be used by
	 * applicaion to show the progress bar during service scan
	 *
	 * @return : TERRESTRIAL_SCAN_PREFERRENCE_DVB_T
	 *         TERRESTRIAL_SCAN_PREFERRENCE_DVB_T2
	 *         TERRESTRIAL_SCAN_PREFERRENCE_DVB_T_T2
	 *         TERRESTRIAL_SCAN_PREFERRENCE_DVB_T2_T
	 */
	public int getClientTerrestrialScanPreference() {
		return this.terrestrialScanPreference;
	}

	public PersonalBitInfo getClientPersonalBitInfoByFeature(final int featureId)
			throws IllegalArgumentException {

		if (featureId < FEATURE_ID_COMPANION_DEVICE
				|| featureId > FEATURE_ID_REMOTE_UI) {
			throw new IllegalArgumentException();
		}

		PersonalBitInfoImpl personalBitInfo = new PersonalBitInfoImpl(featureId);

		if (natGetClientPersonalBitInfoByFeature(personalBitInfo) != JNI.OK) {
			personalBitInfo = null;
		}

		return personalBitInfo;
	}

	public CNRInfo getClientCNRInfo() {
		
		CNRInfoImpl cnrInfo = new CNRInfoImpl();
		
		if (natGetClientCnrInfo(cnrInfo) != JNI.OK) {
			cnrInfo = null;
		}
		
		return cnrInfo;
	}
	
	
	public int getClientMaxNumStoredOtherNetworkServices(final int deliveryType) {
		return natGetClientMaxNumStoredONS(deliveryType);
	}

	public int[] getFrontEndTypes() {

		return natGetFrontEndTypes();
	}

	public int getDisplayTimeFormat() {
	    return natGetDisplayTimeFormat();
	}

	public int getBootUpOSDResolution() {
		return natGetBootUpOSDResolution();
	}
	
	public int getClientMaxBISSWordLength() {
		return this.maxBissWordLength;
	}

	public int getClientMaxUserEditableBISSEntries() {
		return this.maxUserEditableBissEntries;
	}

	public int getClientMaxNumSATCRDevices() {

		return natGetMaxSatCrDevices();

	}

	public NetworkConfig[] getClientNetworkConfig(final int networkType)
			throws IllegalArgumentException {
		NetworkConfig config[] = null;

		final int listSize = natGetNetworkInformationListSize(networkType);

		if (listSize > 0) {
			config = new NetworkConfig[listSize];
			for (int index = 0; index < listSize; index++) {
				config[index] = new NetworkConfigImpl();
			}
			natGetNetworkInformationList(networkType, config);
		}
		return config;
	}

	/**
	 * @see com.nds.epg.system.ClientProfile
	 */
	public int getClientDefaultFrontEndType(final int sourceConnType) {

		if ((sourceConnType < SystemManager.SOURCE_CONNECTION_TYPE_HYBRID_SERVICE)
				|| (sourceConnType > SystemManager.SOURCE_CONNECTION_TYPE_SI)) {
			throw new IllegalArgumentException();
		}

        return natGetSourceConnFrontEndType(sourceConnType);
	}

	public int getClientDefaultRestartLatency() {
		return this.restartLatency;
	}

	public int getClientBouquetOffsetForHybrid() {
		return natGetClientBouquetOffsetForHybrid();
	}


	private static native int natGetMaxSatCrDevices();

	private static native int natGetNetworkInformationListSize(int type);

	private static native int natGetNetworkInformationList(int type,
			NetworkConfig[] config);

	private static native int natGetClientProfile(
			ClientProfileImpl clientProfileObj);

	private static native int natGetStorageDevicecapacityforPVR(int busType,
			int deviceCapacity, int functionality);

	private static native int natGetWhiteListedDeviceListSize(
			DeviceFilter filter);

	private static native int natGetWhiteListedDeviceList(DeviceFilter filter,
			BusInformation[] bus);
	private static native int natGetLnbConfigArray(LNBConfig[] lnbarray);

	private static native int natGetClientEnhancedKeyConfig(
			EnhancedKeyConfig configObj);

	private static native int natGetClientPersonalBitInfoByFeature(
			PersonalBitInfoImpl personalBitConfig);

	private static native int natGetClientCnrInfo(CNRInfoImpl cnrInfoConfig);
	
	private static native int natGetClientMaxNumStoredONS(int deliveryType);

	private static native int natGetDisplayTimeFormat();

	private static native int[] natGetFrontEndTypes();

	private static native int natGetClientBouquetOffsetForHybrid();

	private static native int natGetSourceConnFrontEndType(
			int SourceConnType);
			
	private static native int natGetBootUpOSDResolution();
	
	private static native int natGetSupportedSATCRDevicesId(int[] satcrDevices);
}
