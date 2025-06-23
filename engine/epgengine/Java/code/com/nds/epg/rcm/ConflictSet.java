/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.rcm                                      *
 *  File Name           :  ConflictSet.java                                     *
 *  Author              :  SHIV KEDIA                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for various Conflict Set.                  *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.rcm;

/**
 * <p>
 * <code>ConflictSet</code> is an interface represents the items involved in
 * conflict. It could be a service or event item.<br>
 * Set indicate the list of conflict items which are suggested by resource
 * conflict manager and which are good enough to resolve the conflict using
 * {@link ConflictController#resolveConflict(int, ConflictSet)} . <br>
 * <code>ConflictSet</code> is an interface provides methods to get the list of
 * conflict items , type of set and target information.
 * </p>
 * 
 * @see <br>
 *      References :<br>
 *      ResourceConflictManager#createConflictController(java.util.Hashtable) <br>
 *      {@link ConflictController#getConflictSets(int)} <br>
 *      {@link ConflictActionListener} <br>
 *      {@link ConflictSetsRetrievalActionEvent#getConflictSets()} <br>
 *      {@link ConflictSet#ConflictItemList} <br> {@link ConflictItem} <br>
 *      {@link ConflictActionEvent#CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE}
 */

public interface ConflictSet {
	/**
	 * Set type which indicate that its carries the list of conflict items who
	 * are initiators.
	 */
	public static final int SET_TYPE_INITIATING = 1;
	/**
	 * Set type which indicate that its carries the list of conflict items who
	 * are sufficient to resolve the conflict.
	 */
	public static final int SET_TYPE_SUFFICIENT = 2;

	/**
	 * Method to get the type of SET.
	 * 
	 * @return setType : Type of set will be either {@link #SET_TYPE_INITIATING}
	 *         or {@link #SET_TYPE_SUFFICIENT}.
	 */
	public int getSetType();

	/**
	 * Method to get the list of conflict items involved in set.
	 * 
	 * @return conflictItemList : {@link ConflictItemList} object.
	 */

	public ConflictItemList getConflictItemList();

	/**
	 * Method to get the target information of set.
	 * 
	 * @return target : Target type from {@link PlannerParam.TargetType}.
	 */
	public int getTargetType();

	/**
	 * Method to get the target identifier of set.
	 * 
	 * @return target : {@link String} identifier object.
	 */
	public String getTargetIdentifier();

}
