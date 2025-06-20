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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.pluggable.device                  		*
 *  File Name           :  USBBusInformation.java	     	       				*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  USB Bus information.			                		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *										*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>USBBusInformation</code> Interface gives the USB(Bus) information.
 * </p>
 */
public interface USBBusInformation extends BusInformation {
	/**
	 * Gives the Vender ID of the Device notified.
	 * 
	 * @return int.
	 */
	public int getVendorId();

	/**
	 * Gives the Product ID of the Device notified.
	 * 
	 * @return int.
	 */
	public int getProductId();

	/**
	 * Gives the Device Class of the notified device.
	 * 
	 * @return int.
	 */
	public int getDeviceClass();

	/**
	 * Gives the Sub class of the Device notified.
	 * 
	 * @return int.
	 */
	public int getSubClass();

	/**
	 * Gives the Protocol of the device notified.
	 * 
	 * @return int.
	 */
	public int getProtocol();

	/**
	 * Gives the speed of the Bus.
	 * 
	 * @return int.
	 */
	public int getBusSpeed();

	/**
	 * Gives the vendor name of the Device notified.
	 * 
	 * @return String.
	 */
	public String getVendorName();

	/**
	 * Gives the Serial Number of the Device Notified.
	 * 
	 * @return String.
	 */
	public String getSerialNumber();

	/**
	 * @deprecated replaced by {@link Device#getName()}
	 *             <p>
	 *             Gives the name of the Device notified.
	 *             </p>
	 * 
	 * @return String.
	 */
	public String getDeviceName();

	/**
	 * Gives the name of the Product notified.
	 * 
	 * @return String.
	 */
	public String getProductName();
}
