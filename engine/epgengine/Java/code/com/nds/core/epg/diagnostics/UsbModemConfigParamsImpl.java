/* ******************************************************************************
 *           Copyright (c) 2014       :     Cisco                             	*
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
 *  File Name           :  UsbModemConfigParamsImpl.java  	   		    		*
 *  Author              :  Goutam Hegde                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  UsbModemConfigParamsImpl class					    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.diagnostics;

import com.nds.epg.diagnostics.UsbModemConfigParams;

/**
 * The implementation of <code> UsbModemConfigParams</code> abstract class.
 */

public class UsbModemConfigParamsImpl implements UsbModemConfigParams {
	
	private String accessPointName;
	private String password;
	private String userName;
	private String dialString;
	private int vendorId;
	private int productId;
	
	public UsbModemConfigParamsImpl() {
		
		this.accessPointName = null;
		this.password = null;
		this.userName = null;
		this.dialString = null;
		this.vendorId = UsbModemConfigParams.INVALID_VENDOR_ID;
		this.productId = UsbModemConfigParams.INVALID_PRODUCT_ID;
	}
	
	public int getVendorId() {
		return this.vendorId;
	}
	
	public int getProductId() {
		return this.productId;
	}
	
	public String getAPN() {
		return this.accessPointName;
	}
	
	public String getUserName() {
		return this.userName;
	}
	
	public String getPassword() {
		return this.password;
	}
	
	public String getDialString() {
		return this.dialString;
	}
}