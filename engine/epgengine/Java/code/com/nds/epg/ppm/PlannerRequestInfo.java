/* **************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerRequestInfo.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all Planner Request input information.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

import java.util.Hashtable;

/**
 * <code>PlannerRequestInfo</code> defines interfaces to set request parameters
 * corresponding to which response is expected.
 * 
 * <p>
 * <strong>For Example: </strong>
 * <p>
 * <strong> If application are interested in book an event for record on network
 * disk. then they need to set the below fields: </strong>
 * 
 * <pre>
 * PlannerManager pManager = PlannerManager.getInstance();
 * 
 * Hashtable reqTable = new Hashtable();
 * 
 * PlannerRequestInfo requestInfo = pManager
 * 		.createPlannerRequestInfo(PlannerRequestType.BOOK);
 * 
 * // Set target type NPVR
 * reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(
 * 		PlannerParam.TargetType.NETWORK_PVR));
 * 
 * // Set booking properties
 * reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE), new Integer(
 * 		PlannerParam.BookingType.RECORD));
 * reqTable.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
 * 		new Integer(PlannerParam.BookingRecurrence.SINGLE));
 * reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
 * 		new Integer(PlannerParam.BookingStrategy.SCHEDULE));
 * 
 * // Set content (bookable content)
 * reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLoc);
 * 
 * // Create request
 * requestInfo.setRequestParams(hashTable);
 * PlannerRequest plannerRequest = pManager.createPlannerRequest(requestInfo);
 * 
 * // Execute Request
 * plannerRequest.registerPlannerRequestListener(listener);
 * plannerRequest.send();
 * 
 * </pre>
 * 
 * <strong> If application are interested to delete an event from NPVR planner
 * then they need to set the below fields: </strong>
 * 
 * <pre>
 * PlannerManager pManager = PlannerManager.getInstance();
 * 
 * Hashtable reqTable = new Hashtable();
 * 
 * PlannerRequestInfo requestInfo = pManager
 * 		.createPlannerRequestInfo(PlannerRequestType.CANCEL);
 * 
 * // Set target type NPVR
 * reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(
 * 		PlannerParam.TargetType.NETWORK_PVR));
 * 
 * // Set Cancellation type
 * reqTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
 * 		new Integer(PlannerParam.BookingCancellationType.DELETE_ITEM));
 * 
 * // Set content (content that belongs to NPVR planner)
 * reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), npvrPlannerEvent);
 * 
 * // Create request
 * requestInfo.setRequestParams(hashTable);
 * PlannerRequest plannerRequest = pManager.createPlannerRequest(requestInfo);
 * 
 * // Execute Request
 * plannerRequest.registerPlannerRequestListener(listener);
 * plannerRequest.send();
 * 
 * // On request execution, listener will be notified with PlannerResponseEvent, with
 * // status of the request
 * </pre>
 * 
 * <strong> If application are interested update properties of a planner item,
 * say KEEP flag then they need to set the below fields: </strong>
 * 
 * <pre>
 * PlannerManager pManager = PlannerManager.getInstance();
 * 
 * Hashtable reqTable = new Hashtable();
 * 
 * PlannerRequestInfo requestInfo = pManager
 * 		.createPlannerRequestInfo(PlannerRequestType.UPDATE);
 * 
 * // Set target type NPVR
 * reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(
 * 		PlannerParam.TargetType.NETWORK_PVR));
 * 
 * // Set KEEP property
 * reqTable.put(new Integer(PlannerRequestParamType.KEEP_OPTION), 
 *				new Boolean(true));
 * 
 * // Set content (content that belongs to NPVR planner)
 * reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), npvrPlannerEvent);
 * 
 * // Create request
 * requestInfo.setRequestParams(hashTable);
 * PlannerRequest plannerRequest = pManager.createPlannerRequest(requestInfo);
 * 
 * // Execute Request
 * plannerRequest.registerPlannerRequestListener(listener);
 * plannerRequest.send();
 * 
 * // On request execution, listener will be notified with PlannerResponseEvent, with
 * // status of the request
 * </pre>
 * <p>
 * 
 * @see PlannerRequest
 * @see PlannerRequestParamType
 */
public interface PlannerRequestInfo {

	/**
	 * Method to set the request parameters for planner request. This parameters
	 * varies based on planner request type.
	 * 
	 * <p>
	 * Application will provide an array of hash table required for this planner
	 * request type. Each hash table item will be a set of
	 * <code><PlannerRequestParamType, Object></code> where
	 * {@link PlannerRequestParamType} provides the constants for input
	 * parameters and {@link Object} provides the corresponding data.
	 * </p>
	 * In case of similar planner operation on multiple contents, application
	 * shall pass each content and its parameters in one hash table.
	 * 
	 * @param reqDataTable
	 *            Request data tables corresponding to planner request type i.e.
	 *            {@link Hashtable}
	 * 
	 * @throws IllegalArgumentException
	 *             If multiple hash table are passed for an planner operation
	 *             which not support the same.[Example: Multiple booking
	 *             operation.] Or If input parameter is null Or If any of the
	 *             element in hash table array is null.
	 */
	public void setRequestParams(Hashtable[] reqDataTable);

	/**
	 * Method to set the request parameters for planner request. This parameters
	 * varies based on planner request type.
	 * 
	 * <p>
	 * Application will provide a hash table required for this planner request
	 * type. The hash table item will be a set of
	 * <code><PlannerRequestParamType, Object></code> where
	 * {@link PlannerRequestParamType} provides the constants for input
	 * parameters and {@link Object} provides the corresponding data.
	 * </p>
	 * 
	 * @param reqDataTable
	 *            Request data table corresponding to planner request type i.e.
	 *            {@link Hashtable}
	 * @throws IllegalArgumentException
	 *             If input parameter is null / parameter values are incorrect.
	 */
	public void setRequestParams(Hashtable reqDataTable);

	/**
	 * Method to get the planner request type set in this object.
	 * 
	 * @return the requestType, could be anyone from {@link PlannerRequestType}.
	 */
	public int getRequestType();

	/**
	 * Method to get the request parameters set in this object by a previous
	 * call to {@link #setRequestParams(Hashtable[])} method.
	 * 
	 * @return the reqDataTable array, {@link Hashtable}
	 */
	public Hashtable[] getRequestParams();

}
