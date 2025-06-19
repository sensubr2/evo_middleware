/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Interface
 *  Task/Module Name    :  com.nds.epg.system.hd
 *  File Name           :  HDMIEventListener.Java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system.hd;
/**
 * <code>HDCPEventListener</code> interface provides to the application the
 * different events related to the HDCP connection status. The application
 * needs to register a callback for receiving these notifications
 * 
 */
public interface HDCPEventListener {

	public static final int HDCP_AUTHENTICATE_ERROR= 0;

	public static final int HDCP_OK= 1;

	public static final int HDCP_RX_NO_HDCP_SUPPORT= 2;

	public static final int HDCP_RX_BKSV_ERROR= 3;

	public static final int HDCP_RX_BKSV_REVOKED= 4;

	public static final int HDCP_TX_AKSV_ERROR= 5;

	public static final int HDCP_REPEATER_AUTHENTICATE_ERROR = 6;

	public static final int HDCP_LINK_FAILURE = 7;

	public static final int HDCP_RX_DEVICES_EXCEEDED = 8;

	public static final int	HDCP_REPEATER_DEPTH_EXCEEDED = 9;

	public static final int	HDCP_NOT_ENOUGH_MEM = 10;

	public static final int	HDCP_NO_AUTHENTICATED_LINK = 11;

	public static final int	HDCP_REPEATER_FIFO_NOT_READY = 12;

	public static final int	HDCP_DISABLED = 13;

	public static final int	HDCP_AUTHENTICATION_IN_PROGRESS = 14;

	public static final int HDCP_NO_RX_ATTACHED = 15;

	public static final int HDCP_TX_LOW_VALUE_CONTENT = 16;

	public static final int HDCP_KNOWN_HDCP_CAP_RX = 17;

	public static final int HDCP_EXCHANGE_KM = 18;

	public static final int HDCP_LOCALITY_CHECK = 19;

	public static final int HDCP_EXCHANGE_KS = 20;

	public static final int HDCP_TEST_FOR_REPEATER = 21;

	public static final int HDCP_AUTHENTICATED = 22;

	public static final int HDCP_WAIT_FOR_RX_ID_LIST = 23;

	public static final int HDCP_VERIFY_RX_ID_LIST = 24;

	public static final int HDCP_SEND_RX_ID_LIST_ACK = 25;

	public static final int HDCP_CSM = 26;

	public static final int	HDCP_STATUS_UNKNOWN = 255;


	/**
	 * Application's derived implementation of this method will be called when a
	 * new HDCP event occurs
	 * 
	 * @param status Indicates the status of the HDCP.
	 */
	public void HDCPStatus(int status);
}





	 
