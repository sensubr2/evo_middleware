 /*  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  WiFi extension to STB
 *  Task/Module Name    :  Proj.com.nds.core.wifi
 *  File Name           :  WifiAccessPointFilterImpl.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 ******************************************************************************/
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

public class WifiAccessPointFilterImpl extends WifiAccessPointFilter {

	private int ssidMask;	

	protected WifiAccessPointFilterImpl() {
		this.ssidMask = SSID_MASK_NONE;		
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.core.wifi.WifiAccessPointFilter#filterScannedList(int)
	 */
	public void setSSIDFilterMask(int ssidMask) {
		
		if((ssidMask < SSID_MASK_NONE) || (ssidMask > (REMOVE_DUPLICATE_SSID_MASK | REMOVE_HIDDEN_SSID_MASK ))){
			throw new IllegalArgumentException();
		}
		this.ssidMask = ssidMask;
	}
	
	public int getSSIDFilterMask(){
		return this.ssidMask;
	}

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//