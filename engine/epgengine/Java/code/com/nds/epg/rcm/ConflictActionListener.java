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
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ConflictActionListener.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Listener Interface class for Conflict operations.
 *
 ******************************************************************************/
package com.nds.epg.rcm;

/**
 * <p>
 * <code>ConflictActionListener</code> is an interface which notifies all the
 * conflict actions like check,list,test and resolve conflicts operation
 * results. Application shall expect the respective sub class event of
 * <code>ConflictActionListener</code> based on the operation/action performed
 * over {@link ConflictController}object.
 * </p>
 * 
 * @see Other releveant methods,listenr and objects for uses.<br>
 *      {@link ResourceConflictManager#createConflictController(java.util.Hashtable)}
 * <br>
 *      <p>
 *      Below operation expect <code>ConflictActionListener</code> to be
 *      register with {@link ConflictController} using
 *      {@link ConflictController#registerConflictActionListener(ConflictListener)}
 *      before their invocations.<br>
 *      {@linkConflictController#checkConflict()} <br>
 *      {@link ConflictController#getConflictItemList(int)} <br>
 *      {@link ConflictController#getConflictSets(int)} <br>
 *      {@link ConflictController#testConflictResolution(int, ConflictItem[])} <br>
 *      {@link ConflictController#resolveConflict(int, ConflictItem[])} <br>
 *      {@link ConflictController#resolveConflict(int, ConflictSet)} <br>
 *      </p>
 *      <p>
 *      Below are the possible action events.<br>
 *      {@link ConflictCheckActionEvent} <br>
 *      {@link ConflictItemsRetrievalActionEvent} <br>
 *      {@link ConflictSetsRetrievalActionEvent} <br>
 *      {@link ConflictResolutionActionEvent} <br>
 *      </p>
 */
public interface ConflictActionListener {

	/**
	 * Method invoked as the result of conflict action performed over
	 * {@link ConflictController} object.
	 * 
	 * @param actionEvent
	 *            : Event object which contains the action results.<br>
	 *            1. For Conflict check operations it will be
	 *            {@link ConflictCheckActionEvent} .<br>
	 *            2. For Conflict Items retrieval operations it will be
	 *            {@link ConflictItemsRetrievalActionEvent} .<br>
	 *            3. For Conflict sets retrieval operations it will be
	 *            {@link ConflictSetsRetrievalActionEvent} .<br>
	 *            4. For Conflict test and resolution operations it will be
	 *            {@link ConflictResolutionActionEvent} .<br>
	 * 
	 */

	public void onConflictActionNotification(ConflictActionEvent actionEvent);
}
