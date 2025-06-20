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
 *  File Name           :  RCUConfigManager.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

import com.nds.core.epg.rcuconfig.RCUConfigManagerImpl;

/**
 * The <code>RCUConfigManager</code> interface provides application for
 * configuring the Remote with other devices like TV/Amplifier.
 *
 * Refer {@link RCUConfigProvider} for more details on how to use.
 */
public abstract class RCUConfigManager {
	/**
	 * Device Type default, used for configuring TV/AMP.
	 */
	public static final int DEVICE_TYPE_DEFAULT = 0x00;

	/**
	 * Device Type TV, used for configuring TV.
	 */
	public static final int DEVICE_TYPE_TV = 0x01;

	/**
	 * Device Type AMP, used to configuring Amplifier.
	 */
	public static final int DEVICE_TYPE_AMP = 0x02;

	/**
	 * Brand list type INVALID
	 */
	public static final int BRAND_LIST_TYPE_INVALID = 0x00;

	/**
	 * Brand list type POPULAR, used to specify the brand with Popular brands.
	 */
	public static final int BRAND_LIST_TYPE_POPULAR = 0x01;

	/**
	 * Brand list type OTHER, used to specify the brand with other than popular
	 * brands.
	 */
	public static final int BRAND_LIST_TYPE_OTHER = 0x02;

	/**
	 * Type of the remote device.
	 */
	public static final int REMOTE_DEVICE_TYPE_RF4CE = 0x00;

	/**
	 * Restore status, not required
	 */
	public static final int RESTORE_NOT_REQUIRED = 0x00;

	/**
	 * Restore status, initiated. Application must wait for
	 * {@link RCUConfigListener#onStatusChanged(RCUConfigProvider, RCUConfigStatus)}
	 */
	public static final int RESTORE_INITIATED = 0x01;

	/**
	 * Private static instance of the Remote Config manager.
	 */
	private static RCUConfigManager _Instance = null;

	protected RCUConfigManager() {
		/* Default constructor */
	}

	/**
	 * Method returns Singleton RCUConfigManager handle to application.
	 * Application can perform the remote configuration using this.
	 *
	 * @return an Instance of the RCUConfigManager.
	 */
	public static RCUConfigManager getInstance() {
		if (_Instance == null) {
			_Instance = new RCUConfigManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method to create the <code>RCUConfigRequestInfo</code> object.
	 *
	 * @return <code>RCUConfigRequestInfo</code> object
	 */
	public abstract RCUConfigRequestInfo createRCUConfigRequestInfo();

	/**
	 * Method to get the Remote Config Provider object.
	 *
	 * @param requestInfo
	 *            request info
	 * @param listener
	 *            listener object
	 *
	 * @return <code>RCUConfigProvider</code> object.
	 *
	 * @throws IllegalArgumentException
	 *             when requestInfo or listener is null
	 */
	public abstract RCUConfigProvider getRCUConfigProvider(RCUConfigRequestInfo requestInfo,
			RCUConfigListener listener);

	/**
	 * Internal trigger method to populate/acquire latest RCU properties.
	 * Application should ask user to press the "SELECT/OK" key, which help in
	 * opening the RF channel and immediately invoke the below method. After this
	 * trigger, application should wait for the 2 sec timer to fetch the remote
	 * properties {@link RCUConfigDiagnostics}.
	 *
	 * @param requestInfo
	 *            request info
	 * @throws RCUConfigException 
	 * 			If any error from middleware
	 *
	 * @throws IllegalArgumentException
	 *             when requestInfo is null
	 */
	public abstract void triggerRCUProperties(RCUConfigRequestInfo requestInfo) throws RCUConfigException;

	 /**
	  * Internal set method to reset latest RCU properties.
	  * Application should ask user to reset pairing properties incase of
	  * new device pairing not worked.
	  *
	  * @throws RCUConfigException
	  * 			{@link RCUConfigException#NOT_OK} when failed.
	  */

    public abstract void resetRCUProperties() throws RCUConfigException;

}
