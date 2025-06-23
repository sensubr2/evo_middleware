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
 *  File Name           :  ConflictItemList.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  List interface for all items which are involved in conflict.
 *
 ******************************************************************************/
package com.nds.epg.rcm;

import com.nds.core.util.List;

/**
 * <code>ConflictItemList</code> is a interface for all conflict item list. <br>
 * As ConflictItemList list will have Conflict Item {@link ConflictItem}objects
 * which could be internally having a service locator or event locator object.
 * 
 * 
 * @see <br>
 *      References : <br>
 *      {@link ResourceConflictManager#createConflictController(java.util.Hashtable)}
 * <br> {@link ConflictController#getConflictSets(int)} <br>
 *      {@link ConflictSetsRetrievalActionEvent#getConflictSets()} <br>
 *      {@link ConflictSet#getConflictItemList()} <br>
 * <br>
 * 
 *      {@link ConflictController#getConflictItemList(int)} <br>
 *      {@link ConflictItemsRetrievalActionEvent#getConflictItemList()}
 */
public interface ConflictItemList extends List {
}
