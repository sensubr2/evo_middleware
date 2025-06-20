/* *******************************************************************************
 *           Copyright (c) 2014       : Cisco 						           	 *
 *                                                                             	 *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	 *
 *********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	 *
 * without whose prior written permission its contents must not be published,  	 *
 * adapted or reproduced in any form or disclosed or issued to any third party.	 *
 *********************************************************************************
 *                                                                             	 *
 *  Project Name        :  EPGEngine                                             *
 *  Task/Module Name    :  com.nds.epg.diagnostics								 *
 *  File Name           :  MediaGatewayDiagnostics							     *
 *  Author              :  Kunal Kishor		                                     *
 *  Originated          :									                  	 *
 *                                                                             	 *
 *  Description         :  This files contains the API's related to media gateway*
 *							diagnostics like, media gateway hosting status etc   *
 *                                                                             	 *
 *********************************************************************************/
package com.nds.epg.diagnostics;

/**
 * <code> MediaGatewayDiagnostics </code> Interface to get the diagnostic
 * information of the Media Gateway. </p>
 */
public interface MediaGatewayDiagnostics {

	/**
	 * Constant to indicate that the Media Gateway hosting status is unknown.
	 */
	public static final int HOSTING_STATUS_UNKNOWN = 0;

	/**
	 * Constant to indicate that the Media Gateway is hosting the CM and AVT
	 * services.
	 */

	public static final int HOSTING_STATUS_HOSTED = 1;

	/**
	 * Constant to indicate that the Media Gateway is not hosting the CM and AVT
	 * services.
	 */

	public static final int HOSTING_STATUS_NOT_HOSTED = 2;

	/**
	 * Constant to indicate that All Remotely connected clients.
	 */

	public static final int REMOTE_CLIENT_ALL = 1;

	/**
	 * Constant to indicate that Remotely connected STB
	 * clients.[MRDVR/IPClients]
	 */

	public static final int REMOTE_CLIENT_STB = 2;
	/**
	 * Constant to indicate that Remotely connected Companion device clients
	 */

	public static final int REMOTE_CLIENT_CD = 3;

	/**
	 * Constant to indicate that Remotely connected PC clients[Laptop/Computers]
	 */

	public static final int REMOTE_CLIENT_PC = 4;

	/**
	 * Provides application to find the media gateway is discoverable or not .
	 * 
	 * @return media gateway discoverable type. Type can be
	 *         {@link #HOSTING_STATUS_UNKNOWN}, {@link #HOSTING_STATUS_HOSTED} ,
	 *         {@link #HOSTING_STATUS_NOT_HOSTED}
	 */
	public abstract int getHostingStatus();

	/**
	 * Provides application with the list of clients connected from this server.
	 * 
	 * @param type
	 *            can be {@link #REMOTE_CLIENT_ALL},{@link #REMOTE_CLIENT_STB),
	 *            {@link #REMOTE_CLIENT_PC}, {@link #REMOTE_CLIENT_CD}
	 * @return list of MediaGatewayClientInfo objects if there is no client
	 *         connected Client list would be null
	 */
	public MediaGatewayClientInfo[] getRemoteClientInfo(int type);
}
