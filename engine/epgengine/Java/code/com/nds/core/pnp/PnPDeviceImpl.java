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
 *  Task/Module Name    :  Proj.com.nds.core.PnP                  				*
 *  File Name           :  PnPDeviceImpl.java	     	        				*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play implementation class.*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */


 package com.nds.core.pnp;

 


 class PnPDeviceImpl implements PnPDevice{


	private String vendorName;

	/* this serial no. may not be unique as it's length is limited to 256 by USB helper. If it is more than 256, USB helper truncates it */
	private String serialNumber;

	/* this is used by XTV for the read/write operations on disk, if it is mass storage device */
	private String deviceName;

	private int vendorId;

	private int productId;

	private int deviceClass;

	private int subClass;

	private int protocol;

	private int busType;

	private int deviceType;

	private int deviceHandle;



	public PnPDeviceImpl()
	{
		vendorId = -1;
		productId = -1;
		deviceClass = -1;
		subClass = -1;
		protocol = -1;
		busType = -1;
		deviceType = -1;
		deviceHandle = -1;
		vendorName = new String();
		serialNumber = new String();
		deviceName = new String();
	}



	public int getVendorId()
	{
		return vendorId;
	}

	public int getProductId()
	{
		return productId;
	}
	public int getDeviceClass()
	{
		return deviceClass;
	}
	public int getSubClass()
	{
		return subClass;
	}
	public int getProtocol()
	{
		return protocol;
	}
	public String getVendorName()
	{
		return vendorName;
	}
	public String getSerialNumber()
	{
		return serialNumber;
	}
	public String getName()
	{
		return deviceName;
	}

	public int getType()
	{
		return busType;
	}

	public int getSubDeviceType()
	{
		return deviceType;
	}

	 /**
	 * It gives the handle of Device notified.
	 * WARNING: This device handle might be NULL. this is not eror value, some
	 * devices might not have device handle at all.
	 * The illegal device handle value is -1.
	 */
	 public int getHandle()
	 {
	 	return deviceHandle;
	 }

 }


