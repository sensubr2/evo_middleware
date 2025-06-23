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
 *  Project Name        :  EPG engine                                           *
 *  Task/Module Name    :  com.nds.core.pluggable.device                        *
 *  File Name           :  DeviceValidationListener.java                        *
 *  Author              :  Kunal Kishor                                         *
 *  Originated          :                                                       *
 *  Description         :  Device validation Listener                           *
 *******************************************************************************/
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>DeviceValidationListener</code> Interface to provide method to notify
 * Application about device validation report. This is a generic interface which
 * notifies the validation of all kind of devices.
 * </p>
 * 
 * @see DeviceManager#addDeviceValidationListener(DeviceValidationListener).
 * @see DeviceManager#removeDeviceValidationListener(DeviceValidationListener).
 */
public interface DeviceValidationListener {

	/**
	 * Method to notify the device validation report.
	 * <code>DeviceValidationReport</code> internally has methods to know the
	 * device validation status, errors along with device object.
	 * 
	 * @param report
	 *            {@link DeviceValidationReport}
	 */
	public void notifyDeviceValidation(DeviceValidationReport report);

}