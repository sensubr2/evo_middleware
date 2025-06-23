/* *******************************************************************************
 *           Copyright (c) 2014       : Cisco                                    *
 *                                                                               *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L                *
 *********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.         *
 * without whose prior written permission its contents must not be published,    *
 * adapted or reproduced in any form or disclosed or issued to any third party.  *
 *********************************************************************************
 *                                                                               *
 *  Project Name        :  EPGEngine                                             *
 *  Task/Module Name    :  com.nds.epg.diagnostics                               *
 *  File Name           :  ServerDiagnostics                                 *
 *  Author              :  Vijay Prakash                                             *
 *  Originated          :                                                        *
 *                                                                               *
 *  Description         :  This file contains the API's related to Server  *
 *                               diagnostics, like Server Health status etc.   *
 *                                                                                           *
 *********************************************************************************/
package com.nds.epg.diagnostics;

/**
 * <code> ServerDiagnostics </code> Interface to get the diagnostic information
 * of the Server, like CMDC & HEP servers. </p>
 */
public interface ServerDiagnostics {

	public int SERVER_TYPE_CMDC = 1;

	public int INVALID_REQ_HANDLE = -1;

	/**
	 * Sends a request to server for fetching the Server Running Status. It
	 * would be fetched asynchronously and notified to JEPG using
	 * {@link com.nds.epg.diagnostics.ServerStatusListener}.
	 *
	 * Note: Only one request can be made at a time. Previous request shall be
	 * cancelled in order to issue a new request with a different listener.
	 *
	 * @param statusListener
	 *            {@link com.nds.epg.diagnostics.ServerStatusListener}
	 *
	 * @return int - Request Handle
	 *
	 * @throws DiagnosticsException
	 *             , if unable to request Server Status. Possible if 1. An
	 *             active request is still pending for response.
	 */
	public int requestServerStatus(ServerStatusListener statusListener)
			throws DiagnosticsException;

	/**
	 * Cancels the Server Running Status Request sent previously.
	 * 
	 * Note: No action would be taken if 
	 * 		1. request Handle is invalid 
	 * 		2. Response had already been notified to Application.
	 *
	 * @param reqHandle  
	 * 			- int Request Handle of the request to be cancelled.
	 */
	public void cancelServerStatusRequest(int reqHandle);

}
