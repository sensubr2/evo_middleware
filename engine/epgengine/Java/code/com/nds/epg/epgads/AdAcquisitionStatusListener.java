/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  com.nds.epg.epgads
*  File Name           :  AdAcquisitionStatusListener.java
*  Author              :  Ramanan M.
*  Originated          :
*  Description         :  Interface to handle the states of Ad Acquisition
*
******************************************************************************/

package com.nds.epg.epgads;

/**
 * <p>
 * AdAcquisitionStatusListener
 * Application implements this Interface to get notified of the Asynchronous
 * Ad Acquisition from Carousal status.
 *
 */

 public interface AdAcquisitionStatusListener {

	/**
	 * Status to indicate the Acquisition is Completed.
	 */
	public static final byte STATUS_COMPLETED = 1;

	/**
	 * Status to indicate the Acquisition is Failed.
	 */
	public static final byte STATUS_FAILED = 2;

	/**
	 * Status to indicate the Acquisition is updated like Version change.
	 */
	public static final byte STATUS_UPDATED = 3;

	/**
	 * Status to indicate Ad persistence completed
	 */
	public static final byte STATUS_PERSISTED = 4;

	/**
	 * Method to notify the Ad Acquisition status.
	 * After start the acquisition, applicaiton will be in blocked status
	 * during boot-up.
	 * Application shall proceed the boot-up scenario, once the status is
	 * updated from this listener.
	 *
	 * @param status
	 * 			is the identifier indicating the Acquisition Status of the Ad
	 *			As mentioned in {@link com.nds.epg.epgads.AdAcquisitionStatusListener}
	 */
	public void acquisitionStatusChanged (byte status);
}

