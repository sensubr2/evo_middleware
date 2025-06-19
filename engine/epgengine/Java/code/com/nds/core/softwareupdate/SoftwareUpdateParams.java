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
 *  File Name           :  SoftwareUpdateParams.java
 *  Author              :
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * This class holds the parameters filled by the application to check the
 * updates/start the updates
 *
 */
public abstract class SoftwareUpdateParams {
	/*
	 * Singleton constructor
	 */
	protected SoftwareUpdateParams() {
	}

	/**
	 * <code>SoftwareUpdateParams</code> class is a singleton, so do not allow
	 * access to constructor. But do offer a <code>getInstance()</code> method.
	 *
	 * @return The instance of <code>SoftwareUpdateParams</code>.
	 */
	public static SoftwareUpdateParams getInstance() {
		return new SoftwareUpdateParamsImpl();
	}

	/**
	 * Method to get the <code>getSoftwareUpdateMode</code>.
	 *
	 * @return The mode of the software update.
	 * @see SoftwareUpdateProvider.NORMAL_MODE
	 * @see SoftwareUpdateProvider.FORCE_MODE
	 */
	public abstract int getSoftwareUpdateMode();

	/**
	 * Method to set the Software Update Mode.
	 *
	 * @param softwareUpdateMode
	 *            Software Update Mode
	 *
	 * @see SoftwareUpdateProvider.NORMAL_MODE
	 * @see SoftwareUpdateProvider.FORCE_MODE
	 */
	public abstract void setSoftwareUpdateMode(int softwareUpdateMode);
}

