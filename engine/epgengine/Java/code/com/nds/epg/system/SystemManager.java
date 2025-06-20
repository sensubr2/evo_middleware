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
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  SystemManager.java                   				*
 *  Author              :  Raghu G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Allows user to enquire info related to the STB       *
 *  					   operating modes.                                 	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.13  $$Author:   adityaa  $$Date:   Jun 05 2007 16:14:34  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

import java.net.URL;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.STBException;
import com.nds.core.ShowFailedException;
//[FEATURE_BLUETOOTH_START]//
import com.nds.core.bluetooth.BluetoothAdapterPersistence;
//[FEATURE_BLUETOOTH_END]//
import com.nds.core.epg.system.SystemManagerImpl;
import com.nds.core.event.CoreKeyEvent;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.hd.HDCPEventListener;
import com.nds.epg.system.hd.HDControl;
import com.nds.epg.system.hd.HDPortEventListener;
import com.nds.epg.system.hd.OutputResolutionEventListener;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.pmm.PassiveStandbyControl;
import com.nds.epg.system.PassiveStandbyStateListener;

/**
 * The <code>SystemManager</code> is a Singleton class that is the central
 * point for controlling the Audio, Video , Modem , rergional and video guard
 * Settings. It provides with an interface to get and set the Objects from/to
 * the persistent store.
 *
 */
public abstract class SystemManager {

	/**
	 * STB Operating mode returned from getSTBOperatingMode() , when all driver
	 * modules of the STB operate normally.
	 */
	public static final int OPERATING_MODE_NORMAL = 0;

	/**
	 * STB Operating mode returned from getSTBOperatingMode() , when the audio
	 * and video outputs are disabled and all other modules operate normally.
	 */
	public static final int OPERATING_MODE_STANDBY = 1;

	/**
	 * STB Operating mode returned from getSTBOperatingMode() , when all
	 * circuits are powered down except processor, timer and remote control
	 * inputs.
	 */
	public static final int OPERATING_MODE_SHUTDOWN = 2;

	/**
	 * STB Operating mode returned from getSTBOperatingMode() , when all
	 * circuits are powered down except processor, RAM, timer and remote control
	 * inputs.
	 */
	public static final int OPERATING_MODE_PASSIVE_STANDBY = 3;

	/**
	* initiates the manual software image download operation
	*/
	public static final int  PRIMARY_DOWNLOAD_TYPE = 0;

	/**
	* initiates the bootloader image download operation
	*/
	public static final int  SECONDARY_DOWNLOAD_TYPE = 1;

	/* UserMonitoring operating modes are as given below*/

	/**
	* In this operating mode, User Monitoring feature is disabled
	*/
	public static final int USER_MONITORING_MODE_DISABLED = 0;

	/**
	* Initial operating mode of the User Monitoring feature
	*/
	public static final int USER_MONITORING_MODE_INIT = 1;

	/**
	 * In this operating mode,Audio&Video componenets of all nds scrambled
	 * service are disabled
	*/
	public static final int USER_MONITORING_MODE_ACCESS_DENIED = 2;

	/**
	 * In this operating mode,Audio&Video componenets of all nds scrambled
	 * service are enabled
	*/
	public static final int USER_MONITORING_MODE_ACCESS_ALLOWED = 3;

	/* Reset Masks are as given below */

	/**
	 * Resets the settings, which includes Audio control, video control, display
	 * control, disk control and xtv control setting values, by loading the
	 * default values. Used as a parameter to the method resetSettings
	 */
	public static final int RESET_SETTINGS = 0x01;

	/**
	 * Resets the persistent store settings that holds the tuning parameters
	 */
	public static final int RESET_TUNING_PARAMS = 0x02;

	/**
	 * Resets the persistent store settings that holds the LNB Config parameters
	 */
	public static final int LNB_CONFIG_PARAMS = 0x04;

	/**
	 * Clears the list of favourite services.
	 */
	public static final int RESET_FAVOURITE_SERVICES = 0x08;

	/**
	 * Clears the list of blocked services
	 */
	public static final int RESET_BLOCKED_SERVICES = 0x10;

	/**
	 * Clears the scart settings and reset with default
	 */
	public static final int SCART_SETTINGS = 0x40;

	/**
	 * Clears the Modem Settings and reset with default
	 */
	public static final int MODEM_SETTINGS = 0x0200;

    /**
     * Clears the Audio Control settings and reset with default
     */
    public static final int RESET_AUDIO_CONTROL = 0x0400;

	/**
     * Clears the LNB related ext. settings and reset with default
     */
    public static final int RESET_LNB_CONFIGEX = 0x4000;

	/**
	 * Clears the caller ID settings and reset with default
	 */
	    public static final int CALLER_ID_SETTINGS = 0x40000;

	/**
	 * Resets the NVRAM. Note: This changes will take effect upon the box
	 * restart.
	 */
	public static final int RESET_ALL_SETTINGS = 0x7FFFFFFF;

    /**
    * Teletext magazine started.
    */
    public static final int TTEXT_MAGAZINE_STARTED = 0;

    /**
    * Teletext magazine stopped.
    */
    public static final int TTEXT_MAGAZINE_STOPPED = 1;

	/**
	 * Normal 2D TV Output Rendering mode.
	 */
	public static final int OUTPUT_RENDERING_MODE_NORMAL_2D_TV = 0;

	/**
	 * 3D TV Output Rendering Mode.
	 */
	public static final int OUTPUT_RENDERING_MODE_3D_TV = 1;

	/**
    * System configuration type for setting CDN URL suffix. This URL will be
    * suffixed for every get requests to the content network related to
    * progressive download. The data to be set is project specific. <br>
    * The data can be set with the method {@link #setSytemConfig(int, Object)}
    * with data as {@link String} object.
    * <p>
    * Ex1: The URL suffix can be card Id where query string can be formed like
    * "?cardid=1234". <br>
    * Ex2: The URL suffix can be combination of card & subscriber id like
    * "?cardid=1234;subscriberid=2345". <br>
    * </P>
    * Note: This configuration should be set on the initialization.
    */
    public static final int SYTEM_CONFIG_TYPE_CDN_URL_SUFFIX = 0;

	/**
	 * Constant to get front end configuration stored in NVRAM.
	 */
	public static final int FRONTEND_CONFIG_TYPE_STORED = 1;

	/**
	 * Constant to get front end configuration updated with Middleware.
	 */
	public static final int FRONTEND_CONFIG_TYPE_UPDATED = 2;

	/**
	 * Constant to know the time type UTC time.
	 */
	public static final int UTC_TIME = 0x01;

	/**
	 * Constant to know the time type is local time.
	 */
	public static final int LOCAL_TIME = 0x02;

	/**
	 * Constant tells the server type is application server which is used in
	 * {@link #setServerUrl(int, String)} and {@link #getServerUrl(int)}for
	 * storing/retrieving the URL to/from the persistent storage for the
	 * respective server type.
	 */
	public static final int SERVER_TYPE_APPLICATION_SERVER = 0;

	/**
	 * Normal Subscription Box where User has to subscribe himself
	 * to watch both Home Network and third party FTA services.
	 */
	public static final int BOX_PURCHASE_MODE_RENTAL = 0;

	/**
	 * User can watch Third Party FTA services indefinitely but he has to
	 * subscribe to watch Home Network services.
	 */
	public static final int BOX_PURCHASE_MODE_PURCHASE = 1;

	/**
	 * User can ONLY watch third party FTA services with this box. There is no
	 * subscription concept with these boxes. Broadcaster will have no control
	 * over the box.
	 */
	public static final int BOX_PURCHASE_MODE_THIRD_PARTY_PURCHASE = 2;

	/**
	 * Source connection type to be used for Hybrid service
	 */
	public static final int SOURCE_CONNECTION_TYPE_HYBRID_SERVICE = 0;

	/**
	 * Source connection type to be used for SI collection
	 */
	public static final int SOURCE_CONNECTION_TYPE_SI = 1;

	/**
	*EPG transparency level  None
	*/
	public static final int EPG_TRANSPARENCY_LEVEL_NONE = 0;

	/**
	*EPG transparency level  Low
	*/
	public static final int EPG_TRANSPARENCY_LEVEL_LOW = 1;

	/**
	*EPG transparency level Medium
	*/
	public static final int EPG_TRANSPARENCY_LEVEL_MEDIUM = 2;

	/**
	*EPG transparency level  High
	*/
	public static final int EPG_TRANSPARENCY_LEVEL_HIGH = 3;

	/**
	 * Periodic Reboot control status, when user presses any key to dismiss the
	 * reboot.
	 */
	public static final int PERIODIC_REBOOT_CONTROL_STATUS_MANUAL_SNOOZE = 0;

	/**
	 * Periodic Reboot control status, when EPG is in non-presentable state. <br>
	 * This happens when Text OSD is already displayed which is priority.
	 */
	public static final int PERIODIC_REBOOT_CONTROL_STATUS_AUTO_SNOOZE = 1;

	/**
	 * Periodic Reboot control status, when user does not respond <br>
	 * This will enable the reboot to happen.
	 */
	public static final int PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT = 2;

	/**
	 * Periodic Reboot control status on user confirmation for reboot<br>
	 */
	public static final int PERIODIC_REBOOT_CONTROL_STATUS_CONFIRMED = 3;

	/**
	 * Instance of SystemManagerImpl class
	 */
	private static SystemManager _instance = null;

	/**
	 * This method creates an instance of the System Manager and executes any
	 * internal initialisation.
	 *
	 * @return An Instance of the System Manager - subsequent calls to this
	 *         method will return the same instance
	 */
	public static SystemManager getInstance() {
		if (_instance == null) {
			_instance = new SystemManagerImpl();
		}
		return _instance;
	}

	/**
	 *
	 * Get reference to an object of the implementation class of
	 * <code>AudioControl</code>
	 *
	 * @deprecated please use new method {@link #getAudioControl(byte)}
	 *             <li>Note: Use getAudioControl() with param AUDIODEVICE_SPDIF
	 *             </li>
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract AudioControl getAudioControl()
			throws PersistentStoreException;

	/**
	 *
	 * Get reference to an object of the implementation class of
	 * <code>AudioControl</code>
	 *
	 * @return An implementation of the interface
	 * @param byte
	 *            audioDeviceType(AUDIODEVICE_SPDIF/AUDIODEVICE_HDMI)
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract AudioControl getAudioControl(byte audioDeviceType)
			throws PersistentStoreException,InvalidParameterException;

	/**
	 *
	 * Saves the changes made to <code>AudioControl</code> on the Persistent
	 * storage
	 *
	 * @param AudioControl
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public abstract void setAudioControl(AudioControl audioControl)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * This Method shall be called by application to enable/disable audio sync.
	 *
	 * @param enable -
	 *            The enable could be as true or false True - enables audio sync
	 *            False - disables audio sync
	 *            <p>
	 * @throws ControlException
	 *             if an error occurred in enabling/disabling audio sync
	 */
	 public abstract void enableAudioSync(boolean enable) throws ControlException;

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>DisplayControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract DisplayControl getDisplayControl()
			throws PersistentStoreException;

	/**
	 * Saves the changes made to <code>OSDControl</code> on the Persistent
	 * storage
	 *
	 * @param DisplayControl
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public abstract void setDisplayControl(DisplayControl osdControl)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>VideoControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract VideoControl getVideoControl()
			throws PersistentStoreException;

	/**
	 * Saves the changes made to <code>VideoControl</code> on the Persistent
	 * storage
	 *
	 * @param VideoControl
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 *             InvalidParameter Exception If an invalid parameter is passed
	 */
	public abstract void setVideoControl(VideoControl videoControl)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>LocaleControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract LocaleControl getLocaleControl()
			throws PersistentStoreException;

	/**
	 * Saves the changes made to <code>LocaleControl</code> on the Persistent
	 * storage
	 *
	 * @param LocaleControl
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public abstract void setLocaleControl(LocaleControl localeControl)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>VideoGuardControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract VideoGuardControl getVideoGuardControl()
			throws PersistentStoreException;

	/**
	 * Saves the changes made to <code>VideoGuardControl</code> on the
	 * Persistent storage
	 *
	 * @param VideoGuradControl
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public abstract void setVideoGuardControl(
			VideoGuardControl videoGuardControl)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>ModemControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract ModemControl getModemControl()
			throws PersistentStoreException;

	/**
	 * Saves the changes made to <code>ModemControl</code> on the Persistent
	 * storage
	 *
	 * @param ModemControl
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public abstract void setModemControl(ModemControl modemControl)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>XTVControl</code> interface to get/set the XTV related settings
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract PVRControl getXTVControl() throws PersistentStoreException;

	/**
	 * Saves the XTV setting changes made by <code>XTVControl</code> on the
	 * Persistent storage
	 *
	 * @param PVRControl
	 *            Mode
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public abstract void setXTVControl(PVRControl xtvControl)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>XTVDiskControl</code> interface to get/set the XTV related
	 * settings
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract DiskControl getXTVDiskControl()
			throws PersistentStoreException;

	/**
	 * Saves the XTV Disk control operations made by <code>XTVDiskControl</code>
	 * on the Persistent storage
	 *
	 * @param DiskControl
	 *            Mode
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public abstract void setXTVDiskControl(DiskControl xtvDiskControl)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * get object Playbackcontrol which holds information about jump duration,
	 * and trick play banner timeout settings.
	 *
	 * @return it returns PlaybackControl object.
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract PlaybackControl getPlaybackControl()
			throws PersistentStoreException;

	/**
	 * Saves the Playback Control operations made by
	 * <code>PlaybackControl</code> on the Persistent storage
	 *
	 * @param playbackControl
	 *            object through which the PlaybackControl settings can be
	 *            stored
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 * @throws IllegalArgumentException
	 *             If the playbackControl is NULL.
	 */
	public abstract void setPlaybackControl(PlaybackControl playbackControl)
			throws PersistentStoreException;

	/**
	 * Gets an instance of the ScarControl Object that holds the screen format
	 * and the video format for the SCART connector. There is no commit required
	 * for Scartcontrol settings.
	 *
	 * @deprecated please use new method {@link #getScartControl(int)}
	 *
	 * @return A new instance of the ScartControl Object.
	 */
	public abstract ScartControl getScartControl();

	/**
	 * Gets an instance of the ScarControl Object that holds the screen format
	 * and the video format for the SCART connector.
	 * commit required for Scartcontrol settings.
	 *
	 * @param commitMode
	 *            COMMIT_MODE_IMMEDIATE, COMMIT_MODE_DEFERRED
	 *
	 * @return A new instance of the ScartControl Object.
	 */
	public abstract ScartControl getScartControl(int commitMode)
							throws STBException,PersistentStoreException;

	/**
	 * Gets the HDControl information from the persistent store, mainly the
	 * information related to screen offsets.
	 *
	 * @return HDControl object through which the screen offsets and port
	 * information can be retrieved.
	 * @throws PersistentStoreException
	 *             if unable to get this info from the persistent store
	 */
	public abstract HDControl getHDControl() throws PersistentStoreException;

	/**
	 * Sets the HDControl information to the persistent store, mainly the
	 * information related to screen offsets.
	 *
	 * @param HDControl
	 *            object through which the screen offsets can be stored
	 * @throws PersistentStoreException
	 *             if unable to set this info to the persistent store
	 */
	public abstract void setHDControl(HDControl hdControl)
			throws PersistentStoreException;

	/**
	 * Gets an instance of the RemoteTVControl Object that holds the status of
	 * Remote TV. There is no commit required for RemoteTVControl settings.
	 *
	 * @return A new instance of the RemoteTVControl Object.
	 *
	 */
	public abstract RemoteTVControl getRemoteTVControl();

	/**
	 * Gets a reference to an IPConfigControl Object, that can be used to
	 * Configure IP for the box.
	 *
	 * <p>
	 * <code>IPConfigControl</code> is used to configure or get the IP related
	 * parameters like IP source, IP Address, Subnet Mask, Default Gateway,
	 * Primary and Secondary DNS Servers.
	 *
	 * @return IPConfigControl Object
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract IPConfigControl getIPConfigControl()
			throws PersistentStoreException;
	
	
	/**
	 * Gets a reference to an IPConfigControl Object, that can be used to
	 * Configure IP for the box.
	 * 
	 * <p>
	 * <code>IPConfigControl</code> is used to configure or get the IP related
	 * parameters like IP source, IP Address, Subnet Mask, Default Gateway,
	 * Primary and Secondary DNS Servers.
	 * 
	 * @param devType
	 *            should be either of
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_ETHERNET} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_MOCA} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_BRIDGE}
	 * 
	 * @return An implementation of the interface depending on the device Type
	 * 
	 * @return IPConfigControl Object
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract IPConfigControl getIPConfigControl(byte devType)
			throws PersistentStoreException;


	/**
	 * Saves the changes made to <code>IPConfigControl</code> on the
	 * Persistent storage
	 * <p>
	 * <code>IPConfigControl</code> is used to configure or get the IP related
	 * parameters like IP source, IP Address, Subnet Mask, Default Gateway,
	 * Primary and Secondary DNS Servers.
	 *
	 * @param IPConfigControl
	 *            Object
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 * @throws InvalidParameterException
	 *             if ipConfigControl is invalid
	 *
	 */
	public abstract void setIPConfigControl(IPConfigControl ipConfigControl)
			throws PersistentStoreException, InvalidParameterException;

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
	public abstract ReturnPathConfiguration getReturnPathConfiguration()
			throws PersistentStoreException;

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
	public abstract void setReturnPathConfiguration(
			ReturnPathConfiguration returnPathConfiguration)
			throws PersistentStoreException, IllegalArgumentException;
	/**
	 * Enquires about the current operating mode of the STB
	 *
	 * @return OPERATING_MODE_NORMAL, OPERATING_MODE_STANDBY,
	 *         OPERATING_MODE_SHUTDOWN or -1 on ERROR
	 */
	public abstract int getSTBOperatingMode() throws PersistentStoreException;

	/**
	 * Sets the current operating mode of the STB to the given mode
	 *
	 * @param operatingMode
	 *            OPERATING_MODE_NORMAL, OPERATING_MODE_STANDBY,
	 *            OPERATING_MODE_SHUTDOWN
	 * @return @param
	 *         operatingMode
	 * @throws InvalidParameterException
	 * @throws PersistentStoreException
	 */
	public abstract void setSTBOperatingMode(int operatingMode)
			throws InvalidParameterException, PersistentStoreException;

	/**
	 * Method to Query the current ServiceListMode
	 *
	 * @return ServiceListMode :[Ex: Fav/Non-Fav mode in KBW ,
	 *         TV/RADIO/TV-Fav/Radio-Fav in TC]
	 * @throws PersistentStoreException
	 *             : if unable to get this info from the persistent store.
	 */
	public abstract byte getServiceListMode() throws PersistentStoreException;

	/**
	 * Method to set the ServiceListMode
	 *
	 * @param servicelistMode
	 *			  [Ex: Fav/Non-Fav mode in KBW , TV/RADIO/TV-Fav/Radio-Fav in TC]
	 *
	 * @throws IllegalArgumentException
	 * @throws PersistentStoreException. IllegalArgumentException
	 *			   : If Invalid serviceListMode is passed. PersistentStoreException
	 *			   : If unable to set this info to persistent store.
	 */
	public abstract void setServiceListMode(byte serviceListMode)
			throws IllegalArgumentException, PersistentStoreException;

	/**
	*Method to get the reason of the STB boot up. With shutdown mode
	*support, application can know  the reason for the STB boot up.
	*
	*@return	STARTUP_CAUSE_POWER_ON,STARTUP_CAUSE_IR_KEY,
	*		STARTUP_CAUSE_FP_KEY,STARTUP_CAUSE_ALARM.
	*/
	public abstract byte getSTBStartUpCause();

	/**
	 * This method can be used whether a transition from EPG to interactive has
	 * occured atleast once or not. This method can be used to know if
	 * application has comeup because of the STB startup or because of
	 * transition from interactive.
	 *
	 * @return true if any transition has occured after the startup.
	 */
	public abstract boolean hasITVTransitionOccured();

	/**
	* Restarts the Set Top Box
	*/
	public abstract void resetSTB();

	/**
	 * Method to know whether it is a new version of NVRAM e.g. the first boot
	 * up or bootup after NVRAM reset. NOTE: This method will return true only
	 * if the application has called the setupDone method, to inform the box
	 * that the setup on a fresh box is complete.
	 *
	 * @return false if it is a new version of NVRAM and requires setup
	 */
	public abstract boolean isSetupDone();

	/**
	 * This method must be called by the application, once the setup for the
	 * fresh box is done.
	 *
	 * @throws PersistentStoreException
	 *             if an error occured
	 */
	public abstract void setupDone() throws PersistentStoreException;

	/**
	 * This Method must be called by application to update NVRAM setup done .
	 *
	 * NOTE: This method needs to be invoked after NVRAM reset will be done by
	 * Application through
	 * PersistentStoreManager.getInstance().resetSettings(int[] ) with an array
	 *  of NvramItemType depends on the requirement.
	 * <p>
	 *
	 * @param updateSetup -
	 *            The updateSetup could be as true or false True - updates the
	 *            nvram setup status as done False - updates the nvram setup
	 *            status a s not done
	 *            <p>
	 * @throws PersistentStoreException
	 *             if an error occured
	 */

	public abstract void setupDone(boolean updateSetup)
			throws PersistentStoreException;

	/**
	 * @deprecated please use new method
	 *             {@link com.nds.epg.system.persistentstore#resetSettings(int[] nvramItemArray )}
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
	public abstract void resetSettings(int settingsMask)
			throws PersistentStoreException, InvalidParameterException;

	/** ************************ ITV Transition ************************* */

	/**
	 * This is the registration API for ITV transition. Through this API
	 * application can register the transition listener and get the notification
	 * whenever application tunes to a interactive service.
	 *
	 * @param listener
	 *            The listener to add to the list
	 */
	public abstract void registerITVListener(AppTransitionListener listener);

	/**
	 * Removes a application interest in the itv transition
	 *
	 * @param listener
	 *            The listener to remove from the list
	 */
	public abstract void deregisterITVListener(AppTransitionListener listener);

   /**
    * @deprecated
    * Engine no longer expect any confirmation to launch an interactive
    * application as the request launchItvApp() is processed synchronously.<br>
	*
	* This is the registration method for ITV application launch confirmation.
	* Through this method application can register for confirmation listener,
	* using which engine will give notification before application shutdown is
	* started. Since the launching process of ITV is made asynchronous, this
	* confirmation listener gives application to control the launching
	* synchronously. If the application has not registered for this listener,
	* the launch procedure will will same as existing.
	*
	* @param listener
	*            The listener to add to the list
	*/
   public abstract void registerAppLaunchConfirmationListener(
				 AppLaunchConfirmationListener listener);

   /**
    * @deprecated
    * Engine no longer expect any confirmation to launch an interactive
    * application as the request launchItvApp() is processed synchronously.<br>
	* Removes a application interest in the itv launch confirmation listener
	*
	* @param listener
	*                   The listener to remove from the list
	*/
   public abstract void deregisterAppLaunchConfirmationListener(
				 AppLaunchConfirmationListener listener);

        /**
	 * Method to launch ItvApp with a given URL. Can be used to launch Resident
	 * Applications by pasing its URL. VM will be shut down with successful
	 * launch of Interactive Application.
         *
	 * NOTE: In future releases, this method would be modified to throw
	 * InvalidParameterException when null URL is passed.
         *
         * @param url
         *            --- Interactive application's url.
         * @return int - Launch status
         * @throws ShowFailedException with exception id {@link com.nds.core.ShowFailedException#ADVANCED_HTMLENGINE_DISABLED}
         *              on attempting to launch an html application when only advanced engine is configured for the project
         *              but the advanced engine is not enabled for the user.
         */
        public abstract int launchItvApp(URL url)
				throws ShowFailedException;

	/**
	 * Method to launch ItvApp with a given URL and specified Engine type. Can
	 * be used to launch Resident Applications by passing its URL. VM will be
	 * shut down with successful launch of Interactive Application.
	 *
	 * @param url
	 *            --- Interactive application's url.
	 *@param engineType
	 *            determines iTV engine selection, if multiple Engine are
	 *            available for same application. <br>
	 *            Engine Types are {@link com.nds.core.CoreApp#LEGACY_ENGINE} or
	 *            {@link com.nds.core.CoreApp#ADVANCED_ENGINE}.<br>
	 *            Application developer should first check project configuration
	 *            before trying to use
	 *            {@link com.nds.core.CoreApp#ADVANCED_ENGINE}.
	 * @throws ShowFailedException
	 *             if the selected iTV Engine type is not supported
	 *             for the project
 	 * @throws ShowFailedException with exception id {@link com.nds.core.ShowFailedException#ADVANCED_HTMLENGINE_DISABLED}
 	 *              if iTV engine selected for launching application is {@link com.nds.core.CoreApp#ADVANCED_ENGINE},
 	 *              but the advanced engine is not enabled for the user.
	 * @throws IllegalArgumentException
	 *             if the application URL was invalid or if wrong Engine Type is
	 *             passed
	 */
	public abstract void launchItvApp(URL url, int engineType)
			throws ShowFailedException, IllegalArgumentException;

       /**
	 * Method to launch Interactive application from the currently tuned
	 * service. Method that signals Engine that it's 'OK' to start a pending ITV
	 * Application on the current Service. It must not be called if there are,
	 * for example, persistent OSDs, or any conditions that generally prohibit
	 * iTV starting, as detailed in the ITV starting rules. Interctive
	 * application would be lauched with a URL cached in Engine. VM will be shut
	 * down with successful launch of Interactive Application.
         *
         * @return int - Launch status
         */
       public abstract int launchITVAppForCurrentService();

	/**
	 * Get the KEY EVENT that caused ITV to exit (the last ITV exit). These
	 * events can be mapped to key values that are defined in CoreEventCodes
	 * interface. The key can be used by application to take appropriate action.
	 * If the key code of the event does not match with any of the desired keys,
	 * then the application should take default action.
	 *
	 * @see CoreKeyEvent.
	 * @deprecated Please use the new API
	 *             {@link com.nds.epg.system.ITVTransitionInfo#getITVExitKeyCode()}
	 */
	public abstract CoreKeyEvent getLastITVExitKeyEvent();

	/**
	 * This method returns whether the interactive application is exit by error
	 * or by user interaction.
	 */
	public abstract boolean IsITVExitByError();

	/**
	 * Get the size of the Key buffer that buffers the keys pressed during the
	 * ITV tranistion. This size is defined in client.h.
	 *
	 * @return int - buffer size
	 */
	public abstract int getITVExitKeyBufferSize();

	/**
	 * Get the key buffer of the keys pressed during itv transition. This is
	 * used by EPG to get the keys pressed during ITV transition, when the EPG
	 * is not active and act accordingly.
	 *
	 * @return Array of CoreKeyEvent.
	 */
	public abstract CoreKeyEvent[] getITVExitBufferedKeyEvents(int numKeys);

	/**
	 * This is the registration API for standby key handling. Through this API
	 * application can register the standby listener.
	 *
	 * @param enhancedStandbyListener
	 *            --- StandbyListener object.
	 */
	public abstract void registerEnhancedStandbyHandler(
			EnhancedStandbyListener standbyListener);

	/**
	 * This is the de-registration API for standby key handling. Through this
	 * API application can de-register the standby listener.
	 *
	 * @param enhancedStandbyListener
	 *            --- StandbyListener object which application have registered
	 *            with.
	 */
	public abstract void deRegisterEnhancedStandbyHandler(
			EnhancedStandbyListener standbyListener);

	/**
	 * @deprecated please use new Interface
	 *             {@link com.nds.epg.system.SystemManager#registerEnhancedStandbyHandeler}
	 *             This is the registration API for standby key handling.
	 *             Through this API application can register the standby
	 *             listener.
	 *
	 * @param standbyListener
	 *            --- StandbyListener object.
	 */
	public abstract void registerStandbyHandeler(StandbyListener standbyListener);

	/**
	 * @deprecated please use new Interface
	 *             {@link com.nds.epg.system.SystemManager#deRegisterEnhancedStandbyHandeler}
	 *             This is the de-registration API for standby key handling.
	 *             Through this API application can de-register the standby
	 *             listener.
	 *
	 * @param standbyListener
	 *            --- StandbyListener object which application have registered
	 *            with.
	 */
	public abstract void deRegisterStandbyHandeler(
			StandbyListener standbyListener);

	/**
	 * This is the registration API for data2ird handling. Through this API
	 * application can register the Data2IRD listener.
	 *
	 * @param Data2IRDListener
	 *            --- Data2IRDListener object.
	 */

	public abstract void registerData2IRDListener(Data2IRDListener listener);

	/**
	 * This is the de-registration API for Data2Ird . Through this API
	 * application can de-register the Data2IRD listener.
	 *
	 * @param Data2IRDListener
	 *            --- Data2IRDListener object which application have registered
	 *            with.
	 */
	public abstract void deRegisterData2IRDListener(Data2IRDListener listener);

	/**
	 * This is the registration API for multiple key handling. Through this API
	 * application can register the multiple key listener.
	 *
	 * @param multiKeyListener
	 *            --- MultiKeyListener object.
	 */
	public abstract void registerMultiKeyListener(
			MultiKeyListener multiKeyListener);

	/**
	 * This is the de-registration API for multiple key handling. Through this
	 * API application can de-register the multiple key listener.
	 *
	 * @param multiKeyListener
	 *            --- MultiKeyListener object.
	 */
	public abstract void deRegisterMultiKeyListener(
			MultiKeyListener multiKeyListener);

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>LedDisplayControl</code> interface to set the LED related
	 * controls.
	 *
	 * @return An implementation of the interface
	 */
	public abstract LedDisplayControl getLedDisplayControl();

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>FrontPanelDisplayControl</code> interface to set the front panel
	 * related controls.
	 *
	 * @deprecated please use new method {@link #getFrontPanelDisplayControl()}
	 *
	 * @param item_id
	 *            : to specify which data (biss/epg info bits)
	 *            {@link com.nds.epg.system.FrontPanelControlType#LED_DISPLAY_CONTROL} -
	 *            {@link com.nds.epg.system.FrontPanelControlType#VFD_DISPLAY_CONTROL} -
	 *
	 * @return An implementation of the interface
	 */
	public abstract FrontPanelDisplayControl getFrontPanelDisplayControl(
			int frontPanelType);

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>FrontPanelDisplayControl</code> interface to set the front panel
	 * related controls.
	 *
	 * @return An implementation of the interface
	 */
	public abstract FrontPanelDisplayControl getFrontPanelDisplayControl();

	/**
	 * Gets a reference to an object of the implementation of
	 * <code>FrontPanelDisplayItem</code> interface to set the front panel
	 * display item related info.
	 *
	 * @return An implementation of the interface
	 */
	public abstract FrontPanelDisplayItem getFrontPanelDisplayItem();


	/**
	 * Get the channel the user last tuned to. 'Tuned to' means that the channel
	 * was selected long enough for the banner to have been removed, so excludes
	 * channels surfed through
	 *
	 * @return channel number
	 */
	public abstract int getLastTunedChannel();

	/**
	 * Set the last channel successfully tuned to. 'Tuned to' means that the
	 * channel was selected long enough for the banner to have been removed, so
	 * excludes channels surfed through. Stores only in local cache. Manager
	 * needs to call setOSDControl to save the changes to NVRAM
	 *
	 * @param channelNum
	 * @throws InvalidParameterException
	 */
	public abstract void setLastTunedChannel(int channelNum)
			throws InvalidParameterException;

	/**
	 * Get the broadcaster network channel the user last tuned to. 'Tuned to'
	 * means that the channel was selected long enough for the banner to have
	 * been removed, so excludes channels surfed through
	 *
	 * @return channel number
	 */
	public abstract int getLastTunedBroadcasterNetworkChannel();

	/**
	 * Set the last broadcaster network channel last tuned to. "Tuned to' means
	 * that the channel was selected long enough for the banner to have been
	 * removed, so excludes channels surfed through. Stores it to NVRAM
	 *
	 * @param channelNum
	 * @throws InvalidParameterException;
	 */
	public abstract void setLastTunedBroadcasterNetworkChannel(int channelNum)
			throws InvalidParameterException;

	/**
	 * This API will add the broadcasters network ID to the list of possible
	 * network Ids. This network ID is then used in the NIT sub-table when the
	 * table completes. For every startup, application has to set the network
	 * id, because it is not going to persist. One can set multiple number of
	 * network id, depending upon availablity system will lock the signal
	 * corresponding to matched id.
	 *
	 * NOTE: 1) Only single network ID is supported. 2) For changes to reflect,
	 * the Application MUST do a TransportStreamManager.selectTransportStream
	 * after this API is called.
	 *
	 * @param networkId
	 *            broadcasters network ID
	 * @throws InvalidParameterException
	 *             if the network id is invalid
	 * @throws PersistentStoreException
	 *             If the network id was not set in the persistent store
	 */
	public abstract void setBroadcasterNetworkId(int networkId)
			throws InvalidParameterException, PersistentStoreException;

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
	public abstract int getBroadcasterNetworkId()
			throws PersistentStoreException;

	/**
	 * This is the registration API for HDMI events. Through this API
	 * application can register to get the notification whenever there is an
	 * HDMI device connected/ disconnected.
	 *
	 * @param listener
	 *            The HDMI listener object to add to the list
	 */
	public abstract void registerHDMIEventListener(HDPortEventListener listener);

	/**
	 * This is the registration API for HDCP events. Through this API
	 * application can register to get the notification whenever there is an
	 * HDCP status change.
	 *
	 * @param listener
	 *            The HDCP listener object to add to the list
	 */
	public abstract void registerHDCPEventListener(HDCPEventListener listener);

	/**
	 * This is the registration API for getting notifications related to
	 * resolution changes, i.e if the resolution was successfully changed or
	 * not.
	 *
	 * @param listener
	 *            The Ouput resolution listener object to add to the list
	 */
	public abstract void registerOutputResolutionEventListener(
			OutputResolutionEventListener listener);

	/**
	 * This is the deregistration API for HDMI events. Through this API
	 * application can deregister itself from HDMI Event Listener.
	 *
	 * @param listener
	 *            The HDMI listener object to remove from the list
	 */
	public abstract void deRegisterHDMIEventListener(
			HDPortEventListener listener);

	/**
	 * This is the deregistration API for HDCP events. Through this API
	 * application can deregister itself from  HDCP status change.
	 *
	 * @param listener
	 *            The HDCP listener object to remove from the list
	 */
	public abstract void deRegisterHDCPEventListener(HDCPEventListener listener);

	/**
	 * This is the deregistration API for resolution events.Through this API
	 * application can deregister itself from  Resolution status change.
	 *
	 * @param listener
	 *            The Ouput resolution listener object to remove from the list
	 */
	public abstract void deRegisterOutputResolutionEventListener(
			OutputResolutionEventListener listener);

	/**
	 * The IR Unit value can be select and persisit in NVRAM. If the STB is
	 * supporting more than one IR Unit protocol like XMP/NEC, they can
	 * store/select IR Unit value based on the user interaction. This API will
	 * select the corresponding IR unit and stores that selected IR Unit value
	 * in the persistent store.
	 *
	 * @param irUnit
	 *            Active IR Unit ID
	 * @throws PersistentStoreException
	 *             If the IR Unit value was not set in the persistent store
	 */
	public abstract void setActiveIRUnitProtocol(int irUnit)
			throws PersistentStoreException;

	/**
	 * This API will get the stored IR Unit value from persistent store.
	 *
	 * @throws PersistentStoreException
	 *             If the IR Unit value was not retrieved from the persistent
	 *             store.
	 */
	public abstract int getActiveIRUnitProtocol()
			throws PersistentStoreException;

	/**
	 * Gets an instance of the ITVTransitionInfo Object that holds the
	 * information which other Application wants to convey to EPG.
	 *
	 *
	 * @return A new instance of the ITVTransitionInfo Object.
	 */
	public abstract ITVTransitionInfo getITVTransition();

	/**
	 * Gets state value of the given device. As the return value is differ for
	 * various device type, the return value is declared as Object
	 *
	 * @return DeviceStatusInfo Object of DeviceStatusInfoImpl
	 *
	 * @throws InvalidParameterException
	 *             If argument value is undefined
	 */

	public abstract DeviceStatusInfo getDeviceStatus(int device_type,
			int device_id, int status_mode) throws InvalidParameterException;

	/**
	 * This is the registration API for device state handling. Through this API
	 * application can register the device state listener.
	 *
	 * @param listener
	 *            --- DeviceStatusListener object.
	 */
	public abstract void registerDeviceStatusListener(
			DeviceStatusListener listener);

	/**
	 * This is the de-registration API for device state handling. Through this
	 * API application can de-register the device state listener.
	 *
	 * @param listener
	 *            --- DeviceStatusListener object which application have
	 *            registered with.
	 */
	public abstract void deRegisterDeviceStatusListener(
			DeviceStatusListener listener);

	/**
	 * This is the registration API for Auto Standby Event. Through this API
	 * application can register the Auto Standby listener and get the
	 * notification whenever there is any change in the AutoStandby event
	 * status.
	 *
	 * @param listener
	 *            The Auto Standby listener to add to the list
	 */
	public abstract void registerAutoStandbyListener(
			AutoStandbyListener listener);

	/**
	 * Removes a application interest in the Auto standby Event notification.
	 *
	 * @param listener
	 *            The Auto Standby listener to remove from the list
	 */
	public abstract void deregisterAutoStandbyListener(
			AutoStandbyListener listener);

	/**
	 * Gets an instance of the AutoStandbyControl Object that holds controls to
	 * enable/disable Auto standby mode and configures the Auto standby
	 * settings.
	 *
	 * @return AutoStandbyControl object
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrived from the persistent
	 *             store
	 */
	public abstract AutoStandbyControl getAutoStandbyControl()
			throws PersistentStoreException;

	/**
	 * Saves the changes made to AutoStandbyControl object on the Persistent
	 * storage
	 *
	 * @param AutoStandbyControl
	 * @throws InvalidParameterException
	 *             if the parameter is invalid
	 * @throws PersistentStoreException
	 *            - if Invalid auto standby mode throws
	 *                  {@link PersistentStoreException#AUTOSTANDBY_INVALID_MODE}
	 *            - if Invalid auto standby operating period start time throws
	 *                  {@link PersistentStoreException#AUTOSTANDBY_INVALID_OPERATING_PERIOD_START_TIME}
	 *            - if Invalid auto standby operating period end time throws
	 *                  {@link PersistentStoreException#AUTOSTANDBY_INVALID_OPERATING_PERIOD_END_TIME}
	 *            - if Invalid auto standby warning period throws
	 *                  {@link PersistentStoreException#AUTOSTANDBY_INVALID_WARNING_PERIOD}
	 *            - if Invalid auto standby inactive period throws
	 *                  {@link PersistentStoreException#AUTOSTANDBY_INVALID_INACTIVE_PERIOD}
	 *            - if Auto standby operating period start and end time are same throws
	 *                  {@link PersistentStoreException#AUTOSTANDBY_EQUAL_START_END_TIME}
	 *            - if Auto standby inactivity period is greater then standby operating period throws
	 *                  {@link PersistentStoreException#AUTOSTANDBY_OPERATING_PERIOD_INACTIVITY_PERIOD_CONFLICT}
	 *            - if Auto standby warning period is greater then standby inactivity period throws
	 *                  {@link PersistentStoreException#AUTOSTANDBY_INACTIVITY_PERIOD_WARNING_PERIOD_CONFLICT}
	 *            - if the object was unable to be saved to the persistent store throws
	 *                  {@link PersistentStoreException#NVRAM_SET_FAILED}
	 */

	public abstract void setAutoStandbyControl(
			AutoStandbyControl autoStandbyControl)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Returns whether current time is in autostandby period.
	 *@return boolean
	 */
    public abstract boolean isCurrentTimeInAutoStandbyPeriod();
	
	/**
	 *
	 * makes a bleep sound with a default duration of 4 ms
	 *
	 *
	 * @throws ControlException throws if the bleep sound isn't made
	 */
	public abstract void bleep() throws ControlException;

	/**
	 *
	 * makes a bleep sound based on duration passed
	 *
	 * @param duration - Bleep duration in ms
	 *
	 * @throws ControlException throws if the bleep sound fails
	 * @throws IllegalArgumentException if the duration is less than or equal to zero
	 */
	public abstract void bleep(int duration) throws ControlException;

	/**
	 * Gets an instance of the TeletextControl Object that holds controls to
	 * enable/disable and navigate on Teletext Magazine Player.
	 *
	 * @return TeletextControl object
	 * @throws ControlException
	 *
	 */
	public abstract TeletextControl getTeletextControl()
			throws ControlException;

	/**
	 *
	 * resets the STB and updates with the new software version.
	 *
	 *
	 * @return ControlException throws whenever the initiated download operation
	 *         doesnt happen either it fails or it is an unsupported version
	 */
	 public abstract void initiateSoftwareDownload(int downloadType)
	 			throws ControlException ;

	/**
	 * Registers a RCU Low Battery Listener
	 *
	 * @param rcuBatteryStatusListener -
	 *            registers a listener to EPGE that gets notified when there is
	 *            a change in the battery status.
	 */
	public abstract void registerRCUBatteryStatusListener(
			RCUBatteryStatusListener rcuBatteryStatusListener);

	/**
	 * De-registers a RCU Low Battery Listener
	 *
	 * @param rcuBatteryStatusListener -
	 *            de-registers a battery status change listener.
	 */
	public abstract void deRegisterRCUBatteryStatusListener(
			RCUBatteryStatusListener rcuBatteryStatusListener);

	/**
	 * This is the registration API for Caller ID details notification. Through
	 * this API application can register the Caller ID details listener.
	 *
	 * @param CallerIDDetailsListener
	 *            --- callerIDDetailsListener object.
	 */
	public abstract void registerCallerIDDetailsListener(
			CallerIDDetailsListener callerIDDetailsListener);

	/**
	 * This is the de-registration API for Caller ID details notification.
	 * Through this API application can de-register the Caller ID details
	 * listener.
	 *
	 * @param CallerIDDetailsListener
	 *            --- callerIDDetailsListener object which application have
	 *            registered with.
	 */
	public abstract void deRegisterCallerIDDetailsListener(
			CallerIDDetailsListener callerIDDetailsListener);

	/**
	 * This is the registration API for modem staus change notifications.
	 * Through this API application can register the modem status listener.
	 *
	 * @param ModemLineStatusListener
	 *            --- ModemLineStatusListener object.
	 */
	public abstract void registerModemLineStatusListener(
			ModemLineStatusListener modemLineStatusListener);

	/**
	 * This is the de-registration API for modem staus change notifications.
	 * Through this API application can de-register the modem state listener.
	 *
	 * @param ModemLineStatusListener
	 *            --- ModemLineStatusListener object which application have
	 *            registered with.
	 */
	public abstract void deRegisterModemLineStatusListener(
			ModemLineStatusListener modemLineStatusListener);

	/**
	 * Gets callerID display duration value from the Persistent storage
	 *
	 * @return callerID display duration
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract int getCallerIDDisplayDuration()
			throws PersistentStoreException;

	/**
	 * Saves callerID display duration value on the Persistent storage
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 *
	 * @throws InvalidParameterException
	 *   If an invalid parameter is passed
	 */
	public abstract void setCallerIDDisplayDuration(int duration)
			throws InvalidParameterException, PersistentStoreException;

	/**
	 * This method cache the current user Audio mute status in Engine. There is
	 * one problem in TataSky interactive application, which mutes the Audio
	 * without user mute key press. So that mute audio state is retained after
	 * reloading the native JEPG application. To avoid this problem this
	 * interface provided.
	 * <p>
	 * This API should be called by JEPG before launching the interactive.
	 * </p>
	 * This API will cache the current Audio mute status in Engine, and this
	 * status will be updated whenever the user presses mute key while
	 * interactive is running. JEPG need to call restoreAudioMuteStatus() API on
	 * its initialization after ITV exit. And this API may cause unpredicted
	 * behaviour if it is called from unspecified places in JEPG
	 *
	 * @deprecated please don't use this API except TataSky PVR application
	 * @throws ControlException
	 *             If failed to store user Audio mute status
	 */
	public abstract void storeAudioMuteStatus() throws ControlException;

	/**
	 * Method to restore the user Audio mute status
	 * <p>
	 * This API should be called in initialization of JEPG on ITV exit.
	 * </p>
	 *
	 * @see also API storeAudioMuteStatus()
	 *
	 * @deprecated please don't use this API except TataSky PVR application
	 * @throws ControlException
	 *             If failed to restore user audio mute status
	 */
	public abstract void restoreAudioMuteStatus() throws ControlException;

	/**
	 * This is the registration API for changes related to software downloads.
	 * Through this, application can get notifications if there is any software
	 * download scheduled to happen.
	 *
	 * @param softwareDownloadListener
	 *            --- SoftwareDownloadListener object which application have
	 *            registered with.
	 */
	public abstract void registerSoftwareDownloadListener(
			SoftwareDownloadListener softwareDownloadListener);

	/**
	 * This is the de-registration API for changes related to software
	 * downloads.
	 *
	 * @param softwareDownloadListener
	 *            --- SoftwareDownloadListener object which application have
	 *            registered with.
	 */
	public abstract void deRegisterSoftwareDownloadListener(
			SoftwareDownloadListener softwareDownloadListener);

	/**
	* This is the Registration interface for UserMonitoringlistener.
	* <p>
	 * Through this API Application can register the UserMonitoring listener to
	 * get a notification.
	* </p>
	*
	* @param UserMonitoringListener
	* 				---UserMonitoring listener object
	*
	*/
	public abstract void registerUserMonitoringListener(
			UserMonitoringListener userMonitoringListener);

	/**
	* This is the DeRegistration interface for UserMonitoringlistener.
	* <p>
	* Through this API Application can Deregister the UserMonitoring listener.
	* </p>
	*
	* @param UserMonitoringListener
	* 				---UserMonitoring listener object
	*
	*/
	public abstract void deRegisterUserMonitoringListener(
			UserMonitoringListener userMonitoringListener);

	/**
	 * Method to set the current operating mode of the UserMonitoring.
	 *
	 * @param operatingMode
	 * 		USER_MONITORING_MODE_INIT,USER_MONITORING_MODE_DISABLED.
	 *
	 * @throws InvalidParameterException
	 *             InvalidParameterException will be thrown if operatingMode is
	 *             invalid
	 *
	 * @return  True-if successful, FALSE-otherwise.
	 */
	public abstract boolean SetUserMonitoringOperatingMode(int operatingMode)
			throws InvalidParameterException;

	/**
	 * Method to get the current operating mode of the UserMonitoring.
	 *
	 * @return USER_MONITORING_MODE_DISABLED,USER_MONITORING_MODE_ACCESS_ALLOWED
	 *      USER_MONITORING_MODE_ACCESS_DENIED
	 *
	 * @throws PersistentStoreException
	 *             if the OperatingMode was unable to be retrieved from the
	 *             persistent store
	 */
	public abstract int GetUserMonitoringOperatingMode()
			throws PersistentStoreException;

	/**
     * This is registration API for SIMonitoring.
     * <p>
     * Application receives TimerExpired notification of SI-Monitoring through this listener object
     * when STB is not monitoring SI information for specified duration.
     * <p>
     * @param listener
	 *            listener object of SI Monitoring is used to add into list
     */
	public abstract void registerSIMonitoringListener(SIMonitoringListener siMonitoringListener)
			throws FeatureNotSupportedException;

	/**
	 * This is  DeRegistration API for SIMonitoring.
     * <p>
     * Application able to deRegister SI monitoring notification by this interface
     * <p>
     * @param listener
	 *            listener object of SI Monitoring is used to remove from list
     */
	public abstract void deRegisterSIMonitoringListener(SIMonitoringListener siMonitoringListener)
			throws FeatureNotSupportedException;

	/**
	 * This method can be used to enable or disable home TS monitoring feature.
	 * <p>
	 * Application whenever needed can enable or disable home TS monitoring
	 * feature using this API. By default the feature will be enabled.
	 * Application need to register callback function using
	 * {@link com.nds.epg.system.SystemManager#registerSIMonitoringListener(SIMonitoringListener)}
	 * so as to receive notifications related to the feature. SI is not
	 * collected if user tunes to fta service,then the si monitoring timer will
	 * be stared. If the user stays for more than the prescribed duration, a
	 * notification will be sent to application. Application can decide either
	 * to switch back to home TS or continue in FTA. By disabling the feature
	 * application won't be receiving any notifications. By default the feature
	 * will be enabled. On bootup based on the card bit,if EPG tries to enable
	 * the feature exception will be thrown(which can be ignored)
	 *
	 * </p>
	 *
	 * @param enable
	 *            TRUE will enable the feature FALSE will disable the feature
	 *
	 * @throws ControlException
	 *             If tried to take same action(enabled/disabled) when feature
	 *             is already in that state.
	 *             {@link com.nds.epg.system.ControlException#SI_MONITORING_IN_SAME_STATE}
	 *
	 */
	public abstract void enableHomeTSMonitoring(boolean enable)
			throws ControlException, FeatureNotSupportedException;

	/**
	 * This function returns the software version that can be downloaded to the
	 * box.
	 *
	 * @return versionID Downloadable software version available on the air.
	 */
	public abstract String getSoftwareVersionOnAir();

	/**
	 * Enable native calls profiling support in the VM. Calling
	 * enableNativeProfiling(true) will cause all subsequent native method calls
	 * to be Profiled until enableNativeProfiling(false) is called. If profiling
	 * has been enabled then profiling information is cached and dumped to the
	 * output terminal when enableNativeProfiling(false) is called.
	 *
	 * <p>
	 * Profiling support is disabled when the VM engine starts up, therefore
	 * only an application that calls this method will be profiled.
	 * </p>
	 * The information in the profiling consists of a text line for each method
	 * called in the following format (all times in OSticks):
	 * [NativeFunctionCount :: Total time taken :: Maximum time :: Minimum time ::
	 * Native Function Name]
	 *
	 * @param enable
	 *            Turn Native profiling of subsequent native methods ON or OFF
	 *
	 * Note: Enable native profiling is under compiler switch in VM.
	 */
	public abstract void enableNativeProfiling(boolean enable);

	/**
	 * This function returns the Third Part Software Info.
	 *
	 * @return ThirdPartySoftwareInfo object that contains the current Third
	 *         Party Software Information
	 * @throws ControlException
	 *             If failed to get Third Part Software Info
	 */
	public abstract ThirdPartySoftwareInfo getThirdPartySWInfo(int tps_id)
			throws ControlException;

	/**
	 * This API is used to initiate the Third Party Software Download.
	 *
	 * @throws ControlException
	 *             If Software Download Failed
	 */
	public abstract void initiateThirdPartySWDownload(int tps_id, int device_id)
			throws ControlException;

	/**
	 * This API is used to check if Third Party Software Download is required.
	 *
	 * @return true if Third Party Software Download is required else return
	 *         false
	 */
	public abstract boolean isThirdPartySWDownloadRequired(int tps_id,
			int current_version) throws ControlException;

	/**
	 * Saves the changes made to <code>PinControl</code> on the Persistent
	 * storage
	 *
	 * @param PinControl
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store
	 */
	public abstract void setPinControlInfo(PinControl pinConfig)
			throws PersistentStoreException, InvalidParameterException ;

	/**
	 * Get reference to an object of the implementation class of
	 * <code>PinControl</code>
	 *
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract PinControl getPinControlInfo()
			throws PersistentStoreException;

    /**
	 * Get reference to an object of the implementation class of
	 * <code>SecondaryPinControl</code>
	 *
	 * @param int
	 *            secondaryPINIdentifier - Secondary pin identifier.
	 * @return An implementation of the interface
	 * @throws PersistentStoreException
	 *             If the object was unable to be retrieved from the persistent
	 *             store.
	 */
	public abstract SecondaryPinControl getSecondaryPinControl(
			int secondaryPinID) throws PersistentStoreException;

    /**
	 * This is the registration API for ttxt magazine state change handler.
	 * Through this API application can register the listener and get the notification
	 * whenever ttxt magazine state change. currently the system will notify only
	 * for ttxt magazine stopped event.
	 *
	 *
	 * @param TeletextStatusListener
	 *            Object of listener class.
	 * @return void
	 * @throws ControlException
	 */
	public abstract void registerTeletextMagazineStatusListener(
			TeletextStatusListener teletextListener);

	/**
	 * This is the deregistration API for teletext magazine state change handler.
	 * Through this API application can deregister the listener.
	 *
	 * @param TeletextStatusListener
	 *            Object of listener class.
	 * @return void
	 * @throws ControlException
	 *             If teletext magazine is not enabled.
	 */
	public abstract void deRegisterTeletextMagazineStatusListener(
			TeletextStatusListener teletextListener);
	/**
	 * This is the registration method for System State Change. Through this
	 * method Application can register the System State change listener and get
	 * the notification whenever state changes.
	 * @see com.nds.epg.system.SystemState
	 *
	 * @param listener
	 *            Object of SystemStateChangeListener.
	 *
	 * @exception IllegalArgumentException
	 *                if SystemStateChangeListener object is null.
	 */
	public abstract void registerSystemStateChangeListener(
			SystemStateChangeListener listener) throws IllegalArgumentException;

	/**
	 * This is the de-registration method for System State change listener.
	 * Through this method application can de-register the System State change
	 * listener.
	 *
	 * @param listener
	 *            Object of SystemStateChangeListener.
	 *
	 * @exception IllegalArgumentException
	 *                if SystemStateChangeListener object is null.
	 */
	public abstract void deregisterSystemStateChangeListener(
			SystemStateChangeListener listener) throws IllegalArgumentException;

	/**
	 * Method to get the current state of System.
	 *
	 * @return systemState
	 * @see com.nds.epg.system.SystemState
	 */
	public abstract int getSystemState();

	/**
	 * Method to enable the PVR mode on Boot up.<br>
	 *
	 * This method should be used only when FEATURE_XTV_TWO_STEP_INIT is defined.
	 * With feature FEATURE_XTV_TWO_STEP_INIT, XTV will initialize in two steps.
	 * First, it will boot up in the live (zapper) mode. So user can see AV quickly and
	 * XTV can initialize all the PVR functionalities in the background. But XTV needs
	 * permission from application to start the PVR initialization. This method
	 * is to give necessary permission to XTV to enter into PVR mode.
	 *
	 * This method is expected to (should) be called only once during boot up.
	 *
	 * @throws PVRException
	 *     if box fails to enable PVR mode
	 */
	public abstract void enablePVRMode() throws PVRException;
	/**
	 * Get reference to an object of the implementation class of
	 * <code>ScreenSaverSettings</code>.
	 * This would get screen saver settings stored in EPG area of NVRAM.
	 *
	 * @return An object of implementation class of the ScreenSaverSettings interface.
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store (NVRAM).
	 */
	public abstract ScreenSaverSettings getScreenSaverSettings()
								throws PersistentStoreException;

	/**
	 * Saves the changes made to <code>ScreenSaverSettings</code> on to Persistent
	 * storage (NVRAM).
	 *
	 * @param ScreenSaverSettings
	 * @throws IllegalArgumentException
	 *             if null object parameter is passed.
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved to the persistent store.
	 */
	public abstract void setScreenSaverSettings(ScreenSaverSettings screenSaverSettings)
			throws PersistentStoreException, IllegalArgumentException;

	/**
	 * To get Front End Type. <br>
	 * This API returns the currently selected front end type. </br>
	 *
	 * @deprecated please use new Interface
	 *             {@link com.nds.epg.system.SystemManager#getSelectedFrontEndTypes(int)}
	 * @param NONE
	 *
	 * @throws PersistentStoreException
	 *             Unable to read Data.
	 * @return front end type.
	 *         {@link com.nds.epg.system.transportstream.FrontEndType#SATELLITE},
	 *         {@link com.nds.epg.system.transportstream.FrontEndType#CABLE},
	 *         {@link com.nds.epg.system.transportstream.FrontEndType#IP},
	 *         {@link com.nds.epg.system.transportstream.FrontEndType#TERRESTRIAL}
	 */
	public abstract int getSelectedFrontEndType()
			throws PersistentStoreException;

	/**
	 * Method to get currently selected front end types. <br>
	 * Note: This method reads value from NVRAM Stored. <br>
	 *
	 * @deprecated please use new Interface
	 *             {@link com.nds.epg.system.SystemManager#getSelectedFrontEndTypes(int)}
	 * @param NONE
	 *
	 * @throws PersistentStoreException
	 *             Unable to read Data.
	 * @return front end type.
	 * @see com.nds.epg.system.transportstream.FrontEndType
	 */
	public abstract int[] getSelectedFrontEndTypes()
			throws PersistentStoreException;

	/**
	 * Method to get currently selected front end types. <br>
	 * Note: This method reads value from NVRAM or middleware based on
	 * configType passed by Application.<br>
	 *
	 * @param configType
	 *            {@link com.nds.epg.system.SystemManager#FRONTEND_CONFIG_TYPE_STORED}
	 *            {@link com.nds.epg.system.SystemManager#FRONTEND_CONFIG_TYPE_UPDATED}
	 * @throws PersistentStoreException
	 *             Unable to read Data.
	 *
	 * @throws IllegalArgumentException
	 *             If input parameter is Invaild.
	 * @return front end type.
	 * @see com.nds.epg.system.transportstream.FrontEndType
	 */
	public abstract int[] getSelectedFrontEndTypes(int configType)
			throws PersistentStoreException, IllegalArgumentException;

	/**
	 * Method to get currently stored Installation mode. <br>
	 * Note : This method reads value from NVRAM.
	 *
	 * @return InstallationModeType value.
	 * @throws PersistentStoreException
	 *            Unable to read Data item from NVRAM.
	 * @see com.nds.epg.system.persistentstore.InstallationModeType.
	 */
	public abstract int getInstallationMode() throws PersistentStoreException;

	/**
	 * Method to set Installation Mode Type. <br>
	 * Application should call this method to set the Installation Mode Type.
	 *
	 * @param installMode
	 *            Installation Mode type.
	 * @throws IllegalArgumentException
	 *            If Input parameter is Invalid.
	 * @throws PersistentStoreException
	 *            Unable to write Data.
	 */
	public abstract void setInstallationMode(int installMode)
			throws IllegalArgumentException, PersistentStoreException;

	/**
	 * To Select Front End Type. <br>
	 * Application should call this method to select the front end type. This
	 * will set the front end type with FDCA also. </br>
	 *
	 * @deprecated please use new Interface
	 *             {@link com.nds.epg.system.SystemManager#setSelectedFrontEndTypes(int[], boolean)}
	 * @param type
	 *            Front End type.
	 *
	 * @throws IllegalArgumentException
	 *             If input parameter is Invaild.
	 * @throws PersistentStoreException
	 *             Unable to write Data.
	 *
	 * @see com.nds.epg.system.transportstream.FrontEndType#SATELLITE
	 * @see com.nds.epg.system.transportstream.FrontEndType#CABLE
	 * @see com.nds.epg.system.transportstream.FrontEndType#IP
	 * @see com.nds.epg.system.transportstream.FrontEndType#TERRESTRIAL
	 */
	public abstract void selectFrontEndType(int type)
			throws IllegalArgumentException, PersistentStoreException;

	/**
	 * Method to set front end types (with Middleware / Middleware & NVRAM).
	 * Engine sets front end with (Middleware) or (Middleware & NVRAM) based on
	 * persist flag passed by Application.This will set the front end type with FDCA If
	 * project support the single front end at a time. <br>
	 *
	 * @param type
	 *            Front End type - array of Front End Type.
	 * @see com.nds.epg.system.transportstream.FrontEndType
	 *
	 * @param persist
	 *            true:Engine will set front end type with Middleware and then
	 *            with NVRAM. false:Engine will set front end type with
	 *            Middleware.
	 *
	 * @throws IllegalArgumentException
	 *             If input parameter is null or array size is 0.
	 * @throws PersistentStoreException
	 *             Unable to write Data.
	 */
	public abstract void setSelectedFrontEndTypes(int[] types, boolean persist)
			throws IllegalArgumentException, PersistentStoreException;

	/**
	 * Gets an instance of the PassiveStandbyControl Object. This object
	 * controls to enable/disable passive standby mode and configures the
	 * passive standby settings.
	 *
	 * @return PassiveStandbyControl object
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrived the values from the
	 *             persistent store
	 */
	public abstract PassiveStandbyControl getPassiveStandbyControl()
			throws PersistentStoreException;

	/**
	 * Saves the changes made to PassiveStandbyControl object into the
	 * persistent store.
	 *
	 * @param PassiveStandbyControl
	 *            object
	 * @throws PersistentStoreException
	 *             if the object was unable to be saved the vlaues into the
	 *             persistent store
	 * @throws IllegalArgumentException
	 *             if the parameter is invalid
	 */
	public abstract void setPassiveStandbyControl(
			PassiveStandbyControl passiveStandbyControl)
			throws PersistentStoreException, IllegalArgumentException;
	/**
	 * Method need to be called by JEPG to get Last system status as a
	 * notification.
	 *
	 * @param systemStatusMask
	 *            JEPG shall mask the system status for which notification is
	 *            required .
	 * @see com.nds.epg.system.SystemStatus
	 */
	public abstract void requestSystemStatus(int systemStatusMask);

	/**
	 * This function starts the timer after the user fails to enter the correct pin
	 * within given number of trials. The user pin entry operation is blocked for
	 * the specified time duration.
	 *
	 * @param timeInterval
	 *          time duration for which the timer expires and sends notification so that
	 *          the remaining time can be displayed to user.
	 *
	 *
	 * @throws throws IllegalArgumentException
	 */
	 public abstract void startPinEntryBlockTimer(int timeInterval)
	            throws IllegalArgumentException;

    /**
	 * PinEntryBlockStatusChangeListener listener registration function. Gives notification to registered
	 * listeners after the timer expires.
	 *
	 * @param listener
	 * 			Object of PinEntryBlockStatusChangeListener
	 *
	 * @throws throws IllegalArgumentException
	 */
	public abstract void addPinEntryBlockStatusChangeListener(PinEntryBlockStatusChangeListener listener)
	                    throws IllegalArgumentException;

	/**
	 * PinEntryBlockStatusChangeListener listener deregistration function.
	 *
	 * @param listener
	 * 			Object of PinEntryBlockStatusChangeListener
	 *
	 * @throws throws IllegalArgumentException
	 */
	public abstract void removePinEntryBlockStatusChangeListener(PinEntryBlockStatusChangeListener listener)
	                    throws IllegalArgumentException;

    /**
     * Method to set the EPG full screen OSD state with Middleware.<br>
     * By using this configuration parameter, middleware will reset the finger
     * print timer.
     *
     * @param state
     *            TRUE - to set the Full screen OSD state & FALSE - otherwise.
     *
     */
    public abstract void setFullScreenOSDState(boolean state);

	/**
	 * Get the current Output Rendering Mode
	 *
	 * @return the curent output rendering mode OUTPUT_RENDERING_MODE_NORMAL_2D_TV
	 * or OUTPUT_RENDERING_MODE_3D_TV
	 *
	 * @throws FeatureNotSupportedException
	 *          If FEATURE_STEREOSCOPIC_3D_SUPPORT is not supported
	 */
	 public abstract int getOutputRenderingMode()
	 		throws FeatureNotSupportedException;

	/**
      * Method getStartupChannelNum returns broadcaster defined startup pseudo
      * channel number stored in NVRAM.
      *
      * @return int - the startup pseudo channel num
      *
      * @throws PersistentStoreException
      *    If unable retrieve the channel number from persistentstore.
      */

    public abstract int getStartupChannelNum() throws PersistentStoreException;

	/**
	 * Set the new Output Rendering Mode
	 *
	 * @param outputRenderingMode
	 *			OUTPUT_RENDERING_MODE_NORMAL_2D_TV or OUTPUT_RENDERING_MODE_3D_TV
	 *
	 * @throws IllegalArgumentException
	 *			If Illegal Argumnet is passed
	 *@throws ControlException
	 *			If set operation failed
	 * @throws FeatureNotSupportedException
	 *          If FEATURE_STEREOSCOPIC_3D_SUPPORT is not supported
	 */
	 public abstract void setOutputRenderingMode(int outputRenderingMode)
	 			throws IllegalArgumentException, ControlException,
	 			FeatureNotSupportedException;

        /**
	 * Method to get Media Control related settings from persistent storage.
	 * For e.g; slide show delay.
	 *
	 * @return Object of {@link MediaControl}
	 *
	 * @throws throws PersistentStoreException - If fails to read from Persistent storage
	 */
	public abstract MediaControl getMediaControl()throws PersistentStoreException;

	/**
	 * Method to set Media Control related settings to the persistent storage. For e.g; slide show delay
	 *
	 * @param settings
	 * 			Object of {@link MediaControl}
	 *
	 * @throws throws PersistentStoreException,IllegalArgumentException - If storing in persistent memory
	 * fails or if the input object is invalid.
	 */
	public abstract void setMediaControl(MediaControl settings)throws
		PersistentStoreException, IllegalArgumentException;

    /**
    * Sets the system configuration data with the lower layer. This is a
    * generic API to set various system configuration data based on
    * configuration type. This api will interpret and set the data based on the
    * configType.
    *
    * @param configType
    *            configuration type. Based on this type, the data will be
    *            interpreted and set with the lower layer. <br>
    *            Currently the configuration type supported are:
    *            {@link SystemManager#SYTEM_CONFIG_TYPE_CDN_URL_SUFFIX}
    * @param data
    *            the configuration data object to be set with the lower layer.
    *
    * @throws ControlException
    *             throws {@link ControlException#SET_OPERATION_FAILED} whenever the set is failed
    *
    * @throws IllegalArgumentException
    *                      If the input parameters are not valid.
    *
    */
    public abstract void setSytemConfig(int configType, Object data)
                throws ControlException;

	/**
	 * Method to register Time Update Listener. Gives notification to registered
	 * listeners after Time arrives.
	 *
	 * @param listener
	 *            Object of TimeUpdateListener.
	 * @see com.nds.epg.system.TimeUpdateListener
	 *
	 * @throws IllegalArgumentException
	 *             : if listener is null.
	 */
	public abstract void addTimeUpdateListener(TimeUpdateListener listener)
			throws IllegalArgumentException;

	/**
	 * Method to deregister TimeUpdateListener listener.
	 *
	 * @param listener
	 *            Object of TimeUpdateListener
	 * @see com.nds.epg.system.TimeUpdateListener
	 *
	 * @throws throws IllegalArgumentException
	 */
	public abstract void removeTimeUpdateListener(TimeUpdateListener listener)
			throws IllegalArgumentException;

	/**
	 * Method to check whether time is available or not. Note:- Input param type
	 * can be LOCAL_TIME or/and UTC_TIME.
	 *
	 * @param type
	 *            {@link com.nds.epg.system.SystemManager#LOCAL_TIME},
	 *            {@link com.nds.epg.system.SystemManager#UTC_TIME}
	 *
	 * @return true if time is available else false.
	 *
	 * @throws throws IllegalArgumentException - if type is wrong.
	 */
	public abstract boolean isTimeAvailable(int type)
			throws IllegalArgumentException;

	/**
	 * This API will format the HDD partition specified by Application. In case of
	 * Degraded Mode this API will format the Master Partition itself whatever
	 * is the partition type application passes. Its EPG responsibility to check
	 * the HDD state before making the format call. XTV will do the format if
	 * the recoverable of hard disk is possible else exception will be thrown.
	 *
	 * @param partitionType
	 *            takes values of com.nds.epg.xtv.settings.DiskPartitionType
	 *            {@link com.nds.epg.system.DiskPartitionType}
	 *
	 * @throws InvalidParameterException
	 *             If diskPartitionType is not valid
	 * @throws DiskException
	 *             If Disk Operation fails
	 */
	public abstract void formatDisk(int partionType)
			throws InvalidParameterException, DiskException;

	/**
	 * Get the FrontEnd Configuration from persistent storage for the given
	 * frontend type.
	 *
	 * @param frontEndType
	 *            : The front end type for which the FrontEnd configuration
	 *            information is required
	 *            {@link com.nds.epg.system.transportstream.FrontEndType}
	 *
	 * @return frontEndConfiguration object :
	 *         {@link com.nds.epg.system.FrontEndConfiguration}
	 *
	 * @throws IllegalArgumentException
	 *             : If given frontEndType is not valid.
	 * @throws PersistentStoreException
	 *             : If unable to get the FrontEndConfiguration from persistent
	 *             storage
	 */
	public abstract FrontEndConfiguration getFrontEndConfiguration(
			int frontEndType) throws PersistentStoreException;

	/**
	 * Set the FrontEnd Configuration for the given frontend type. This
	 * configuration will be passed to middleware & XTV and will be stored in
	 * persistent storage.<br>
	 *
	 * Note : All PVR functionalities needs to be disabled using
	 * {@link com.nds.epg.stream.StreamManager#enableStream()} before calling
	 * this method.<br>
	 *
	 * @param frontEndConfig
	 *            : {@link com.nds.epg.system.FrontEndConfiguration}
	 *
	 * @throws IllegalArgumentException
	 *             : If given tunerConfig is Null.
	 * @throws PersistentStoreException
	 *             : 1. {@link PersistentStoreException#NVRAM_SET_FAILED} - If
	 *             unable to set the FrontEndConfiguration on persistent
	 *             storage.<br> 2.
	 *             {@link PersistentStoreException#EXCEEDS_ACTIVE_TUNER_AVAILABILITY
	 *             ) - If number of active tuners exceeds active tuners
	 *             available for that frontend type.<br> 3.
	 *             {@link PersistentStoreException#EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT
	 *             ) - If simultaneous recordings exceeds maximum simultaneous
	 *             recordings support for that frontend type.<br> 4.
	 *             {@link PersistentStoreException#FRONTEND_CONFIGURATION_FAILED
	 *             ) - Unable to set or get Frontend configuration from
	 *             Middleware.<br>
	 */
	public abstract void setFrontEndConfiguration(
			FrontEndConfiguration frontEndConfig)
			throws PersistentStoreException;

//[FEATURE_AMS_START]//
	/**
	 * This method creates and gives the AMSLogData object. EPG needs to set all
	 * the private data with this object which are all required for a specific
	 * use case. This object will be set with Engine to log with AMSEngine.
	 *
	 * @param dataType
	 *            Type of the data or use case for which this logging to be
	 *            done. This type could be any of the {@link AMSDataType}
	 *
	 * @return AMSLogData Object which is created based on the given dataType.
	 *
	 */
	public abstract AMSLogData getAMSLogData(int dataType);

	/**
	 * This method sets the given object with the Engine and Engine will
	 * construct the payload in the proper format which will be reported back to
	 * the backend through AMSEngine.
	 *
	 * @param object
	 *            Object to be logged with the AMS.
	 *
	 * @throws IllegalArgumentException
	 *             If the Data filled in the object is not valid.
	 *
	 * @throws NullPointerException
	 *             If the object is null.
	 */
	public abstract void setAMSData(AMSLogData object);

	/**
	 * This method will initiate immediate callback for AMS, So that AMS logs
	 * are sent to AMS proxy. This method is added for debug purpose only. Do
	 * not use this method for any other purpose. (AMS callbacks are called
	 * after some time interval in normal use case, which is handled by AMS engine)
	 */
	public abstract void initiateAMSImmediateCallback();
//[FEATURE_AMS_END]//

//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]//
	/**
	 * Method to get Upnp device related settings from persistent storage. Like
	 * the device control settings & properties of the device.
	 *
	 * @return the device settings object filled with current stored data.
	 *
	 * @throws PersistentStoreException - If fails to read from
	 *         Persistent storage
	 */
	public abstract UPNPDeviceSettings getUPNPDeviceSettings()
			throws PersistentStoreException;

	/**
	 * Method to commit Upnp device related settings to the persistent storage.
	 * For e.g; STB friendly name, Upnp service enabling status.
	 *
	 * @param deviceSettings
	 *            the device settings object which needs to be committed to
	 *            persistent storage
	 *
	 * @throws PersistentStoreException
	 *             If storing in persistent memory fails
	 *
	 * @throws NullPointerException
	 *             if the input object is invalid.
	 */
	public abstract void setUPNPDeviceSettings(UPNPDeviceSettings deviceSettings)
			throws PersistentStoreException;
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]//

//[FEATURE_BLUETOOTH_START]//
	/**
	 * Method to get Bluetooth adapter related settings from persistent storage.
	 * Like the device address & friendly name of the device.
	 *
	 * @return the adapter persistence object filled with current stored data.
	 *
	 * @throws PersistentStoreException
	 *             - If fails to read from Persistent storage
	 */
	public abstract BluetoothAdapterPersistence getBluetoothAdapterPersistenceSettings()
			throws PersistentStoreException;

	/**
	 * Method to commit Bluetooth adapter related settings to the persistent
	 * storage. For e.g; STB friendly name, device address.
	 *
	 * @param adapterPersistence
	 *            the adapter persistence object which needs to be committed to
	 *            persistent storage
	 *
	 * @throws PersistentStoreException
	 *             If storing in persistent memory fails
	 *
	 * @throws IllegalArgumentException
	 *             if the input object is invalid.
	 */
	public abstract void setBluetoothAdapterPersistenceSettings(final BluetoothAdapterPersistence adapterPersistence)
			throws PersistentStoreException;
//[FEATURE_BLUETOOTH_END]//

	/**
	 * Sets the Media Server setting to persistence storage.
	 *
	 * @see com.nds.epg.system.MediaServerSetting
	 *
	 * @param server
	 *            pass MediaServerSetting object
	 *
	 * @throws IllegalArgumentException
	 *             If the server object is null or any of the following is not set
	 *             server type, server UDN, server friendly name
	 * @throws PersistentStoreException
	 *             If object unable to be saved to the persistent store
	 */

	public abstract void setMediaServerSettings(MediaServerSetting server)
			throws PersistentStoreException;

	/**
	 * Gets the Media Server setting from persistence storage.
	 *
	 * @see com.nds.epg.system.MediaServerSetting
	 *
	 * @throws PersistentStoreException
	 *             throw PersistentStoreException If an error occured in
	 *             retrieve
	 *
	 * @return MediaServerSetting object
	 */

	public abstract MediaServerSetting getMediaServerSettings()
			throws PersistentStoreException;

	/**
	 * Method to connect to mediagateway device . Application has to set the
	 * mediagateway device through
	 * {@link com.nds.epg.system.systemManager#setMediaServerSettings()} method
	 * before calling this method
	 *
	 * </p> <b>IMPORTANT</b> Currently this API acts as a trigger point for
	 * giving service list acquisition status. <br>
	 * In future, after we have VWS infrastrucure, this API will get the Service
	 * List from the medigateway. </p>
	 *
	 * @throws ControlException
	 *             if operation is failed
	 *
	 * @throws FeatureNotSupportedException
	 *             If FEATURE_MEDIA_GATEWAY_CLIENT is not supported
	 */
	public abstract void connectToMediaGateway() throws ControlException;


	/**
	 * Method to get CUG-EPG group ID information in byte array. Sales Code +
	 * CUG Type of Business + ID
	 *
	 * @return Group Id data in byte array
	 *
	 * @throws PersistentStoreException
	 *             throw PersistentStoreException If an error occured in
	 *             retrieve
	 */
	public abstract byte[] getCUGGroupId() throws PersistentStoreException;

	/**
	 * Method to set the server URL in to persistent storage.<br>
	 * Application calls below method to set the server URL based on server
	 * type. Currently {@link #SERVER_TYPE_APPLICATION_SERVER} server type is
	 * being used for below mentioned API.
	 *
	 * @param url
	 *            - Server URL
	 * @throws IllegalArgumentException
	 *             - if server type is invalid.
	 * @throws NullPointerException
	 *             - if url is null.
	 * @throws PersistentStoreException
	 *             - If fails to write the url into persistent storage or url is
	 *             null.
	 */
	public abstract void setServerUrl(int serverType, String url)
			throws PersistentStoreException;

	/**
	 * Method to get the server URL from the persistent storage based on server
	 * type.
	 *
	 * @return - Server URL {@link #SERVER_TYPE_APPLICATION_SERVER}.
	 *
	 * @throws PersistentStoreException
	 *             - If fails to read app server URL from the persistent
	 *             storage.
	 */
	public abstract String getServerUrl(int serverType)
			throws PersistentStoreException;

	/**
     * Method return <code>ApplicationMenuConfig</code> object.
     * ApplicationMenuConfig can be used to get the menu block
     * status and menu item IDs whcih EPG has to bloc/unblock depending
     * on block status. For mor info on ApplicationMenuConfig check {@link #ApplicationMenuConfig}
     *
     * @return An ApplicationMenuConfig object.
     *
     * @throws PersistentStoreException in case NVRAM read fails.
     */
     public abstract ApplicationMenuConfig getMenuConfig() throws PersistentStoreException;

     /**
      * ApplicationMenuConfig listener#ApplicationMenuConfigListener registration function.
      * On this call back Application has to block/unblock menu items. List of menu items
      * to be blocked can be obtained via {@link ApplicationMenuConfig}
      *
      * @param listener - Object of ApplicationMenuConfigListener
      *
      * @throws IllegalArgumentException
	  *             if listener is NULL
      */
     public abstract void addApplicationMenuConfigListener(ApplicationMenuConfigListener listener);

     /**
      * ApplicationMenuConfig listener {@link ApplicationMenuConfigListener} de-registration function.
      *
      * @param listener - Object of ApplicationMenuConfigListener
      * @throws IllegalArgumentException
	  *             if listener is NULL
      */
     public abstract void removeApplicationMenuConfigListener(ApplicationMenuConfigListener listener);

	//[FEATURE_OPEN_RG_SUPPORTED_START]//
	/**
	 * This interface is used to either enable or disable the OpenRG based on
	 * whether EPG passes true or false.
	 *
	 * <p>
	 * <strong>Open Residential Gateway(OpenRG)</strong> software control the
	 * gateway hardware. If a box having both Cable Modem and RJ 45 interfaces
	 * and it interacts via this Gateway, then it is necessary to control the
	 * gateway (enable/disable) depending on the return path being selected. In
	 * case of the Cable Modem as the return path, Open RG is enabled. When a
	 * user selects RJ45 as the return path in the EPG, then OpenRG should be
	 * disable d via this function call prior to switching the return path.
	 * </p>
	 *
	 *
	 * @param enable
	 *            - true- enable openRG . false- disable openRG.
	 * @throws ControlException
	 *             incase of failure during operation.
	 */
	public abstract void enableResidentialGateway(boolean enable)
			throws ControlException;
	//[FEATURE_OPEN_RG_SUPPORTED_END]//

	/**
	 * Method to set <code>CustomService</code> object into persistentstore.
	 *
	 * @param customService
	 *            {@link CustomService}Object that needs to be persisted in
	 *            persistentstore.For a given purpose stored in persistentstore as defined by
	 *            project,EPG can only change the service identifier for that
	 *            purpose and set it to persistentstore.
	 *
	 * @throws PersistentStoreException
	 *             If the CustomService object could not be persisted in persistentstore
	 *             successfully.
	 */
	public abstract void setCustomService(CustomService customService)
			throws PersistentStoreException;

	/**
	 * Method to get <code>CustomService</code> object from persistentstore.
	 *
	 * @return CustomService {@link CustomService} object that was persisted in
	 *         persistentstore.
	 * @throws PersistentStoreException
	 *             If the CustomService object could not be retrieved from
	 *             persistentstore.
	 * @throws IllegalArgumentException
	 *             If Application tries to get the Custom Service object with
	 *             {@link CustomService#PURPOSE_ILLEGAL}, then
	 *             IllegalArgumentException will be thrown. Application can only
	 *             set {@link CustomService#PURPOSE_DSMCC_SVC_LIST_AQUISITION}
	 *             as of now.
	 */
	public abstract CustomService getCustomService(int purpose)
			throws PersistentStoreException;

	/**
	 * Method to set the Purchase mode of the box i.e, whether the box is
	 * purchased on a rental basis (Normal Subscription boxes), or it is a
	 * Purchase box or a third party purchase box.
	 *
	 * @param purchaseMode
	 *            - Purchase Modes can be any of the following </br>
	 *            {@link #BOX_PURCHASE_MODE_RENTAL} - Normal Subscription Box
	 *            wherein User has to subscribe himself to
	 *            watch both Home Network and third party FTA services. </br>
	 *            {@link #BOX_PURCHASE_MODE_PURCHASE} - User can watch Third Party
	 *            FTA services indefinitely but he has to subscribe to watch
	 *            Home Network services.</br>
	 *            {@link #BOX_PURCHASE_MODE_THIRD_PARTY_PURCHASE} - User can watch
	 *            ONLY third party FTA services without any subscription.
	 *            Broadcaster will have no control over the box.
	 *
	 * @throws PersistentStoreException
	 *             If the purchase mode of the box could not be persisted in
	 *             persistentstore successfully.
	 *
	 */
	public abstract void setBoxPurchaseMode(int purchaseMode)
			throws PersistentStoreException;

	/**
	 * Method to get the purchase mode of the box. On conversion of box purchase
	 * modes from one to the other, EPG can query the current purchase mode of
	 * the box in persistentstore through this method.
	 *
	 * @return Purchase mode. Purchase Mode of the Box can be </br>
	 *         {@link #BOX_PURCHASE_MODE_RENTAL}, {@link #BOX_PURCHASE_MODE_PURCHASE}
	 *         or {@link #BOX_PURCHASE_MODE_THIRD_PARTY_PURCHASE}
	 *
	 * @throws PersistentStoreException
	 *             If the purchase mode of the box could not be retrieved from
	 *             persistentstore successfully.
	 *
	 */
	public abstract int getBoxPurchaseMode() throws PersistentStoreException;


      /**
       * Method to enable Degraded mode .<br>
       * <p>
       * This method allows Application to de-authorize the system from entering in
       * pvr state (aka degraded mode) . <br>
       * Degraded Mode is state where user is allowed to view live and change
       * channels. <br>
       * It is not possible to enter PVR mode by connecting a HDD. It
        * requires a reboot. <br>
       * Application can decide to enter in degraded mode on following scenario :-
       * <li>Internal disk is timed out or not connected </li>
       * <li>Internal disk is corrupt or of foreign format .</li>
       * </p>
       * <p>
       * <b>NOTE:</b>
       * <li>This method should be used only when FEATURE_XTV_TWO_STEP_INIT is
       * defined.</li><li> In degraded mode,
       * System state will be live state {@link SystemState#LIVE_MODE} .<br>
       * </li>
       * </p>
       *
        * @see DeviceStatusListener
       * @see SystemManager#registerDeviceStatusListener(DeviceStatusListener)
       * @see SystemManager#deRegisterDeviceStatusListener(DeviceStatusListener)
       * @throws PVRException
       *             if box fails to enable degraded support
       *
        * @throws FeatureNotSupportedException
       *             if feature is not supported
       */
       public abstract void enableDegradedMode() throws PVRException;


	/**
			* Method to Set EDID Preference to NVRAM .<br>
			* <p>
			* This method allows Application to Set EDID preference to NVRAM . <br>
			* Mode 1 means enable where SHIM would choose the Best settings based on EDID from Sink Device .<br>
		   
			* Mode 0 means enable where SHIM would choose the Default settings for Pixel formal and Color Depth .<br>
			* Application can decide to Enable/Disable EDID on a Magic Key 
			* 
			* @throws PersistentStoreException
			*	  if box fails to Write the mode to NVRAM 
			* 
			 * @throws IllegalArgumentException
			*			  if mode is not 0 or 1
			*/
		   public abstract void setEDIDConfig(byte mode)
				throws PersistentStoreException, IllegalArgumentException;
		   
		   
		   /**
			* Method to Get EDID Preference From NVRAM .<br>
			* <p>
			* This method allows Application to Get EDID preference from NVRAM . <br>
			* Mode 1 means enable where SHIM would choose the Best settings based on EDID from Sink Device .<br>
		   
			* Mode 0 means enable where SHIM would choose the Default settings for Pixel formal and Color Depth .<br>
			* Application can decide to Enable/Disable EDID on a Magic Key . <br>
			* Application use this interface to show the current State in Diagnostics Screen
			* 
			* @return int - Mode currently in NVRAM
			* 
			* @throws PersistentStoreException
			*	  if box fails to Read the mode from NVRAM 
			* 
			 * 
			*/
		
		   public abstract int getEDIDConfig() throws PersistentStoreException;



	/**
	 * Method to add  UPNPStatusListener Listener. Gives notification to registered
	 * listeners on UNPP status changes.
	 *
	 * @param listener
	 *            Object of UPNPStatusListener.
	 * @see com.nds.epg.system.UPNPStatusListener
	 *
	 * @throws IllegalArgumentException
	 *             : if listener is null.
	 */
	public abstract void addUPNPStatusListener(UPNPStatusListener listener);

	/**
	 * Method to deregister UPNPStatusListener listener.
	 *
	 * @param listener
	 *            Object of UPNPStatusListener
	 * @see com.nds.epg.system.UPNPStatusListener
	 *
	 * @throws throws IllegalArgumentException
	 */

	public abstract void removeUPNPStatusListener(
			UPNPStatusListener listener);

	/**
	 * Method to get the UPNP status synchronously
	 *
	 * @return upnpStatusEvent . Object of UPNPStatusEvent
	 *
	 * @throws FeatureNotSupportedException
	 *             if feature is not supported
	 */
	public abstract UPNPStatusEvent getUPNPStausEvent();

	/**
	 * Method to set the Startup Service Enable Status. i.e, User can set the
	 * startup service to be the service as sent in EMM by broadcaster.
	 *
	 * @param int: if 1: Box boots up everytime with startup service set
	 *        dynamically from EMM by broadcaster. If 0: the first tune will be
	 *        a static behaviour as defined by the project.
	 *
	 * @throws PersistentStoreException
	 *             If the startup serv enable status could not be persisted in
	 *             persistentstore successfully.
	 *
	 */
	public abstract void setStartupServiceEnableStatus(int enableStatus)
			throws PersistentStoreException;

	/**
	 * Method to get the Startup Service Enable Status set earlier. i.e, User
	 * can get to know whether on bootup, box will tune to Startup service as
	 * set by braodcaster or to the last tuned service.
	 *
	 *
	 * @return int:if 1, Box will boot up with startup service set dynamically
	 *         from EMM by broadcaster. if 0: the first tune will be a static
	 *         behaviour as defined by the project.
	 *
	 * @throws PersistentStoreException
	 *             If the startup serv enable status could not be retrieved from
	 *             persistentstore successfully.
	 *
	 */
	public abstract int getStartupServiceEnableStatus()
			throws PersistentStoreException;

	/**
	 * Method to get the cached url trigger
	 *
	 *
	 * @return URL
	 *
	 */
	public abstract URL getCachedTriggerUrl();

	/**
	 * Method to reset the Front end used by MiddleWare for live/recording of
	 * hybrid service and SI collection based on source connection type passed
	 * by Application.
	 *
	 * @param sourceConnType
	 *            represents the source connection type for which reset of front
	 *            end to be done. Possible values can be as below
	 *            <p>
	 *            1) SI collection
	 *            {@link com.nds.epg.system.SystemManager#SOURCE_CONNECTION_TYPE_SI}
	 *            </p>
	 *            <p>
	 *            2) Video Source connection
	 *            {@link com.nds.epg.system.SystemManager#SOURCE_CONNECTION_TYPE_HYBRID_SERVICE}
	 *            </p>
	 *
	 * @throws IllegalArgumentException
	 *             Source connection type is not in range
	 * @throws ControlException
	 *             when the reset is not success
	 * @throws FeatureNotSupportedException
	 *             when FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST is not
	 *             enabled
	 */
	public abstract void resetFrontEndType(int sourceConnType)
			throws ControlException;

	/**
	 * This interface is used to either enable or disable PrimeTime deature.
	 * User can chose to enbale / disable the feature. This enable status would
	 * be persisted in NVRAM.
	 * <p>
	 * <b>NOTE:</b> EPG shall take care of booking the collection for PrimeTime
	 * while / after activating the feature. For now, EPG shall take care of
	 * deleting the Prime Time collections while disabling the feature. Later
	 * this deletion functionality would be moved to Middleware.
	 * </p>
	 *
	 * @param enable
	 *            - true for enabling / false for disabling PrimeTime deature.
	 * @throws PersistentStoreException
	 *             incase of failure during operation.
	 */
	public abstract void enablePrimeTimeFeature(boolean enable)
			throws PersistentStoreException;

	/**
	 * Method to know whether Prime Time feature is enabled / disabled. Feature
	 * enable status is read from NVRAM.
	 * 
	 * @return boolean 
	 * 			true - if Prime Time feature is enabled 
	 * 			false - if it is disabled
	 */
	public abstract boolean isPrimeTimeFeatureEnabled();
	
	/**
	 * This interface is used to either enable or disable PIP Auto Launch
	 * User can chose to enbale / disable the feature. This enable status would
	 * be persisted in NVRAM.
	 */
	
	public abstract void enablePIPAutoLaunch(boolean enable)
			throws PersistentStoreException;
	/**
	 * Method to know whether PIP Auto Launch is enabled / disabled. Feature
	 * enable status is read from NVRAM.
	 * 
	 * @return boolean true - if PIP Auto Launch is enabled false - if it is
	 *         disabled
	 */
	 public abstract boolean isPIPAutoLaunchEnabled();

      //[FEATURE_GENERIC_QR_CODE_SUPPORT_START]//
      /**
       * Method to set the QRCode URL in to persistent storage.<br>
       * Application calls below method to set the QRCode URL
       *
       * Note :  this QRCode URL can be of maximum 64 bytes.
       * @param qrCodeURL
       *            - QRCode URL
       * @throws PersistentStoreException
       *             - If fails to write the url into persistent storage or url is
       *             null.
       */
       public abstract void setQrcodeUrl(String qrCodeURL) throws PersistentStoreException;

      /**
       * Method to get the QRCode URL from the persistent storage.
       *
       * @return - QrCode URL
       *
       * @throws PersistentStoreException
       *             - If fails to read QrCode URL from the persistent
       *             storage.
       */
       public abstract String getQrcodeUrl() throws PersistentStoreException;

       //[FEATURE_GENERIC_QR_CODE_SUPPORT_END]//

	   /**
	 * {@link #PassiveStandbyStateListener} registration function.
	 *
	 * @param listener
	 *            Object of PassiveStandbyStateListener
	 *
	 * @throws IllegalArgumentException
	 *             if listener is NULL
	 */
	 public abstract void addPassiveStandbyStateListener(
			 PassiveStandbyStateListener listener);

	/**
	 * {@link #PassiveStandbyStateListener} de-registration function.
	 *
	 * @param listener
	 *            Object of PassiveStandbyStateListener
	 *
	 * @throws IllegalArgumentException
	 *             if listener is NULL.
	 */
	 public abstract void removePassiveStandbyStateListener
	 		(PassiveStandbyStateListener listener);

	/**
	 * 
	 * This method is used to delete the cached data based on the Module
	 * mask.The cached data varies from module to module.Currently it supports
	 * to clean the persistent flash data and clean the RAM cache of the module
	 *
	 * @param featureMask
	 *            <li>The feature mask could be one or more of the following:
	 *            </li>
	 *            <li>FEATURE_APPSTORE:
	 *            {@link com.nds.core.FeatureMask#FEATURE_APPSTORE}</li>
	 *            <li>FEATURE_EPG_ADS:
	 *            {@link com.nds.core.FeatureMask#FEATURE_EPG_ADS}</li>
	 *            <li>FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE:
	 *            {@link com.nds.core.FeatureMask#FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE}
	 *            </li>
	 * @throws FeatureNotSupportedException
	 *             If the feature is not enabled.
	 * @throws IllegalArgumentException
	 *              Invalid feature mask is provided
	 */
	public abstract void deleteSTBCache(int featureMask) throws FeatureNotSupportedException, IllegalArgumentException;

//[FEATURE_RENG_SUPPORT_START]//
	/**
	 * Method to get the recommendation settings from persistent storage.
	 *
	 * @return Object of {@link RecommendationSettings}
	 *
	 * @throws throws
	 *             PersistentStoreException - If fails to read from Persistent
	 *             storage
	 */
	public abstract RecommendationSettings getRecommendationSettings() throws PersistentStoreException;

	/**
	 * Method to set recommendation settings to the persistent storage.
	 *
	 * @param settings
	 *            Object of {@link RecommendationSettings}
	 *
	 * @throws throws
	 *             PersistentStoreException If storing in persistent memory
	 *             fails
	 * @throws throws
	 *             IllegalArgumentException if the input object is invalid.
	 */
	public abstract void setRecommendationSettings(RecommendationSettings settings) throws PersistentStoreException;
//[FEATURE_RENG_SUPPORT_END]//

//[FEATURE_PRIME_TIME_START]//
	/**
	 * Method to get Default Prime Time settings.
	 *
	 * @param settings
	 *			  Object of {@link PrimeTimeConfig}
	 *
	 *@throws throws
	 *			 STBException.DATA_NOT_AVAILABLE will be thrown when Prime time default configuration 
	 			 not defined by project.
	 */
	public abstract PrimeTimeConfig getDefaultPrimeTimeConfig() throws STBException;
//[FEATURE_PRIME_TIME_END]//

        /**
         * Method to compress the data using zlib compression.
         *
         * @param 
         *   Source --- data to be compressed
         *            
         *@throws throws
         *           STBException.DATA_NOT_AVAILABLE will be thrown when compression is failed.
         */

    public abstract String compressZlib(String source) throws STBException;

	/**
	 * Method to get the EULA settings by type
	 *
	 * @param type
	 *            it can be any of {@link EULASettings#EULA_TYPE_RECOMMENDATION}
	 *            or {@link EULASettings#EULA_TYPE_VOICE_OVER_MIKE_RCU}
	 *
	 * @return EULASettings of the specified type
	 *
	 * @throws throws
	 *             PersistentStoreException If reading from persistent memory
	 *             fails
	 *
	 * @throws throws
	 *             IllegalArgumentException if type passed is invalid.
	 */
	public abstract EULASettings getEULASettings(int type) throws PersistentStoreException;

	/**
	 * Method to set the EULA settings
	 *
	 * @param settings
	 *            - EULASettings with the specified type
	 *
	 * @throws throws
	 *             PersistentStoreException If reading from persistent memory
	 *             fails
	 *
	 * @throws throws
	 *             IllegalArgumentException if the input object is invalid.
	 */
	public abstract void setEULASettings(EULASettings settings) throws PersistentStoreException;

	public abstract int getTimeBasedMasterLockState();

	/**
	 * Enquires the current EPG transparency Level
	 *
	 * @throws
	 *            PersistentStoreException If reading from persistent memory
	 *               fails
	 * @returns the current EPG transparency level from persistent memory
	 *           Supported values are
	 *          {@link #EPG_TRANSPARENCY_LEVEL_NONE}
	 *          {@link #EPG_TRANSPARENCY_LEVEL_LOW}
	 *          {@link #EPG_TRANSPARENCY_LEVEL_MEDIUM}
	 *          {@link #EPG_TRANSPARENCY_LEVEL_HIGH}
	 */
	public abstract int getEPGTransparencyLevel() throws PersistentStoreException;

	/**
	 * Sets the  EPG transparency Level to persistent memory
	 *
	 * @param
	 *           transparency level
	 *           Supported values are
	 *          {@link #EPG_TRANSPARENCY_LEVEL_NONE}
	 *          {@link #EPG_TRANSPARENCY_LEVEL_LOW}
	 *          {@link #EPG_TRANSPARENCY_LEVEL_MEDIUM}
	 *          {@link #EPG_TRANSPARENCY_LEVEL_HIGH}
	 * @throws
	 *           PersistentStoreException If reading from persistent memory
	 *           fails
	 * @throws
	 *          IllegalArgumentException if the input transparency value  is invalid.
	 */
	public abstract void setEPGTransparencyLevel(final int level) throws PersistentStoreException;

//[FEATURE_PERIODIC_REBOOT_START]//

	/**
	 * Sets the Periodic Reboot feature enable status to persistent memory
	 *
	 * @param Periodic Reboot feature enable status Supported values are
	 *                 {@link #PeriodicRebootInfo.PERIODIC_REBOOT_STATUS_ENABLED}
	 *                 {@link #PeriodicRebootInfo.PERIODIC_REBOOT_STATUS_DISABLED}
	 * @throws PersistentStoreException If write to persistent memory fails
	 * @throws IllegalArgumentException if the input status is invalid.
	 */
	public abstract void setPeriodicRebootFeatureStatus(final int status) throws PersistentStoreException;

	/**
	 * Gets the Periodic Reboot feature info from persistent memory
	 *
	 * @throws PersistentStoreException If reading from persistent memory fails
	 */
	public abstract PeriodicRebootInfo getPeriodicRebootFeatureInfo() throws PersistentStoreException;

	/**
	 * This is the registration API for Periodic Reboot Event. Through this API
	 * application can register the Periodic Reboot listener and get the reboot
	 * confirmation notification whenever there is any periodic event status.
	 *
	 * @param listener The Periodic Reboot listener to add to the list
	 */
	public abstract void registerPeriodicRebootListener(PeriodicRebootListener periodicRebootListener);

	/**
	 * This is the deregistration API for Periodic Reboot Event. Through this API
	 * application can deregister the Periodic Reboot listener.
	 *
	 * @param listener The Periodic Reboot listener to remove to the list
	 */
	public abstract void deregisterPeriodicRebootListener(PeriodicRebootListener periodicRebootListener);

	/**
	 * Sets the acknowledgement for reboot confirmation with following response
	 * states to Middleware. <br>
	 * This API to be used in after #PeriodicRebootListener notification or iApp
	 * exit notification with reason
	 * {@link #ITVExitReasonCode.PERIODIC_REBOOT_EPG_CONFRIMATION}
	 *
	 * @param rebootControlStatus Supported values are
	 *                            {@link #PERIODIC_REBOOT_CONTROL_STATUS_MANUAL_SNOOZE}
	 *                            {@link #PERIODIC_REBOOT_CONTROL_STATUS_AUTO_SNOOZE}
	 *                            {@link #PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT}
	 *                            {@link #PERIODIC_REBOOT_CONTROL_STATUS_CONFIRMED}
	 *
	 * @throws IllegalArgumentException if the input status is invalid.
	 */
	public abstract void setPeriodicRebootControlStatus(int rebootControlStatus);
//[FEATURE_PERIODIC_REBOOT_END]//
}
