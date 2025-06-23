//[FEATURE_MEDIA_EXTENDER_START]//
/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :com.nds.core.dlna
 *  File Name           :  DLNAPlayListQueryResponse.java
 *  Author              :
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.dlna;

/**
 *
 * <p>
 * <code>DLNAPlayListQueryResponse</code> provides the response
 * for the playlist query that application has made.
 * </p>
 */

public class DLNAPlayListQueryResponse{

	/**
	 * Status to indicate that the query is succeeded.
	 */
	public static final int QUERY_STATUS_OK = 0;
	
	/**
	 * Status to indicate that the query is failed due to some internal / server
	 * error.
	 */
	public static final int QUERY_STATUS_NOT_OK = 1;
	
	/* QUERY_STATUS_ASYNC will never be given to Application. */
	/* public static final int QUERY_STATUS_ASYNC = 2; */

	/**
	 * Status to indicate that the query is failed due to invalid parameters
	 * passed to UPNP.
	 */
	public static final int QUERY_STATUS_INVALID_PARAMS = 3;

	private int queryStatus;
	private int totalCount;
	private int objectIndex;

	protected DLNAPlayListQueryResponse(){
		/* Default Constructor */
	}

	protected DLNAPlayListQueryResponse(int queryStatus, int totalCount, int objectIndex){
		this.totalCount = totalCount;
		this.objectIndex = objectIndex;
		this.queryStatus = queryStatus;
	}

	/**
	 * Method to get the status of the data query made.
	 * 
	 * @return int - Query status. It would be any of {@link #QUERY_STATUS_OK},
	 *         {@link #QUERY_STATUS_NOT_OK} or
	 *         {@link #QUERY_STATUS_INVALID_PARAMS}, as the query status.
	 */
	public int getQueryStatus(){
		return queryStatus;
	}

	/**
	* Method to get the total number of items in the playlist created.
	*/
	public int getTotalCount(){
		return totalCount;
	}

	/**
	* Method to get the index of the reference object, through which this playlist
	* was created, in the playlist.
	*/
	public int getObjectIndex(){
		return objectIndex;
	}

}
//[FEATURE_MEDIA_EXTENDER_END]//
