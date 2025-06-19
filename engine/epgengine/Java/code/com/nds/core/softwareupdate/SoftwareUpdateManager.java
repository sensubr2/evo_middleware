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
 *  Task/Module Name    :  com.nds.core.device.swupgrade
 *  File Name           :  SoftwareUpdateManager.java
 *  Author              :
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * <code>SoftwareUpdateManager</code> class abstracts device software upgrade
 * related functionalities
 *
 * <p>
 * <h4>Application need to follow below steps for performing device software
 * upgrade process:</h4>
 * <ol>
 * <li>Application need to create {@link SoftwareUpdateRequestInfo} and and fill
 * necessary information to start the software update flow.</li> <br>
 * <code> SoftwareUpgradeRequestInfo requestInfo =
 * SoftwareUpdateRequestInfo.getSoftwareUpdateRequestInfo();</code> </br>
 * <br>
 * <code>
 * requestInfo.setDevice({@link SoftwareUpdateEnabler});</code></br>
 * <li>Then invoke manager's
 * {@link SoftwareUpdateManager#getSoftwareUpdateProvider(SoftwareUpdateRequestInfo)}
 * to get the provider object</li>
 * </ol>
 * </p>
 *
 * <p>
 * <strong>Please Note:</strong> <br>
 * Application programmers should be aware that there are limited number of
 * session that can be kept opened. Hence they must use the controller objects
 * in an efficient way. </br>
 * </p>
 *
 * @see SoftwareUpdateProvider
 * @see SoftwareUpdateRequestInfo
 *
 */
public abstract class SoftwareUpdateManager {

	/**
	 * Instance of SoftwareUpdateManager
	 */
	private static SoftwareUpdateManager _Instance = null;

	/**
	 * Singleton constructor
	 */
	protected SoftwareUpdateManager() {
	}

	/**
	 * <code>SoftwareUpdateManager</code> class is a singleton, so do not allow
	 * access to constructor. But do offer a <code>getInstance()</code> method.
	 *
	 *
	 * @return The instance of <code>SoftwareUpdateManager</code>.
	 */
	public static SoftwareUpdateManager getInstance() {
		if (_Instance == null) {
			_Instance = new SoftwareUpdateManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method to get the <code>SoftwareUpdateProvider</code> object. Each object
	 * of <code>SoftwareUpdateProvider</code> is an unique instance of Device
	 * software upgrade session. Application needs to get different object and
	 * needs to handle callback/further operations accordingly.
	 *
	 * <p>
	 * <strong>Please Note:</strong> <br>
	 * Once provider object is given to the application, it is mandatory that
	 * application call <code>dispose()</code> on {@link SoftwareUpdateProvider}
	 * once the task is complete
	 * </p>
	 *
	 * @param requestInfo
	 *            {@link SoftwareUpdateRequestInfo} Request info object which
	 *            contains enough information to crate the provider object
	 *
	 * @return SoftwareUpdateProvider {@link SoftwareUpdateProvider} object is
	 *         returned for the given device
	 *
	 * @throws Exception
	 *             {@link IllegalArgumentException} If the input parameters are
	 *             null or all mandatory parameters not set.
	 *
	 *             {@link SoftwareUpdateException#OPERATION_FAILED}
	 *             if failed to create upgrade session

	 *
	 *
	 */
	public abstract SoftwareUpdateProvider getSoftwareUpdateProvider(SoftwareUpdateRequestInfo requestInfo)
			throws SoftwareUpdateException;

}
