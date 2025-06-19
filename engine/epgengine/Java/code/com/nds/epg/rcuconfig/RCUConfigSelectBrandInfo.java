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
 *  File Name           :  RCUConfigSelectBrandInfo.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/**
 * <p>
 * <code>RCUConfigSelectBrandInfo</code> interface used to hold the RCU Config
 * brand info available
 * </p>
 */
public interface RCUConfigSelectBrandInfo {

	/**
	 * Method to get the device type sets with the object.
	 * 
	 * @return deviceType one of {@link RCUConfigManager#DEVICE_TYPE_TV} or
	 *         {@link RCUConfigManager#DEVICE_TYPE_AMP}
	 */
	public int getDeviceType();

	/**
	 * Method to get the brand list type supported.
	 * 
	 * @return brandListType mask can be any of the following. <br>
	 *         {@link RCUConfigManager#BRAND_LIST_TYPE_POPULAR} or
	 *         {@link RCUConfigManager#BRAND_LIST_TYPE_OTHER}
	 */
	public int getBrandListTypeSupported();
}
