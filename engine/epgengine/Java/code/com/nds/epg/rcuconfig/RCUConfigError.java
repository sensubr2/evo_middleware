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
 *  File Name           :  RCUConfigError.java
 *  Author              :  smithaT
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/*
 * This class is used to provide the error ID and source
 */
public class RCUConfigError {
	/**
	 * Error source is unknown/undefined.
	 */
	public static final int ERROR_SOURCE_UNKNOWN = 0x00;

	/**
	 * Error source is DBUS.
	 */
	public static final int ERROR_SOURCE_DBUS = 0x01;

	/**
	 * Error source is service provider.
	 */
	public static final int ERROR_SOURCE_SERVICE_PROVIDER = 0x02;
	

	/**
	 * Error source {@link #ERROR_SOURCE_UNKNOWN} or {@link #ERROR_SOURCE_DBUS}
	 * or {@link #ERROR_SOURCE_SERVICE_PROVIDER}
	 */
	private int source;

	/**
	 * Extended error number defined by vendor
	 */
	private int id;
	
	/**
	 * Default Constructor
	 */
	public RCUConfigError(){
		this.source = ERROR_SOURCE_UNKNOWN;
		this.id = 0;
	}
	
	public RCUConfigError(int source, int id) {
		this.source = source;
		this.id = id;
	}

	/**
	 * Gets the extended error id defined by the vendor
	 * 
	 * @return extended error id for the exception
	 */
	public int getErrorId() {
		return id;
	}

	/**
	 * Gets the error source of the exception
	 * 
	 * @return error source for the exception
	 *      {@link #ERROR_SOURCE_UNKNOWN} or {@link #ERROR_SOURCE_DBUS} or
	 *      {@link #ERROR_SOURCE_SERVICE_PROVIDER}
	 */
	public int getErrorSource() {
		return source;
	}

}
