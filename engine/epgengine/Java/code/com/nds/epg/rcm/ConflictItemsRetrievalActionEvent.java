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
 *  File Name           :  ConflictItemsRetrievalActionEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for conflict items retrievals operation notification.
 *
 ******************************************************************************/
package com.nds.epg.rcm;

/**
 * <code>ConflictItemsRetrievalActionEvent</code> is used to notify the conflict
 * item retrieval query result notification to application. <br>
 * This interface have methods for application to get the conflict items list.
 * 
 * @see <br>
 *      References : <br>
 *      ResourceConflictManager#createConflictController(java.util.Hashtable) <br>
 *      {@link ConflictController#getConflictItemList(int)} <br>
 *      {@link ConflictActionListener} <br>
 *      {@link ConflictActionEvent#CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE} <br>
 *      {@link ConflictItem}
 */

public interface ConflictItemsRetrievalActionEvent extends ConflictActionEvent {
	/**
	 * Method to get the list of conflict items involve in conflict.
	 * 
	 * @return list : {@link ConflictItemList} object.
	 */
	public ConflictItemList getConflictItemList();

}
