/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si										*
 *  File Name           :  SIQueryStatus.java                   				*
 *  Author              :  Dipankar Dey                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Generic SI Query Status object    					*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 * 																				*
 * 																				*
 *  																			*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si;

/**
 * This class gives the status & the query handle for any type of SI query
 * request. Object of this type can be created in two different ways in
 * different scenarios. The scenarios are, on calling sendSIQuery of SIManager
 * and through SIQueryListener callback. Query handle is identifier for a
 * perticular transaction, which can be used to compare the requests and retrive
 * the response. The query handle will always be non-zero in case, the request
 * is going to be processed latter.
 */
public class SIQueryStatus {
	/**
	 * Query status synchronous. This constant indicates that the SI Query
	 * retrival will happen synchronously.
	 */
	public static final int OK = 0;

	/**
	 * Query status asynchronous. This constant indicates that the SI Query
	 * retrival will happen asynchronously.
	 */
	public static final int PENDING = 1;

	/**
	 * Query status is ERROR. This constant indicates that the request made by
	 * the application has failed.
	 */
	public static final int ERROR = -1;

	/**
	 * Query handle
	 */
	public int queryHandle;

	/**
	 * Status of the query.
	 */
	public int status;

	public SIQueryStatus() {
		// Empty constructor
	}

	public SIQueryStatus(int queryHandle, int status) {
		this.queryHandle = queryHandle;
		this.status = status;
	}
}
