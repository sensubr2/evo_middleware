/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  UPNPDeviceSettings.java 			   					*
 *  Author              :  Chinnusamy R	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :        			                                    *
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */

//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]//
package com.nds.epg.system;

/**
 * <code> UPNPDeviceSettings </code> Interface to control and set properties of
 * UPNP device.
 * <p>
 * This interface provides methods to configure UPNP settings of the STB. <br>
 * STB can act as UPNP server for supporting the features such
 * as Companion Devices and MRDVR.
 * </p>
 */
public interface UPNPDeviceSettings {

	/**
	 * Mask used to control content directory service of UPNP Media server
	 */
	public static final int UPNP_SERVICE_MEDIASERVER_CDS_MASK = 0x0001;

	/**
	 * Mask used to control Scheduled record service of UPNP Media server
	 */
	public static final int UPNP_SERVICE_MEDIASERVER_SRS_MASK = 0x0002;

	/**
	 * Mask used to control Audio Video Transport service of UPNP Media server
	 */
	public static final int UPNP_SERVICE_MEDIASERVER_AVT_MASK = 0x0004;

	/**
	 * Mask used to control connection management of UPNP Media server
	 */
	public static final int UPNP_SERVICE_MEDIASERVER_CM_MASK = 0x0008;

	/**
	 * Mask used to control connection management of UPNP Media MediaRenderer
	 */
	public static final int UPNP_SERVICE_MEDIARENDERER_RCS_MASK = 0x0010;

	/**
	 * Mask used to control Audio Video Transport service of UPNP MediaRenderer
	 */
	public static final int UPNP_SERVICE_MEDIARENDERER_AVT_MASK = 0x0020;

	/**
	 * Mask used to control Connection Management of UPNP MediaRenderer
	 */
	public static final int UPNP_SERVICE_MEDIARENDERER_CM_MASK = 0x0040;

	/**
	 * Mask used to control UPNP Media Remote UI manager
	 */
	public static final int UPNP_SERVICE_REMOTE_UI_MANAGER_RUI_MASK = 0x0080;

	/**
	 * To enable/disable service state of UPNP device. <br>
	 *
	 * @param upnpServiceTypes
	 *            the integer value can be ORed with UPNP Service Type masks.
	 *
	 * @param enable
	 *            pass true to enable/false to disable the UPNP device
	 *            services which are set in the UPNPServiceTypeMask.
     *
     *            For example: By default all Upnp services are enabled so the
     *            current NVRAM/cache value will be '1111 1111' and if user
     *            wants to disable only SRS services then the inputs params shall
     *            be
     *              a.upnpServiceTypes = (UPNP_SERVICE_MEDIASERVER_SRS_MASK |
     *            UPNP_SERVICE_MEDIASERVER_AVT_MASK | UPNP_SERVICE_MEDIASERVER_CM_MASK |
     *            UPNP_SERVICE_MEDIASERVER_CDS_MASK)
     *              b. enable = FALSE
     *            so local cache will be updated as '1111 0000', when users calls
     *            'getCurrentlyEnabledServices' he will get this value
	 */
	public void enableServices(int upnpServiceTypes, boolean enable);

	/**
	 * Get the enabled status of UPNP device services from local cache.
	 *
	 * @return - the UPNP service type masks which are currently enabled
	 *
	 */
	public int getCurrentlyEnabledServices();

	/**
	 * Set the friendly name property of UPNP device to local cache. <br>
	 *
	 * @param name
	 *            device friendly name String
	 *
	 * @throws NullPointerException
	 *            if null friendly name is passed.
	 */
	public void setFriendlyName(String name);

	/**
	 * This API will help application to identify whether the friendly name
	 * is system generated or set by user. This will return TRUE if
	 * user has set the friendly name at least once. 
	 *
	 * @return 	FALSE : if the friendly name is system generated default name.
	 * 			TRUE: if its a user set name.
	 */
	public boolean isFriendlyNameSetByUser(); 

	/**
	 * Gets the friendly name of UPNPdevice from local cache.
	 *
	 * @return friendly name string representing the UPNP device name.
	 *
	 */
	public String getFriendlyName();
}
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]//


