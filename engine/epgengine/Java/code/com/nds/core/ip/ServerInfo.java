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
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :
 *  File Name           :  ServerInfo.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  SHIV KEDIA
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *
 ******************************************************************************/

package com.nds.core.ip;

import java.net.URL;
import java.net.MalformedURLException;

/**
 * <p>
 * A <code>ServerInfo</code> class provides methods for getting information about
 * different servers like OIG,SRM ect.
 * <p>
 * The application shall use IPManager.getServerInfoList() method for retrieving
 * server information. It returns a ServerInfo list, which is a collection of
 * ServerInfo instances.
 *
 * The application shall register for OCT events throught the OCT update
 * listener. The event is triggered when the OCT packet is acquired for the
 * first time or whenever a new version is received.
 *
 * <p>
 * The application should query for updated server information on receipt of OCT
 * events.
 *
 * The ServiceInfo provides interfaces to query parameters like protocol type,
 * port number, server name etc.
 * <p>
 * The application will be notified with OCT event through OCT update listener
 * The EPG engine will notify OCT event to the Application through OCT update
 * listener , once the OCT packet is acquired for the first time or whenever a
 * new version OCT packet is received. The application will use
 * getServerInfoList interface of IPManager Class for Server Information.Inside
 * that we are returing a ServerInfo list. The member object of that list will
 * be objects of serverInfo class.<br>
 * This interface is used to obtain Server parameters like (port number ,
 * protocol type, ServerName etc.).
 * <br>
 */
public interface ServerInfo {

	/**
	 * Gives the Server Name (E.g. www.nds.com )
	 *
	 * @throws IPException
	 *             If name is not available for the server.
	 * @return a string, that contains server name for the requested server
	 *         type.
	 */
	public String getName() throws IPException;

	/**
	 * Gives the server protocol string for the request server.
	 *
	 * @throws IPException
	 *             If protocol type is not available.
	 * @return a string, that contains server protocol type for the requested
	 *         server. {Like for OIG it will be either OQTP / TFTP}
	 */
	public String getProtocol() throws IPException;

	/**
	 * Gives the port number for the request server.
	 *
	 * @throws IPException
	 *             If port number is not available.
	 * @return a int, that contains server port number for the requested server.
	 */
	public int getPortNumber() throws IPException;

	/**
	 * Gives the user info part of the request server {E.g. package name etc.}.
	 *
	 * @throws IPException
	 *             If user info is not available.
	 * @return a string, that contains suser information for the requested
	 *         server.
	 */
	public String getUserInfo() throws IPException;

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
	public int getTimeout() throws IPException;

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
	public int getRetries() throws IPException;

	/**
	 * Gives the URL for the request server , only If the all the information
	 * for an URL is avaliable(i.e Protocoltye + Server Name + Port + Package
	 * Name).
	 *
	 * @throws IPException
	 *             If URL is not available.
	 * @return a URL object of java.net package, that contains server URL for
	 *         the requested server.
	 */
	public URL getURL() throws IPException, MalformedURLException;

	/**
	 * Method to get the server status. This method is asynchronous in nature.
	 * Call to this method returns a request id, which will be usefull for
	 * application to manage multiple server status request.
	 *
	 * @param listener -
	 *            listener, through which application will be notified about the
	 *            server status.
	 */
	public void queryServerStatus(ServerStatusListener listener);

	/**
	 * Method to stop the ongoing server status enquiry
	 *
	 */
	public void stopServerStatusQuery();

	/**
	 * Method to get the IP Address of the requested server. This method will
	 * return an IP address string only if FQDN is available with middleware.
	 *
	 * @throws IPException
	 *             If IP Address of the server is not available.
	 * @return A string that contains IP Address of the requested server.
	 * @see {@link #getName()} can be used to get the name of requested server.
	 */
	public String getIPAddress() throws IPException;
}



