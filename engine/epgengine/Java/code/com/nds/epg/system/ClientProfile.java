/* ******************************************************************************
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
 *  Task/Module Name    :  com.nds.epg.system                                   *
 *  File Name           :  ClientProfile.java                                   *
 *  Author              :  Satish Ambati                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to get client specific data                *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:   1.4  $$Author:   sujaln  $$Date:   Jun 25 2007 16:33:52  $     *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.system;

import com.nds.core.epg.system.ClientProfileImpl;
import com.nds.core.event.EnhancedKeyConfig;
import com.nds.core.pluggable.device.BusInformation;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.epg.system.transportstream.LNBMode;
import com.nds.epg.system.transportstream.LNBConfig;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.user.WishList;

/**
 * The <code>ClientProfile</code> is a Singleton class that is the central point
 * for retrieving the client specific data
 *
 */
public abstract class ClientProfile {

	/**
	 * Constant defined to check minimum storage device capacity.
	 */
	public static final int MINIMUM_DISK_CAPACITY = 1;

	/**
	 * Constant defined to check maximum storage device capacity.
	 */
	public static final int MAXIMUM_DISK_CAPACITY = 2;

	/**
	 * Constant defined for PVR functionality with RB.
	 */
	public static final int PVR_WITH_RB = 1;

	/**
	 * Constant defined for PVR functionality without RB.
	 */
	public static final int PVR_WITHOUT_RB = 2;

	/**
	 * Only DVB-T scan is supported.
	 */
	public static final int TERRESTRIAL_SCAN_PREFERRENCE_DVB_T = 0;

	/**
	 * Only DVB-T2 scan is supported.
	 */
	public static final int TERRESTRIAL_SCAN_PREFERRENCE_DVB_T2 = 1;

	/**
	 * Both DVB-T and DVB-T2 scans are supported with the preference to DVB-T
	 */
	public static final int TERRESTRIAL_SCAN_PREFERRENCE_DVB_T_T2 = 2;

	/**
	 * Both DVB-T and DVB-T2 scans are supported with the preference to DVB-T2
	 */
	public static final int TERRESTRIAL_SCAN_PREFERRENCE_DVB_T2_T = 3;

	/**
	 * Constant for Companion Device Feature
	 */
	public static final int FEATURE_ID_COMPANION_DEVICE = 1;

	/**
	 * Constant for MRDVR Feature
	 */
	public static final int FEATURE_ID_MRDVR = 2;

	/**
	 * Constant for Remote UI Feature
	 */
	public static final int FEATURE_ID_REMOTE_UI = 3;

	/**
	 * Instance of ClientProfileImpl class
	 */
	private static ClientProfile _instance = null;

	/**
	 * This method returns an instance of the ClientProfile and executes any
	 * internal initialization.
	 *
	 * @return An Instance of the ClientProfileImpl - subsequent calls to this
	 *         method will return the same instance
	 */
	public static ClientProfile getInstance() {
		if (_instance == null) {
	       	       _instance = new ClientProfileImpl();
			}
		return _instance;
	}

	/**
	 * Get the client specific value from the define
	 * CLIENT_FIRST_INVALID_CHANNEL_NUMBER
	 *
	 * @return client first invalid pseudo channel number
	 *
	 */
	public abstract int getClientFirstInvalidChannelNumber();

	/**
	 * Get the client specific value from the define
	 * EPGE_NV_MAX_BLOCKED_SERVICES
	 *
	 * @return client allowed max blocked services count
	 *
	 */
	public abstract int getClientMaxNumBlockedServices();

	/**
	 * Get the client specific value from the define EPGE_NV_MAX_FAV_SERVICES
	 *
	 * @return client allowed max favourite services count
	 *
	 */
	public abstract int getClientMaxNumFavouriteServices();

	/**
	 * Get the client specific value from the define
	 * EPGE_MAX_OTHER_NETWORK_SERVICES_STORED
	 *
	 * @return client allowed max Other Network services count.
	 *
	 */
	public abstract int getClientMaxNumOtherNetworkServices();

	/**
	 * Get the client specific value from the define
	 * EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED
	 *
	 * @return client allowed max Other Network scanned services count
	 *
	 */
	public abstract int getClientMaxNumOtherNetworkScannedServices();

	/**
	 * Method to get Device capacity in bytes. If
	 * macro(CLIENT_XTVLITE_MIN_DISK_CAPACITY) is not defined then it returns 0.
	 *
	 * @return client allowed min device capacity.
	 *
	 */
	public abstract long getClientMinStorageDeviceCapacity();

	/**
	 * Method to get maximum number of user tuners. If macro
	 * (EPGE_MAX_NUM_USER_TUNERS) is not defined then it returns 2.
	 *
	 * @return client allowed max user tuners.
	 *
	 */
	public abstract int getClientMaxNumUserTuners();

	/**
	 * Method to get client defined minimum or maximum device capacity in bytes
	 * to enable PVR functionality including RB or excluding RB on DVRLite box.
	 * If client macro (CLIENT_DVRLITE_DISK_CAPACITY_FOR_PVR)
	 * (CLIENT_DVRLITE_DISK_CAPACITY_FOR_PVR_WITHOUT_RB) is not defined then it
	 * returns 0.
	 *
	 * @param busType
	 *            the bus type * @see com.nds.core.pluggable.device.BusType
	 * @param deviceCapacity
	 *            - {@link ClientProfile#MINIMUM_DISK_CAPACITY} or
	 *            {@link ClientProfile#MAXIMUM_DISK_CAPACITY}
	 *
	 * @param functionality
	 *            tells PVR function with RB or without RB-
	 *            {@link ClientProfile#PVR_WITH_RB} or
	 *            {@link ClientProfile#PVR_WITHOUT_RB}
	 *
	 * @return required storage device capacity. We read capacity in GB from
	 *         client.h and multilpy it with 1000000000 to convert into bytes.
	 *
	 * @throws IllegalArgumentException
	 *             - If wrong arguments are passed. - In case if client value is
	 *             not defined for the passed busType
	 *
	 */
	public abstract long getClientStorageDeviceCapacityForPVR(int busType,
			int deviceCapacity, int functionality)
			throws IllegalArgumentException;

	/**
	 * Method to get the client support for Hard disk Degraded mode.
	 *
	 * @return client support for Hard disk degraded mode.
	 *
	 */
	public abstract boolean getClientHddDegradedModeSupported();

	/**
	 * Method to get max parental rating supported from the client defined macro
	 * CLIENT_MAX_PARENTAL_RATING_VALUE. If macro is not defined then it returns
	 * default value as 15.
	 *
	 * @return Max parental rating supported.
	 */
	public abstract int getClientMaxParentalRating();

	/**
	 * Method to get the client support status for White List Update.
	 *
	 * @return false - Disabled, true - Enabled.
	 *
	 */
	public abstract boolean isClientWhiteListUpdateEnabled();

	/**
	 * Method to get the client support for Nearest DCA search.
	 *
	 * @return false - Disabled, true - Enabled.
	 *
	 */
	public abstract boolean isClientNearestDCASearchEnabled();

	/**
	 * Method to get the client support status for allowing the non certified
	 * devices for PVR operation.
	 *
	 * @return false - Not allowed, true - Allowed.
	 *
	 */
	public abstract boolean isClientNonCertifiedDeviceAllowedForPVR();

	/**
	 * Method to Get the client specific value from the define
	 * EPGE_MAX_NUM_OF_USERS
	 *
	 * @return client allowed max Number of Users.
	 */
	public abstract int getClientMaxNumOfUsers();

    /**
	 * Method to Get the client specific value from the define
	 * EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES
	 *
	 * @return client allowed maximum number of suppressed services.
	 */
	public abstract int getClientMaxSuppressedServices();

	/**
	 * Method return the maximum number of slot allocated in persistent store to
	 * persist the EPG service info objects. specific define for same is
	 * EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT .
	 *
	 * @return maximum number of EPG service info objects that can be persist in
	 *         nvram.
	 */
	public abstract int getClientMaxPersistEPGServiceListInfoCount();

	/**
	 * Method to get the client specific value from the client define
	 * CLIENT_DEFAULT_PIN_CONTROL. If this client macro is not defined, then the
	 * default value will be 0.
	 *
	 * @return client allowed max number of password retry attempts
	 */
	public abstract int getClientMaxNumOfPasswordRetries();

	/**
	 * Method to get the client specific value from the client define
	 * CLIENT_APPSTORE_ACTIVITY_TIME_OUT. If this client macro is not defined, then the
	 * default value will be 65 seconds.
	 *
	 * @return client specific time out value in seconds for AppStore activity to complete.
	 *
	 */
	public abstract int getClientAppStoreActivityTimeOut();

	/**
	 * Method is used to get the supported white list device .The information is
	 * retrieved from the client macro CLIENT_WHITE_LISTED_ESATA_DEVICE_LIST or
	 * CLIENT_WHITE_LISTED_DEVICE_LIST. If the client macro or
	 * FEATURE_PLUGGABLE_DEVICE is not defined then empty array will be
	 * returned. Currently only mass storage device type and USB/ESATA bus type
	 * will be supported. For other types of devices/bus types
	 * IllegalArgumentException is thrown. Only product id and vendor id in case
	 * of USB, and devicename, model number and firmware revision in the case of
	 * ESATA will be valid. Other fields will be invalid.
	 *
	 * @param DeviceFilter
	 *            - Currently only the bus type filter is supported. The device
	 *            type filter is not supported.
	 *
	 * @return BusInformation[] - Array of the eSATA or USB white list devices.
	 *
	 * @throws IllegalArgumentException
	 *             - if the input parameter is null object
	 */
	public abstract BusInformation[] getClientWhiteListDevices(
			DeviceFilter filter) throws IllegalArgumentException;

	/**
	 * Method is used to returns the LNB configuration parameter for the
	 * supported LNB types by the client. If the client
	 * CLIENT_MULTIPLE_LNB_TYPES_CONFIG macro is not defined then null array
	 * will be returned object is returned.
	 *
	 * @return LNBConfig
	 * @see {@link LNBConfig}
	 */
	public abstract LNBConfig[] getClientLNBConfig(
				) throws IllegalArgumentException;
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
	public abstract int getClientMaxNumProfileServices(int userId)
			throws IllegalArgumentException;


	/**
     * Get the client specific value of maximum number of skipped
     * service for the requested user
     *
     * Note: This value should not be used to determine whether the
     * skipped service feature is enabled or not. This function will
     * only return the client configured value. Zero will be
     * returned if value is not configured.
     *
     * @param userID
     *			  user id mask for which max skipped service to be
     *			  retrieved
     *
     * @return client allowed max skipped service count for the
     * requested user
     *
     * @throws IllegalArgumentException
     *				  if input userId is invalid
     */
    public abstract int getClientMaxNumSkippedService(int userId)
            throws IllegalArgumentException;

	/**
	 * Method to get the client specific value from the client define
	 * CLIENT_DEFAULT_LNB_MODE. If this client macro is not defined, then the
	 * default value will be UNIVERSAL.
	 *
	 * @return LNBMode
	 * @see LNBMode#UNIVERSAL
	 * @see LNBMode#SATCR
	 *
	 */
	public abstract int getClientDefaultLNBMode();

	/**
	 * Method to get default key(enhanced) config from engine.Default config map
	 * is statically defined as per client requirement. Application can query
	 * the attributes for any client defined enhanced key.Following method can
	 * be called by sending respective key code against which it seeks
	 * information.<br>
	 * Use Case:If application wants to change the attribute of any enhanced key
	 * then It can first query the default config for respective key to know the
	 * type and duration of particular key<br>
	 * Get API defined under <code>{@link EnhancedKeyConfig}</code> can be used
	 * to get default attributes of the key. <br>
	 *
	 * @param keyCode
	 *            : Key code value. Refer {@link : CoreEventCodes}
	 * @throws IllegalArgumentException
	 *             for invalid keyCode argument.
	 * @return : {@link EnhancedKeyConfig} object if getConfig success otherwise
	 *         returns null object in case of failure
	 */
	public abstract EnhancedKeyConfig getDefaultClientKeyConfig(int keyCode)
			throws IllegalArgumentException;

     /**
      * Method to get the list of supported SATCR devices Id. The device Id value
      * will be any of {@link com.nds.epg.system.transportstream.LNBMode}
      *
      * @return Array of the SATCR devices Id which are all supported. This
      *         method will return null if no SATCR device is supported.
      */
     public abstract int[] getSupportedSATCRDevicesId();

     /**
      * Method to get whether SuperLNB or Channel Stacking LNB is enabled or not.
      *
      * @return value of CLIENT_ENABLE_CHANNEL_STACKING_LNBF_SUPPORT macro defined in client.h
      *         false if it is not defined in client.h.
      */
	 public abstract boolean isChannelStackingLNBFSupportEnabled();

	/**
	 * Method to get the type of terrestrial scanning supported by engine. The
	 * information is retrieved from the client macro
	 * CLIENT_TERRESTRIAL_SCAN_PREFERENCE Use Case: This will be used by
	 * applicaion to show the progress bar during service scan in the projects
	 * which supports both DVB-T and DVB-T2 service scanning
	 *
	 * @return : TERRESTRIAL_SCAN_PREFERRENCE_DVB_T
	 *         TERRESTRIAL_SCAN_PREFERRENCE_DVB_T2
	 *         TERRESTRIAL_SCAN_PREFERRENCE_DVB_T_T2
	 *         TERRESTRIAL_SCAN_PREFERRENCE_DVB_T2_T
	 */

	public abstract int getClientTerrestrialScanPreference();

	/**
	 * Get the client configured maximum size for {@link WishList}.
	 *
	 * Note: This function will only return the client configured maximum size
	 * for {@link WishList}. Zero will be returned if value is not configured.
	 *
	 * @return client allowed max Wish List size.
	 *
	 */
	public abstract int getClientMaxWishListSize();

	/**
	 * Method to get the personal bit information for the specified feature. The
	 * information is retrieved from the client macro
	 * CLIENT_PERSONAL_BIT_POSITION_VS_FEATURE <br>
	 * Use Case: This will be used by application to know whether a particular
	 * feature is enabled in the smart card personal bit region or not.
	 *
	 * @param featureId
	 *            The following features are currently supported <br>
	 *            {@link ClientProfile#FEATURE_ID_COMPANION_DEVICE} <br>
	 *            {@link ClientProfile#FEATURE_ID_MRDVR} <br>
	 *            {@link ClientProfile#FEATURE_ID_REMOTE_UI} <br>
	 *
	 * @return : {@link PersonalBitInfo} object if success, null object in
	 *         case of failure.
	 */
	public abstract PersonalBitInfo getClientPersonalBitInfoByFeature(
			int featureId) throws IllegalArgumentException;

	 /**
	 * Method to get the client specific value from the client define
	 * CLIENT_ONS_PCN_ORDERING_RANGE based on delivery type. This method can be
	 * used when project supports FTA from multiple front end and Application is
	 * interest in max stored other network services count separately i.e. based
	 * on the delivery type. The client macro gives the range of pcn based on
	 * the delivery type and the max stored ONS is calculated by the operation
	 * (end_pcn - start_pcn) + 1. NOTE:- If Application is interested to get max
	 * stored other network services count for hybrid service (for all front
	 * ends) then they need to use {@link # getClientMaxNumOtherNetworkServices}
	 *
	 * @param int - deliveryType- Delivery type can be any value of
	 *        {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_SATELLITE},
	 *        {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_IP},
	 *        {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_CABLE},
	 *        {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_TERRESTRIAL},
	 *        {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_TERRESTRIAL_2}
	 *
	 * @return client allowed max stored other network services count.
	 *
	 */
	public abstract int getClientMaxNumStoredOtherNetworkServices(
			int deliveryType);

	/**
	 * Method to get front end types. <br>
	 * Note: This method reads value from Client Configuration. <br>
	 *
	 * @param NONE
	 *
	 * @return front end types.
	 *         {@link com.nds.epg.system.transportstream.FrontEndType} <br>
	 *         NOTE : if client macro - CLIENT_FRONTEND_TUNER_CONFIGURATION is
	 *         not defined than this API will return null. So its mandatory to
	 *         define the client macro to use this client profile API
	 */
	public abstract int[] getFrontEndTypes();

    /**
     * Method to get default display time format defined for the project. The
     * supported time format are 12Hr and 24 Hr.
     *
     * @return time format.
     *         {@link FrontPanelDisplayControl#HOUR_12} or
     *         {@link FrontPanelDisplayControl#HOUR_24}
     */
    public abstract int getDisplayTimeFormat();

	/**
	 * Method to get the client specific value for maximum BISS word length from
	 * define EPGE_NV_MAX_BISS_WORD_LENGTH. If this is not define for the
	 * project then by default value 6 will be returned to caller.
	 *
	 * @return maxBissWordLength;
	 *
	 */
	public abstract int getClientMaxBISSWordLength();

	/**
	 * Method to get the client specific value for maximum BISS word entries
	 * editable by user. If  max entries is not
	 * defined for the project then by default, 0 will be returned to caller.
	 *
	 * @return maxUserEditableBISSEntries;
	 *
	 */
	public abstract int getClientMaxUserEditableBISSEntries();

	/**
	 * Method is used to get the client defined Home or Other network
	 * config list.
	 *
	 * @param network_type
	 *            - {@link NetworkConfig#NETWORK_SEARCH_HOME} or
	 *            {@link NetworkConfig#NETWORK_SEARCH_OTHER} <br>
	 *            If both the list are need, Application to mask the params.
	 *
	 * @return NetworkConfig[] - Array of Home or Other network config
	 *         list.
	 *
	 * @throws IllegalArgumentException
	 *             - if the input parameter is invalid
	 */
	public abstract NetworkConfig[] getClientNetworkConfig(
			int networkType) throws IllegalArgumentException;

	/**
	 * Method to get the client specific value for maximum number of SATCR
	 * device support.
	 *
	 * @return maxSATCRDevices;
	 *
	 */
	public abstract int getClientMaxNumSATCRDevices();

	/**
	 * Method to get the default Restart Latency value. <br>
	 * Indicates the latency between Broadcast Event Start time and Restart
	 * Event playback of the Present/Current event.
	 *
	 * @return restartLatency default value in Seconds
	 *
	 */
	public abstract int getClientDefaultRestartLatency();

	/**
	 * Method to get the client specific value for bouquet offset for hybrid
	 * mode. Client macro used for the same CLIENT_BOUQUET_OFFSET_FOR_HYBRID
	 *
	 * @return offset;
	 *
	 */
	public abstract int getClientBouquetOffsetForHybrid();

	/**
	 * Method to Get default front end based on source connection type passed by
	 * Application.
	 *
	 * @param sourceConnType
	 *            represents the source connection type for which primary front
	 *            end is queried. Possible values can be as below
	 *            <p>
	 *            1) SI collection
	 *            {@link com.nds.epg.system.SystemManager#SOURCE_CONNECTION_TYPE_SI}
	 *            </p>
	 *            <p>
	 *            2) Video Source connection
	 *            {@link com.nds.epg.system.SystemManager#SOURCE_CONNECTION_TYPE_HYBRID_SERVICE}
	 *            </p>
	 *
	 * @return front end type.
	 *         {@link com.nds.epg.system.transportstream.FrontEndType}
	 *
	 * @throws IllegalArgumentException
	 *             Source connection type is not in range
	 */
	public abstract int getClientDefaultFrontEndType(int sourceConnType);
	
	/**
	 * Method to get the client specific value from the client define
	 * CLIENT_BOOTUP_OSD_RESOLUTION. If this client macro is not defined, then the
	 * default value will be DR_PASS_THROUGH.
	 *
	 * @return resolution;
	 *
	 */
	public abstract int getBootUpOSDResolution();
	
	/**
	 * Method to get the CNR(Carrier to Noise Ratio) information 
	 * defined for the target. The information is retrieved from 
	 * the client macro CLIENT_CNR_INFO <br>
	 * 
	 * Description: CNR is measured in dB and defined as  
	 * 10 log base 10  (C/N), Where 'C' is the carrier power and 
	 * 'N' is the noise power. 
	 * CNR is one of the properties of “Tuner” device. <br>
	 * 
	 * Use Case: This will be used by application to know about the 
	 * Carrier Noise ratio values defined by the specific client.
	 * 
	 * Client Macro called will be: 
	 * CLIENT_GetCnrInfo(_in_out_ FEATURE_CNR_INFO *cnr_info)
	 *
	 * @return : {@link CNRInfo} object if success, null object in
	 *         case of failure.
	 */
	public abstract CNRInfo getClientCNRInfo();

}
