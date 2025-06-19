/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :  
 *  File Name           :  DLNAConstants.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * Interface to provide the constants used DLNA package.
 */

public interface DLNAConstants {

	/**
	 * Constant to indicate error in DLNA package.
	 */
	public static final int ERROR = -1;

	/**
	 * Constant to indicate success in DLNA package.
	 */
	public static final int OK = 0;

	/**
	 * Invalid Session Handle
	 */
	public static final int INVALID_HANDLE = 0;

	/**
	 * Invalid Index
	 */
	public static final int INVALID_INDEX = 0xFFFF;

	/**
	 * Invalid ID
	 */
	public static final int INVALID_ID = -1;

	/**
	 * Domain ID unavailable
	 */
	public static final int DOMAIN_ID_UNAVAILABLE = -100;
}
//[FEATURE_MEDIA_EXTENDER_END]//