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
 *  File Name           :  RCUConfigBrandInfoImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.rcuconfig.RCUConfigBrandInfo;

/**
 * <p>
 * <code>RCUConfigBrandInfoImpl</code> class for implementation of the
 * <code>RCUConfigBrandInfo</code> interface which was used to hold the brand
 * related information
 * </p>
 */
public class RCUConfigBrandInfoImpl implements RCUConfigBrandInfo {

	private String brandName;
	private int identifier;

	protected RCUConfigBrandInfoImpl() {
		this.brandName = null;
		this.identifier = 0;
	}

	public String getBrandName() {
		return brandName;
	}
}
