/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  GPRS support on  STB 
 *  Task/Module Name    :  com.nds.core.epg.gprs
 *  File Name           :  BaseStationInfoImpl.java
 *  Author              :  
 *  Originated          :
 *  Description         :  Contains interface for Base Station Information
 ******************************************************************************/
package com.nds.core.epg.gprs;

import com.nds.epg.gprs.BaseStationInfo;

/**
 * Interface <code>BaseStationInfo</code> provides information of Base station .
 * 
 */
public class BaseStationInfoImpl implements BaseStationInfo {
	private int locationAreaCode;

	private int mobileCountryCode;

	private int cellIdentity;

	private int baseStationId;

	private int signalStrength;

	private int mobileNWCode;

	protected BaseStationInfoImpl() {
		this.locationAreaCode = 0;
		this.mobileCountryCode = 0;
		this.cellIdentity = 0;
		this.baseStationId = 0;
		this.signalStrength = 0;
		this.mobileNWCode = 0;
	}

	public int getLocationAreaCode() {
		return this.locationAreaCode;
	}

	public int getMobileCountryCode() {
		return this.mobileCountryCode;
	}

	public int getMobileNWCode() {
		return mobileNWCode;
	}

	public int getCellIdentity() {
		return cellIdentity;
	}

	public int getIdentityCode() {
		return baseStationId;
	}

	public int getSignalStrength() {
		return signalStrength;
	}
}