/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  SACStatus.java
 *  Author              :  Bharathi S
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.videoguard;

/**
 * <code>SACStatus</code> provides an interface to get the current SAC status of
 * the STB.
 */

public interface SACStatus {

	/**
	 * SAC Status mentioning that the STB is registered successfully using SAC.
	 */
	public static final int SAC_STATUS_SUCCESS = 0;

	/**
	 * SAC Status mentioning the reason for SAC failure is - User credentials
	 * are not setup in the head-end.
	 */
	public static final int SAC_STATUS_USER_CREDENTIALS_ERROR = 1;

	/**
	 * SAC Status mentioning the reason for SAC failure is - STB isn't able to
	 * connect to secure gateway.
	 */
	public static final int SAC_STATUS_COMMUNICATION_ERROR = 2;

	/**
	 * SAC Status mentioning the reason for SAC failure is - STB chip ID is not
	 * understood by the head end.
	 */
	public static final int SAC_STATUS_INVALID_CREDENTIALS_ERROR = 3;

	/**
	 * SAC Status mentioning the reason for SAC failure is - head-end does not
	 * understand the STB identity.
	 */
	public static final int SAC_STATUS_SECURITY_ERROR = 4;

	/**
	 * SAC Status mentioning the reason for SAC failure is - an internal device
	 * problem
	 */
	public static final int SAC_STATUS_DEVICE_PROBLEM_ERROR = 5;

	/**
	 * SAC Status mentioning the reason for SAC failure is - the maximum limit
	 * for the number of devices associated within a domain has been reached
	 */
	public static final int SAC_STATUS_DEVICE_LIMIT_EXCEEDED = 6;

	/**
	 * SAC Status mentioning the reason for SAC failure is - DRM can't get
	 * information from the server because server is down.
	 */
	public static final int SAC_STATUS_SERVER_ERROR = 7;

	/**
	 * SAC Status mentioning the reason for the SAC failure is -
	 * Session can't be established without the security device,
	 * which is not found or malfunctioning
	 */
	public static final int SAC_STATUS_SEC_DEVICE_ERROR = 8;

	/**
	 * SAC Status mentioning that the SAC has failed due to
	 * response wasn't received in the required time
	 */
	public static final int SAC_STATUS_TIMEOUT_ERROR = 9;

	/**
	 * SAC Status mentioning that the SAC has failed due to
	 * not enough resources for this session to function properly
	 */
	public static final int SAC_STATUS_OUT_OF_RESOURCES = 10;

	/**
	 * SAC Status mentioning that the SAC has failed due to
	 * server is busy
	 */
	public static final int SAC_STATUS_SERVER_BUSY = 11;

	/**
	 * SAC Status mentioning that the SAC is not activated
	 */
	public static final int SAC_STATUS_CHECK_ACTIVATION = 12;

	/**
	 * SAC Status mentioning that the SAC has failed due to network connection
	 */
	public static final int SAC_STATUS_NETWORK_ERROR = 13;

	/**
	 * SAC Status mentioning that the SAC has failed due to an unknown error
	 */
	public static final int SAC_STATUS_UNKNOWN_ERROR = 14;

	/**
	 * Gets the current SAC status of the STB.
	 *
	 * @return one of the SAC status:
	 */
	public int getStatus();

	/**
	 * Gets the default String with the associated SAC Status. <br>
	 * Usage: This can be used for the default display of the SAC status in
	 * diagnostics or to get the default VideoGuard message text for the OSD.
	 *
	 * @return String
	 */
	public String getText()throws VideoGuardException;
}
