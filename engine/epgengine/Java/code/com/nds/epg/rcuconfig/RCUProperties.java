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
 *  Task/Module Name    :  com.nds.epg.rcuconfig
 *  File Name           :  RCUData.java
 *  Author              :  RCUProperties Pandian
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/**
 * <p>
 * <code>RCUProperties</code> data class which holds the remote properties.
 * </p>
 */
public class RCUProperties {
	private String volumeLockedDevice;
	private String tvCodesetName;
	private String ampCodesetName;
	
	/**
	 * Method to get the volume locked device
	 * 
	 * @return the volumeLockedDevice
	 */
	public String getVolumeLockedDevice() {
		return volumeLockedDevice;
	}
	/**
	 * Method to get the tv codeset name used in the remote
	 * 
	 * @return the tvCodesetName
	 */
	public String getTvCodesetName() {
		return tvCodesetName;
	}
	/**
	 * Method to get the amp codeset name used in the remote
	 * 
	 * @return the ampCodesetName
	 */
	public String getAmpCodesetName() {
		return ampCodesetName;
	}	
}

