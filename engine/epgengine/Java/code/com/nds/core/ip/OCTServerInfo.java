/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG Engine                                           *
 *  Task/Module Name    :  com.nds.core.ip										*
 *  File Name           :  OCTServerInfo.java                     			    *
 *  Author              :  basavantak                                       	*
 *                                                                             	*
 *  Description         :  Interface to get server info stored in NVRAM.    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/
 
package com.nds.core.ip;

/**
 * Interface <CODE>OCTServerInfo</CODE>, provides server/host information.
 * Application can use this interface to query for server information.
 * (PAS, OIG, SNTP). Engine will read the host information from NVRAM and give
 * it back to application.
 * 
 * The instance of this interface can be acquired from
 * com.nds.core.ip.IPManager#getOCTServerInfo().
 */
public interface OCTServerInfo {

	/**
	 * OIG Server
	 */
	public static final int SERVER_TYPE_OIG = 0;
	/**
	 * PAS Server
	 */
	public static final int SERVER_TYPE_PAS = 1;
	/**
	 * SNTP Server
	 */
	public static final int SERVER_TYPE_SNTP = 2;

	/**
	 * CMDC Server
	 */
	public static final int SERVER_TYPE_CMDC = 3;

	/**
	 * Secure Gateway Server
	 */
	public static final int SERVER_TYPE_SCGW = 4;

	public static final int SERVER_TYPE_INVALID = 5;

    /**
     * Method to get oct server address. The supported server types are OIG, PAS,
     * SNTP.
     * 
     * @return server address requested.Concatenated host name and port number
     * 	       string separated by a colon.
     */
    public String getServerURI();

     /**
     * Method to get oct server name. The supported server types are OIG, PAS,
     * SNTP.
     * 
     * @return server name requested.
     */

    public String getServerName();

    /**
     * Method to get oct server address. The supported server types are OIG, PAS,
     * SNTP.
     * 
     * @return port number requested.
     */

    public String getPortNumber();
}

