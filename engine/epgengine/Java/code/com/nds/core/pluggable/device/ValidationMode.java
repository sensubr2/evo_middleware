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
 *  File Name           :  ValidationMode.java                                  *
 *  Author              :  ashishg                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Validation Mode                                      *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ****************************************************************************** */
package com.nds.core.pluggable.device;

/**
 * 
 * Interface having different kinds of validation mode for the validation of
 * plugged device.
 * 
 * @see com.nds.core.pluggable.device.DeviceManager#setValidationMode
 * @see com.nds.core.pluggable.device.DeviceManager#getValidationMode
 */
public class ValidationMode {

	/**
	 * No validation required.
	 */
	public static final byte DISABLE = 0;

	/**
	 * Validation required.
	 */
	public static final byte ENABLE = 1;

}
