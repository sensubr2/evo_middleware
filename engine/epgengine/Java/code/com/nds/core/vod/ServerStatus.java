/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VOD over IP
 *  Task/Module Name    :  Session
 *  File Name           :  ServerStatus.java
 *  Author              :  SHIV KEDIA
 *
 ******************************************************************************/

package com.nds.core.vod;

/**
 * <P>
 * The <CODE>ServerStatus</CODE> object is passed into callback method of the
 * <CODE>SessionListener </CODE> to convey further details of the server
 * status. The object can be used to indetify the status of server as respective
 * client is doing the ping to respective server periodically. When the <CODE>ServerStatus</CODE>
 * is conveyed with <CODE>notifyServerStatus()</CODE> then method <CODE>getStatus()</CODE>
 * can be invoked to get the ping status of server of respective server type.
 * <CODE>getServerType()</CODE>.
 * </P>
 */

public class ServerStatus {

	/**
	 * Code to indicate that ping to respective server is success. Method <CODE>getServerType()
	 * can be used to get the server Type.
	 */
	public static final int PING_SUCCESS = 0;

	/**
	 * An error code to signal that a ping to SRM server is failed. Middleware
	 * will interanlly keep on pinging the SRM server to check the server alive
	 * status. Incase ping fails middleware RTSP client will notify this code
	 * once retries are over.
	 */
	public static final int SRM_SERVER_PING_TIMEOUT = 1;

	/**
	 * An error code to signal that a ping to VOD server is failed. Middleware
	 * will interanlly keep on pinging the VOD server to check the server alive
	 * status. Incase ping fails middleware RTSP client will notify this code
	 * once retries are over.
	 */
	public static final int VOD_SERVER_PING_TIMEOUT = 2;

	/**
	 * Code to indicate the type of server is SRM.
	 */
	public static final int SERVER_TYPE_SRM = 0;

	/**
	 * Code to indicate the type of server is VOD.
	 */
	public static final int SERVER_TYPE_VOD = 1;

	// /////////////////////////////////////////
	// private members of the class ////
	// /////////////////////////////////////////

	private int serverType;

	private int serverStatus;

	private int errorGroupCode = -1;

	/**
	 * Constructor
	 */
	protected ServerStatus() {
		/* Default constructor */
	}

	/**
	 * Used to retrieve the error groupcode assosiated with this server status .
	 * Incase ping to VOD/SRM server fails , below method can be used to get the
	 * error group code which can be used further to get the exact error code.
	 * 
	 * @return int - error group code. Returned Error group codes can be any one
	 *         of the following:
	 *         </P>
	 *         OCT_ACQUISITION = 0,
	 *         </P>
	 *         CONF_DOC_ACQUISITION = 1,
	 *         </P>
	 *         LOCALISATION = 2,
	 *         </P>
	 *         OIG =3 ,
	 *         </P>
	 *         SERVICE_GROUP_ID_ACQUISITION = 4,
	 *         </P>
	 *         SGW_COMM = 5,
	 *         </P>
	 *         XTVS_COMM = 6 ,
	 *         </P>
	 *         SRM_COMM = 7,
	 *         </P>
	 *         VOD_SERVER_COMM =8,
	 *         </P>
	 *         VOD_GENERAL = 9,
	 *         </P>
	 *         NETWORK_COMM = 10
	 *         </P>
	 *         Returns -1 if the error code couldn't be categorized.
	 *         </P>
	 *         These error codes reflect the assigned group codes in middleware
	 *         header file. Incase ping to server is SUCESS than application
	 *         will get -1 as return value as there is no error.
	 */
	public int getErrorGroup() {
		return errorGroupCode;
	}

	/**
	 * Gets the Server type.
	 * 
	 * @return server type . {@link SERVER_TYPE_SRM} or {@link SERVER_TYPE_VOD}
	 * 
	 */
	public int getServerType() {
		return serverType;
	}

	/**
	 * Get the status of server.
	 * 
	 * @return {@link #PING_SUCESS}or{@link #SRM_SERVER_PING_TIMEOUT}or
	 *         {@link #VOD_SERVER_PING_TIMEOUT}. In case of SRM/VOD ping time
	 *         out application can use {@link #getErrorGroup()}
	 */
	public int getStatus() {
		return serverStatus;
	}
}