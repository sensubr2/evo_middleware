//[FEATURE_IP_SUPPORT_START]//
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
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  Server info List from provisioning Info
 *  File Name           :  ServerInfoImpl.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  SHIV KEDIA
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *
 ******************************************************************************/

package com.nds.core.ip;

import java.net.MalformedURLException;
import java.net.URL;

/**
 * Class <code>ServerInfo</code> Gives the Methods to get the deiffernet
 * servers information.
 *
 * The EPG engine will notify OCT event to the Application through OCT update
 * listener , once the OCT packet is acquired for the first time or whenever a
 * new version OCT packet is received. The application will use
 * getServerInfoList interface of IPManager Class for Server Information.Inside
 * that we are returing a ServerInfo list. The member object of that list will
 * be objects of serverInfo class.<br>
 * This interface is used to obtain Server parameters .The Application should
 * refresh server information on the arrival of new OCT event by using the
 * ServerInfo interfaces.
 *
 */

class ServerInfoImpl implements ServerInfo {

	private ServerStatusHandler serverStatusHandler;

	/**
	 * Parameter protocl will have the protocl type for the requested server
	 * like HTTP, OQTP, FTP etc.
	 */
	private String protocol;

	/**
	 * Parameter HostName will have the server name for the requested server
	 * like www.nds.com .
	 */
	private String hostName;

	/**
	 * Parameter userInfo will have the server information for the requested
	 * server like package names , pages name ect (ex# \vod\asset).
	 */

	private String userInfo;

	/**
	 * Parameter serverIPAddress will have the IP address for the requested server
	 */
	private String serverIPAddress;

	/**
	 * Parameter timeOut will have the server timeout period for the requested
	 * server
	 */
	private int timeOut;

	/**
	 * Parameter retries will have the server retries value for the requested
	 * server
	 */
	private int retries;

	/**
	 * Parameter portNumber will have the server port number for the requested
	 * server like port number 80 for HTTP , 21 for FTP etc.
	 */
	private int portNumber;


	/**
	 * Public Constructor for ServerInfoImpl
	 */
	protected ServerInfoImpl() {
		this.serverStatusHandler = null;
		this.protocol = null;
		this.hostName = null;
		this.userInfo = null;
		this.serverIPAddress = null;
		this.timeOut = -1;
		this.retries = -1;
		this.portNumber = -1;
	}

	/**
	 * Gives the Server Name (i.e: www.nds.com)
	 *
	 * @throws IPException
	 *             If Server Name for requested type is not available.
	 * @return a string, that contains server name for the requested server
	 *         type.
	 */
	public String getName() throws IPException {

		if (this.hostName == null) {
			throw new IPException(IPException.SERVER_NAME_NOT_AVAILABLE);
		}
		return this.hostName;
	}

	/**
	 * Gives the server protocol string for the request server.
	 *
	 * @throws IPException
	 *             If protocol type is not available.
	 * @return a string, that contains server protocol type for the requested
	 *         server. {Like for OIG it will be either OQTP / TFTP}
	 */
	public String getProtocol() throws IPException {
		if (this.protocol == null) {
			throw new IPException(
					IPException.SERVER_PROTOCOL_TYPE_NOT_AVAILABLE);
		}
		return this.protocol;
	}

	/**
	 * Gives the port number for the request server.
	 *
	 * @throws IPException
	 *             If port number is not available.
	 * @return a int, that contains server port number for the requested server.
	 */
	public int getPortNumber() throws IPException {
		if (this.portNumber < 0) {
			throw new IPException(IPException.SERVER_PORT_NUMBER_NOT_AVAILABLE);
		}
		return this.portNumber;
	}

	/**
	 * Gives the user info part of the request server {ex# package name etc.}.
	 *
	 * @throws IPException
	 *             If user info is not available.
	 * @return a string, that contains suser information for the requested
	 *         server.
	 */
	public String getUserInfo() throws IPException {
		if (this.userInfo == null) {
			throw new IPException(
					IPException.SERVER_NAME_USER_INFO_NOT_AVAILABLE);
		}
		return this.userInfo;
	}

	/**
	 * Gives the URL for the request server , only If the all the information
	 * for an URL is avaliable.
	 *
	 * @throws IPException
	 *             If URL is not available.
	 * @exception MalformedURLException
	 *                If the string specifies an unknown protocol.
	 * @return a URL object of java.net package, that contains server URL for
	 *         the requested server.(ex# http://java.sun.com/index.html)
	 */
	public URL getURL() throws IPException, MalformedURLException {

		if ((protocol == null) || (hostName == null) || (portNumber < 0)) {
			throw new IPException(IPException.SERVER_URL_NOT_AVAILABLE);

		}
		String urlString = protocol + "://" + hostName + ":" + portNumber;

		if (userInfo != null) {
			urlString = urlString + userInfo;
		}
		return new URL(urlString);
	}

	/**
	 * Gives the server information (timeout) byte depending on the type that is
	 * in
	 * {@link com.nds.core.ip.IPManager#getServerInfoList(int serverInfoType)}by
	 * the user.
	 *
	 * @throws IPException
	 *             If timeout is not available.
	 * @return a int that contains timeout of request for the requested server
	 *         type.
	 */
	public int getTimeout() throws IPException {

		if (this.timeOut < 0) {
			throw new IPException(IPException.SERVER_TIMEOUT_NOT_AVAILABLE);
		}
		return this.timeOut;
	}

	/**
	 * Gives the server information (retries) byte depending on the type that is
	 * in
	 * {@link com.nds.core.ip.IPManager#getServerInfoList(int serverInfoType)}by
	 * the user.
	 *
	 * @throws IPException
	 *             If retries value is not available.
	 * @return a int that contains retries of request for the requested server
	 *         type.
	 */
	public int getRetries() throws IPException {
		if (this.retries < 0) {
			throw new IPException(IPException.SERVER_RETRIES_NOT_AVAILABLE);
		}
		return this.retries;
	}

	/**
	 * Gives the IP address of the requested server
	 *
	 * @throws IPException
	 * 				If the IP address of the server is not available.
	 * @return a string that contains the IP address of the server.
	 */
	public String getIPAddress() throws IPException {
		if (this.serverIPAddress == null) {
			throw new IPException(IPException.SERVER_IP_ADDRESS_NOT_AVAILABLE);
		}
		return this.serverIPAddress;
	}

	public void queryServerStatus(ServerStatusListener listener) {
		if (null != listener && null == this.serverStatusHandler) {
			this.serverStatusHandler = new ServerStatusHandler(listener);
			this.serverStatusHandler.install();
			natEnquireServerStatus();
		}
	}

	public void stopServerStatusQuery() {
		if (null != this.serverStatusHandler) {
			this.serverStatusHandler.unInstall();
			this.serverStatusHandler = null;
		}
	}

	private class ServerStatusHandler {
		private ServerStatusListener serverStatusListener;

		private boolean installed;

		/**
		 * first method of this class which will be invoked by native
		 */
		public void serverStatus(int status) {
			// send notification to Application
			this.serverStatusListener.serverStatus((byte) status);
			unInstall();
		}

		/**
		 * Constructor
		 *
		 * @param srvStatListener
		 */
		ServerStatusHandler(ServerStatusListener serverStatusListener) {
			this.serverStatusListener = serverStatusListener;
			this.installed = false;
		}

		/**
		 * Registration method of ServerStatusListener with native
		 */
		void install() {
			if (!this.installed)
				{
				natAddServerStatusListener(this);
					this.installed = true;
				}
		}

		/**
		 * De-Registration method of ServerStatusListener with native
		 */
		void unInstall() {
			if (this.installed) {
				natRemoveServerStatusListener(this);
				this.installed = false;
			}
		}
	}

	private native void natAddServerStatusListener(
			ServerStatusHandler srvStatHandler);

	private native void natRemoveServerStatusListener(
			ServerStatusHandler srvStatHandler);

	private native void natEnquireServerStatus();
}
//[FEATURE_IP_SUPPORT_END]//

