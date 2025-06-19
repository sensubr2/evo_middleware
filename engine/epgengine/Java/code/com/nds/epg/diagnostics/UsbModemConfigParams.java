/* ******************************************************************************
 *           Copyright (c) 2014       : Cisco                                   *
 *                                                                             	*
 *           P R O P R I E T A R Y       C O N F I D E N T I A L              	* 
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.epg.diagnostics                 				*
 *  File Name           :  UsbModemConfigParams.java	                        *
 *  Author              :  Goutam Hegde                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface					                        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.diagnostics;

/**
 * <p>
 * <code>UsbModemConfigParams</code> Interface provides USB dongle
 * configurations parameters.
 * </p>
 */
public interface UsbModemConfigParams {

	/**
	 * Constant to indicate invalid vendor id.
	 */
	public static final int INVALID_VENDOR_ID = 0xFFFF;

	/**
	 * Constant to indicate invalid product id.
	 */
	public static final int INVALID_PRODUCT_ID = 0xFFFF;

	/**
	 * Method to return the vendor id. This will return valid vendor id for the
	 * sub device type {@link NetworkDeviceInfo#USB_DONGLE_SUB_TYPE_MODEM}.
	 * Otherwise it will return {@link UsbModemConfigParams#INVALID_VENDOR_ID}.
	 * 
	 * @return vendor id.
	 */
	public int getVendorId();

	/**
	 * Method to return the product id. This will return valid vendor id for the
	 * sub device type {@link NetworkDeviceInfo#USB_DONGLE_SUB_TYPE_MODEM}.
	 * Otherwise it will return {@link UsbModemConfigParams#INVALID_PRODUCT_ID}
	 * 
	 * @return product id.
	 */
	public int getProductId();

	/**
	 * Method to return the access point name which is used to configure the usb
	 * dongle. This will return valid string for the sub device type
	 * {@link NetworkDeviceInfo#USB_DONGLE_SUB_TYPE_MODEM}. Otherwise it will
	 * return null string.
	 * 
	 * @return access point name
	 */
	public String getAPN();

	/**
	 * Method to return the user name which is used to configure the usb dongle.
	 * This will return valid string for the sub device type
	 * {@link NetworkDeviceInfo#USB_DONGLE_SUB_TYPE_MODEM}. Otherwise it will
	 * return null string.
	 * 
	 * @return user name
	 */
	public String getUserName();

	/**
	 * Method to return the password which is used to configure the usb dongle.
	 * This will return valid string for the sub device type
	 * {@link NetworkDeviceInfo#USB_DONGLE_SUB_TYPE_MODEM}. Otherwise it will
	 * return null string.
	 * 
	 * @return password
	 */
	public String getPassword();

	/**
	 * Method to return the dial string which is used to configure the usb
	 * dongle. This will return valid string for the sub device type
	 * {@link NetworkDeviceInfo#USB_DONGLE_SUB_TYPE_MODEM}. Otherwise it will
	 * return null string.
	 * 
	 * @return dial string
	 */
	public String getDialString();
}
