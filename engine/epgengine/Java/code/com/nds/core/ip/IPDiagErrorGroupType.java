/* ****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L 
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name		:  
 *  Task/Module Name	:  Proj.com.nds.epg.ip
 *  File Name			:  IPDiagErrorGroupType.java
 *  Author				:  SHIV KEDIA
 *  Originated			:
 *  Description			: Contains all the IPDiagnostics error group Types
 *
 *
 ******************************************************************************/

package com.nds.core.ip;

/**
 * <br>
 * Interface representing the various diagnostics errors grouped into different
 * error group categories. The following constants list selects the error group
 * of interest.</br>
 */
public interface IPDiagErrorGroupType {

	/* The below Constants are Directly mapped to CORE enum exposed to Engine */
	/**
	 * Constats for the diagnostics Error Group Type
	 */
	/**
	 * OCT Acquisition error codes group Type
	 */
	public static final int OCT_ACQUISITION = 0;

	/**
	 * CONF_DOC Acquisition error codes group Type
	 */
	public static final int CONF_DOC_ACQUISITION = 1;

	/**
	 * Localisation error codes group Type
	 */
	public static final int LOCALISATION = 2;

	/**
	 * OIG server error codes group Type
	 */
	public static final int OIG = 3;

	/**
	 * service group id acquisition error codes group Type
	 */
	public static final int SERVICE_GROUP_ID_ACQUISITION = 4;

	/**
	 * secure gateway communication error codes group Type
	 */
	public static final int SGW_COMM = 5;

	/**
	 * XTV server communication error codes group Type
	 */
	public static final int XTVS_COMM = 6;

	/**
	 * SRM server communication error codes group Type
	 */
	public static final int SRM_COMM = 7;

	/**
	 * VOD server communication error codes group Type
	 */
	public static final int VOD_SERVER_COMM = 8;

	/**
	 * VOD general error codes group Type
	 */
	public static final int VOD_GENERAL = 9;

	/**
	 * Network communication error codes group Type
	 */
	public static final int NETWORK_COMM = 10;

	/**
	 * Last error code occured at lower layer
	 */
	public static final int LAST_ERROR_CODE = 11;

	/**
	 * HTTP error codes group Type
	 */
	public static final int HTTP_GENERAL = 12;

	/**
	 * RTSP error code group Type
	 */
	public static final int RTSP_GENERAL = 13;	
}
