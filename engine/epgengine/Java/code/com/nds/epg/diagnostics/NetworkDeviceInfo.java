/* ******************************************************************************
 *           Copyright (c) 2014       : Cisco                                   *
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	* 
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.epg.diagnostics                 				*
 *  File Name           :  NetworkDeviceInfo.java	                            *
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
 * <code>NetworkDeviceInfo</code> Interface provides information related to
 * network device which is currently or previously active.
 * </p>
 */
public interface NetworkDeviceInfo {

	/**
	 * Constant to indicate the network device type none.
	 */
	public static final int NW_DEV_TYPE_NONE = 0;

	/**
	 * Constant to indicate the network device type ethernet.
	 */
	public static final int NW_DEV_TYPE_ETHERNET = 1;

	/**
	 * Constant to indicate the network device type on board Wi-Fi.
	 */
	public static final int NW_DEV_TYPE_ON_BOARD_WIFI = 2;

	/**
	 * Constant to indicate the network device type USB dongle.
	 */
	public static final int NW_DEV_TYPE_USB_DONGLE = 3;

	/**
	 * Constant to indicate the sub device type as none which is invalid.
	 */
	public static final int USB_DONGLE_SUB_TYPE_NONE = 0;
	/**
	 * Constant to indicate the sub device type as USB ethernet.
	 */
	public static final int USB_DONGLE_SUB_TYPE_ETH = 1;

	/**
	 * Constant to indicate the sub device type as USB Wi-Fi.
	 */
	public static final int USB_DONGLE_SUB_TYPE_WIFI = 2;

	/**
	 * Constant to indicate the sub device type as modem. It is either GSM modem
	 * or CDMA modem.
	 */
	public static final int USB_DONGLE_SUB_TYPE_MODEM = 3;

	/**
	 * Method to return the network device type.
	 * 
	 * @return {@link #NW_DEV_TYPE_NONE} or {@link #NW_DEV_TYPE_ETHERNET} or
	 *         {@link #NW_DEV_TYPE_ON_BOARD_WIFI} or
	 *         {@link #NW_DEV_TYPE_USB_DONGLE}
	 */
	public int getNetworkDeviceType();

	/**
	 * This method tells whether the retrieved network device is currently
	 * active or not. True means active, false means inactive.
	 * 
	 * @return boolean value
	 */
	public boolean isNetworkDeviceActive();

	/**
	 * Method to return the usb dongle sub device type. This will return valid
	 * sub type, only if the network device type is
	 * {@link NetworkDeviceInfo#NW_DEV_TYPE_USB_DONGLE}. Otherwise this will
	 * return {@link NetworkDeviceInfo#USB_DONGLE_SUB_TYPE_NONE}
	 * 
	 * @return {@link #USB_DONGLE_SUB_TYPE_NONE}
	 *         {@link #USB_DONGLE_SUB_TYPE_ETH} or
	 *         {@link #USB_DONGLE_SUB_TYPE_WIFI} or
	 *         {@link #USB_DONGLE_SUB_TYPE_MODEM} or
	 */
	public int getUsbDongleSubDeviceType();

	/**
	 * Method to get the USB dongle configuration parameters. This will return
	 * the object with valid informations only if the sub device type is
	 * {@link NetworkDeviceInfo#NW_DEV_TYPE_USB_MODEM}. Otherwise it will return
	 * null object.
	 * 
	 * @return {@link UsbModemConfigParams}.
	 */
	public UsbModemConfigParams getUsbModemConfigParams();
}
