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
 *  Task/Module Name    :  com.nds.core.device.swupgrade
 *  File Name           :  SoftwareUpdateErrorInfo.java
 *  Author              :  
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * This class is responsible to provide the reason's of software update failure
 */
public interface SoftwareUpdateErrorInfo {

	/**
	 * This constant represent invalid failure/error reason
	 */
	public static final int REASON_INVALID = -1;

	/**
	 * This constant represents the software update has failed due to timeout
	 */
	public static final int REASON_TIMEOUT = 0;

	/**
	 * This constant represents the software update has failed due to the target version less than actual device version
	 */
	public static final int REASON_TARGET_VERSION_LESS = 1;

	/**
	 * This constant represents the software update has failed due to the target version equal to the actual device version
	 */
	public static final int REASON_TARGET_VERSION_EQUAL = 2;

	/**
	 * This constant represents the software update has failed due to internal
	 * error
	 */
	public static final int REASON_INTERNAL = 3;

	/**
	 * This method provides the reason for the software update failure
	 * 
	 * @return ErrorReason The expected error reason's can be anyone of the
	 *         following
	 *         <ol>
	 *         <li>{@link SoftwareUpdateErrorInfo#REASON_INVALID}</li>
	 *         <li>{@link SoftwareUpdateErrorInfo#REASON_TIMEOUT}</li>
	 *         <li>{@link SoftwareUpdateErrorInfo#REASON_TARGET_VERSION_LESS}</li>
	 *         <li>{@link SoftwareUpdateErrorInfo#REASON_TARGET_VERSION_EQUAL}</li>
	 *         <li>{@link SoftwareUpdateErrorInfo#REASON_INTERNAL}</li>
	 *         </ol>
	 */
	public int getErrorReason();

	/**
	 * This method provides error id representing the software update failure
	 * 
	 * @return Error ID
	 */
	public int getErrorId();

	/**
	 * This method provides error description representing the software update
	 * failure
	 * 
	 * @return Error Description
	 */
	public String getErrorDescription();
}
