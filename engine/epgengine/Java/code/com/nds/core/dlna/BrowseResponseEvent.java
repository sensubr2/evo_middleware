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
 *  Task/Module Name    :  
 *  File Name           :  BrowseResponseEvent.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>BrowseResponseEvent</code> holds the results of the browse request
 * made. Browse response will be received from the navigator module.
 * </p>
 * 
 * <p>
 * <code>BrowseResponseEvent</code> object consists of <br>
 * request status, <br>
 * <code> HNDObjectList </code> results of the browse request, <br>
 * total number of objects requested by user.
 * </p>
 */

public class BrowseResponseEvent {
	/**
	 * Indicates that the Browse Request is successful.
	 */
	public static final int BROWSE_REQUEST_SUCCEEDED = 0;

	/**
	 * Indicates that the Browse Request operation failed.
	 */
	public static final int BROWSE_REQUEST_FAILED = 1;

	/**
	 * Indicates that the Browse Request is successful, but no results found.
	 */
	public static final int BROWSE_REQUEST_RESULT_EMPTY = 2;

	/*
	 * List of the container / item locators present in the Browse Result.
	 */
	private HNDObjectLocator[] hndObjLocatorList = null;

	/*
	 * List of HND Objects in Browse Result.
	 */
	private HNDObjectList hndObjList = null;

	/*
	 * Browse request status.
	 */
	private int requestStatus = BrowseResponseListener.BROWSE_REQUEST_FAILED;

	/*
	 * Total number of results available in the browsed container.
	 */
	private int totalResultsCount = 0;

	/*
	 * Number of Results fetched in Browse response.
	 */
	private int resultCount = 0;

	/*
	 * Number of Containers fetched in Browse response.
	 */
	private int numberOfContainers = 0;

	/*
	 * Number of Items fetched in Browse response.
	 */
	private int numberOfItems = 0;

	/*
	 * Request handle created for the Browse Request made.
	 */
	private int requestHandle = 0;

	/*
	 * Handle for this Device Browser.
	 */
	private int browserHandle = 0;

	/*
	 * Error ID denoting the error occurred in lower layer.
	 */
	private int errorId;

	/*
	 * Type of the Operation performed, which resulted in error.
	 */
	private int operationCode;

	protected BrowseResponseEvent() {
		// For restricting creation of object outside this package.
	}

	/**
	 * Constructor.
	 * 
	 * @param requestHandle
	 *            Request Handle created for the corresponding browse request.
	 * @param status
	 *            Status of the Browse Request
	 * @param resultCount
	 *            Count of the available results in Browse Response.
	 * @param errorId
	 *            Error ID given by Navigator
	 * @param operationCode
	 *            Operation Code of Error code given by Navigator
	 * @throws DLNAException
	 *             If Browse Request fails.
	 */
	protected BrowseResponseEvent(int slotIndex) throws DLNAException {

		natFillBrowseResponse(slotIndex);

		if (this.requestStatus == BrowseResponseListener.BROWSE_REQUEST_SUCCEEDED) {
			this.hndObjLocatorList = new HNDObjectLocator[resultCount];
			for (int i = 0; i < resultCount; i++) {
				this.hndObjLocatorList[i] = new HNDObjectLocator();
			}

			if (DLNAConstants.OK != natGetBrowseResponseData(slotIndex)) {
				natFreeBrowseResponseDataCache(slotIndex);
				throw new DLNAException(
						DLNAException.BROWSE_RESPONSE_NOT_AVAILABLE);
			}
			try {
				this.hndObjList = new HNDObjectList(slotIndex,
						this.hndObjLocatorList);
			} catch (IllegalArgumentException e) {
				natFreeBrowseResponseDataCache(slotIndex);
				throw new DLNAException(
						DLNAException.BROWSE_RESPONSE_NOT_AVAILABLE);
			}
		}
		natFreeBrowseResponseDataCache(slotIndex);
	}

	/**
	 * Method that returns the results of the browse request. Browse result
	 * contains a list of HND objects denoting containers and Items present on
	 * the browsed device.
	 * 
	 * @return HNDObjectList list of HND objects fetched by browse request.
	 * @throws DLNAException
	 */
	public HNDObjectList getHNDObjectList() throws DLNAException {
		if (this.hndObjList == null) {
			throw new DLNAException(DLNAException.BROWSE_RESPONSE_NOT_AVAILABLE);
		}
		return this.hndObjList;
	}

	/**
	 * Method that gives the status of browse request.
	 * 
	 * @return int status of browse request.
	 */
	public int getRequestStatus() {
		return this.requestStatus;
	}

	/**
	 * Method that gives the handle of the browse request, for which this
	 * response is received.
	 * 
	 * @return int Handle of the browse request.
	 */
	public int getRequestHandle() {
		return this.requestHandle;
	}

	/**
	 * Method that gives Total number of results available in the browsed
	 * container, for the browse request made.
	 * 
	 * @return int count of total results available in the browsed container.
	 */
	public int getTotalResultsCount() {
		return this.totalResultsCount;
	}

	/**
	 * Method that gives the number of results fetched in the browse response.
	 * 
	 * @return int count of items fetched in browse response.
	 */
	public int getResultCount() {
		return this.resultCount;
	}

	/**
	 * Method that gives the total number of containers found in the currently
	 * browsed container.
	 * 
	 * @return int - total number of containers.
	 */
	public int getNumberOfContainersPresent() {
		return this.numberOfContainers;
	}

	/**
	 * Method that gives the total number of items found in the currently
	 * browsed container.
	 * 
	 * @return int - total number of items.
	 */
	public int getNumberOfItemsPresent() {
		return this.numberOfItems;
	}

	/**
	 * Method to get the details of the Error occurred in system while
	 * performing a Browse operation. Error code object would be null, in case
	 * the status is not BROWSE_REQUEST_FAILED.
	 * 
	 * @return DLNAErrorCode Error code object.
	 */
	public DLNAErrorCode getErrorCode() {
		return new DLNAErrorCode(this.errorId, this.operationCode);
	}

	/* ** Native Functions ** */
	private native int natFillBrowseResponse(int slotIndex);

	private native int natGetBrowseResponseData(int slotIndex);

	private native int natFreeBrowseResponseDataCache(int slotIndex);
}
//[FEATURE_MEDIA_EXTENDER_END]//