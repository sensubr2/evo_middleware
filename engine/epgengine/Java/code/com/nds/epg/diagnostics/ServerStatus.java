/* ******************************************************************************
 *			 Copyright (c) 2006 	  : NDS - News Digital Systems				*
 *																				*
 *			  P R O P R I E T A R Y 	  C O N F I D E N T I A L				*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.		*
 * without whose prior written permission its contents must not be published,	*
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *																				*
 *	Project Name		:  VMEngine 											*
 *	Task/Module Name	 :	com.nds.epg.diagnostics 							 *
 *	File Name			 :	ServerStatus.java								 *
 *	Author			 :	Vijay Prakash								 *
 *	Originated		 :														 *
 *																			 *
 *	Description 	 :	Server status object								 *
 *					 :														 *
 *																			 *
 ********************************************************************************/

package com.nds.epg.diagnostics;

/**
 * This class gives the status of the server, whether it is running or not.
 */
public class ServerStatus {
	/**
	 * Constant to indicate the Server status that the server is running.
	 */
	public static final int SERVER_STATUS_RUNNING = 1;

	/**
	 * Constant to indicate the Server status that the server is not running.
	 */
	public static final int SERVER_STATUS_NOT_RUNNING = 2;

	/**
	 * Running Status of the Server.
	 */
	private int runningStatus;

	public ServerStatus() {
		// Empty constructor
	}

	public ServerStatus(int status) {
		this.runningStatus = status;
	}

	/**
	 * This method gives the running status of the server.
	 *
	 * @return int - Running status
	 */

	public int getRunningStatus() {
		return this.runningStatus;
	}
}
