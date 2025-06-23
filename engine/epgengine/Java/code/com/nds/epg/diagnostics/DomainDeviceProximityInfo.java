/* **************************************************************************
 *  Copyright (c) 2014  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  ProximityControl
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  DomainDeviceProximityInfo.java
 *  Author              :  Abhoy Kumar Goyal
 *  Originated          :  
 *                         
 *  
 ******************************************************************************/
package com.nds.epg.diagnostics;

/**
 * The <code>DomainDeviceProximityInfo</code> interface provides methods to get
 * the diagnostics information related to domain device.
 */
public interface DomainDeviceProximityInfo {

	/**
	 * Constant to indicate that the test status is PASS.
	 */
	public static final int TEST_STATUS_PASS = 0;

	/**
	 * Constant to indicate that the test status is FAIL.
	 */
	public static final int TEST_STATUS_FAIL = 1;

	/**
	 * Constant to indicate that the test status is BAD TIMING.
	 */
	public static final int TEST_STATUS_BAD_TIMING = 2;

	/**
	 * This method returns the unique device id of the domain device.
	 * 
	 * @return deviceId
	 */
	public String getDeviceID();

	/**
	 * This method returns the time when the proximity check was last performed.
	 * 
	 * @return lastTestTime, number of seconds from 1st Jan 1970.
	 */
	public int getLastTestTime();

	/**
	 * This method returns the time when the proximity check was last performed
	 * successfully.
	 * 
	 * @return lastSuccessfulTestTime, number of seconds from 1st Jan 1970.
	 */
	public int getLastSuccessfulTestTime();

	/**
	 * This method returns the round trip time aka RTT for communicating with
	 * this device
	 * 
	 * @return lastRTT, number of milli seconds.
	 */
	public int getLastRTT();

	/**
	 * This method returns the status of last proximity check with this device.
	 * 
	 * @return lastTestStatus, {@link #TEST_STATUS_PASS} or
	 *         {@link #TEST_STATUS_FAIL} or {@link #TEST_STATUS_BAD_TIMING}
	 */
	public int getLastTestStatus();

	/**
	 * This method returns the extra diagnostics info for the peer device.
	 * 
	 * <p>
	 * <strong>NOTE: </strong>Extra information is completely for the technical
	 * personnel. Application need to parse it if required. If information is
	 * not present <b>NULL</b> will be returned.
	 * </p>
	 * 
	 * @return extraInfo
	 */
	public String getExtraInfo();
}
