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
 *  Task/Module Name    :  com.nds.core.epg.diagnostics                 				*
 *  File Name           :  NetworkDeviceInfoImpl.java  	   		    		*
 *  Author              :  Goutam Hegde                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  NetworkDeviceInfoImpl class					    *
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

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.NetworkDeviceInfo;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.UsbModemConfigParams;

/**
 * The implementation of <code> UsbDongleConfigParams</code> abstract class.
 */

public class NetworkDeviceInfoImpl implements NetworkDeviceInfo {

	private UsbModemConfigParams modemConfigParams;
	private int nwDeviceType;
	private int usbSubDevType;
	private boolean deviceActiveStatus;

	public NetworkDeviceInfoImpl() throws DiagnosticsException {

		this.modemConfigParams = new UsbModemConfigParamsImpl();
		this.nwDeviceType = NetworkDeviceInfo.NW_DEV_TYPE_NONE;
		this.usbSubDevType = NetworkDeviceInfo.USB_DONGLE_SUB_TYPE_NONE;
		this.deviceActiveStatus = false;

		if (natGetNetworkDeviceInfo() == JNI.ERROR) {
			throw new DiagnosticsException(0);
		}
	}

	public int getNetworkDeviceType() {

		return this.nwDeviceType;
	}

	public boolean isNetworkDeviceActive() {

		return this.deviceActiveStatus;
	}

	public int getUsbDongleSubDeviceType() {

		return (this.getNetworkDeviceType() == NetworkDeviceInfo.NW_DEV_TYPE_USB_DONGLE) ? this.usbSubDevType
				: NetworkDeviceInfo.USB_DONGLE_SUB_TYPE_NONE;
	}

	public UsbModemConfigParams getUsbModemConfigParams() {

		return (this.getNetworkDeviceType() == NetworkDeviceInfo.NW_DEV_TYPE_USB_DONGLE) ? this.modemConfigParams
				: null;
	}

	private native int natGetNetworkDeviceInfo();
}
