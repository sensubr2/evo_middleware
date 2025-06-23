/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG Engine                                           *
 *  Task/Module Name    :  com.nds.core.ip								    	*
 *  File Name           :  ServerStatusListener.java  							*
 *  Author              :  Dipanakr Dey                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with new config file acquire 		*
 *  					   notification	          								*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.ip;

/**
 * <br>
 * The interface <CODE>ServerStatusListener</CODE> provices the
 * notification to application about the server status.
 */
public interface ServerStatusListener {
	
	/**
	 * Server status not connected.
	 */
	public static final byte SERVER_STATUS_NOT_CONNECTED = 0;

	/**
	 * Server status booting.
	 */
	public static final byte SERVER_STATUS_BOOTING = 1;

	/**
	 * Server status connected.
	 */
	public static final byte SERVER_STATUS_CONNECTED = 2;

	/**
	 * Server status shutting down.
	 */
	public static final byte SERVER_STATUS_SHUTTING_DOWN = 3;

	/**
	 * Notify method by which application will get to know about the server
	 * status.
	 * 
	 * @param status -
	 *            Server status
	 */
	public void serverStatus(byte status);
}
