/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ConflictActionEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for conflict control operations results.
 *
 ******************************************************************************/
package com.nds.epg.rcm;

/**
 * <code>ConflictActionEvent</code> is used to notify the result of conflict
 * actions performed using {@link ConflictController} object.
 * 
 * <p>
 * This interface have methods for application to get the conflict Action event
 * type which indicate the respective operation results event.
 * </p>
 * 
 * @see Other releveant methods,listenr and objects for uses.<br>
 *      {@link ResourceConflictManager#createConflictController(java.util.Hashtable)}
 * <br>
 *      {@link ConflictController#registerConflictActionListener(ConflictActionListener)}
 *      <p>
 *      1. For conflict check operations using
 *      {@link ConflictController#checkConflict()} event type will be
 *      {@link #CONFLICT_CHECK_ACTION_EVENT_TYPE} . <br>
 *      2. For conflict item retrieval operations using
 *      {@link ConflictController#getConflictItemList(int)} event type will be
 *      {@link #CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE} .<br>
 *      3. For conflict set retrieval operations using
 *      {@link ConflictController#getConflictSets(int)} event type will be
 *      {@link #CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE} .<br>
 *      4. For conflict test and resolve operations using
 *      {@link ConflictController#testConflictResolution(int, ConflictItem[])} ,
 *      {@link ConflictController#resolveConflict(int, ConflictItem[])} and
 *      {@link ConflictController#resolveConflict(int, ConflictSet)} event type
 *      will be {@link #CONFLICT_RESOLUTION_ACTION_EVENT_TYPE} .<br>
 *      </p>
 *      ConflictActionListener
 */

public interface ConflictActionEvent {
	
	/**
	 * Constant indicate the event type is check action event
	 * {@link ConflictCheckActionEvent}.
	 */
	public static final int CONFLICT_CHECK_ACTION_EVENT_TYPE = 1;
	/**
	 * Constant indicate the event type is items retrieval action event
	 * {@link ConflictItemsRetrievalActionEvent}.
	 */
	public static final int CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE = 2;
	/**
	 * Constant indicate the event type is set retrieval action event
	 * {@link ConflictSetsRetrievalActionEvent}.
	 */
	public static final int CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE = 3;
	/**
	 * Constant indicate the event type is conflict test or resolve action event
	 * {@link ConflictResolutionActionEvent}.
	 */
	public static final int CONFLICT_RESOLUTION_ACTION_EVENT_TYPE = 4;
	/**
	 * Constant indicate the action performed on {@link ConflictController} is
	 * success.
	 */
	public static final int CONFLICT_ACTION_STATUS_SUCCESS = 0;
	/**
	 * Constant indicate the action performed on {@link ConflictController} is
	 * failure.
	 */
	public static final int CONFLICT_ACTION_STATUS_FAILS = 1;

	/**
	 * Method to get the conflict action event type.
	 * 
	 * @return eventType : One of value from
	 *         {@link #CONFLICT_CHECK_ACTION_EVENT_TYPE} ,<br>
	 *         {@link #CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE} ,<br>
	 *         {@link #CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE} ,<br>
	 *         {@link #CONFLICT_RESOLUTION_ACTION_EVENT_TYPE} <br>
	 * 
	 */
	public int getEventType();

	/**
	 * Method to get the conflict action status which was performed on
	 * {@link ConflictController}.
	 * 
	 * @return status : Status of action will be either
	 *         {@link #CONFLICT_ACTION_STATUS_SUCCESS} or
	 *         {@link #CONFLICT_ACTION_STATUS_FAILS}.
	 * 
	 */
	public int getConflicActionStatus();

	/**
	 * Method to get the RequestTag associated with the response.
	 * 
	 * @return requestTag : which is in form of integer.
	 * 
	 */
	public int getRequestTag();
}
