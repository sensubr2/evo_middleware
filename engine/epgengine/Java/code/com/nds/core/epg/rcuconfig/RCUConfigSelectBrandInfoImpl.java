/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.rcuconfig
 *  File Name           :  RCUConfigSelectBrandInfoImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.rcuconfig.RCUConfigSelectBrandInfo;

/**
 * <p>
 * <code>RCUConfigSelectBrandInfoImpl</code> class for implementation of the
 * <code>RCUConfigSelectBrandInfo</code> interface which was used to hold the
 * RCU config brand selection related information
 * </p>
 */
public class RCUConfigSelectBrandInfoImpl implements RCUConfigSelectBrandInfo {

	private int deviceType;
	private int brandListSupported;

	protected RCUConfigSelectBrandInfoImpl(final int deviceType, final int brandListSupported) {
		this.deviceType = deviceType;
		this.brandListSupported = brandListSupported;
	}

	public int getDeviceType() {
		return this.deviceType;
	}

	public int getBrandListTypeSupported() {
		return this.brandListSupported;
	}
}
