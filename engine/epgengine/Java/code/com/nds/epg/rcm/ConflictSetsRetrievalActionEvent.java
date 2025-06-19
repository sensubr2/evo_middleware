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
 *  File Name           :  ConflictSetsRetrievalActionEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for conflict sets retrievals operation notification.
 *
 ******************************************************************************/
package com.nds.epg.rcm;

/**
 * <code>ConflictSetsRetrievalActionEvent</code> is used to notify the conflict
 * sets retrieval query result notification to application.
 * <p>
 * This interface have methods for application to get the conflict sets.
 * </p>
 * 
 * @see <br>
 *      Referances : <br>
 *      ResourceConflictManager#createConflictController(java.util.Hashtable)} <br>
 *      {@link ConflictActionListenerListener} <br>
 *      {@link ConflictController#getConflictSets(int)} <br>
 *      {@link ConflictSetsRetrievalActionEvent#getConflictSets()} <br>
 *      {@link ConflictSet} <br> {@link ConflictSet#getConflictItemList()} <br>
 *      {@link ConflictItemList} <br> {@link ConflictItem}
 */

public interface ConflictSetsRetrievalActionEvent extends ConflictActionEvent {
	/**
	 * Method to get the array of conflict sets or suggestion. Each set carry a
	 * list of conflict items with set type.
	 * 
	 * @return sets : An array of {@link ConflictSet} objects.
	 */
	public ConflictSet[] getConflictSets();

}
