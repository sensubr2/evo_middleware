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
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.core.util
 *  File Name           :  CustomList.java
 *  Author              :  Kannan Muthu
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/ 

package com.nds.core.util;


/**
 *
 * <p>
 * <code>CustomList</code> interface which has various methods to provides 
 * additional functionality on the List
 * </p>
 * 
 */

public interface CustomList extends List {

	/**
	 * Method to mark a particular item in the list.
	 * 
	 * @param index
	 *          Index of the item which has to be marked in the list.
	 * 
	 * @throws IndexOutOfBoundsException
	 *          if the index is out of range (index < 0 || index >= size()).
	 * 
	 * @return 	True if item is marked successfully else false.
	 *
	 * @constrains
	 *			1. The service list should not be a sorted list
	 *			2. If it is the generic list then it should not has fav filter
	 */
	public boolean mark(int index) throws IndexOutOfBoundsException;

	/**
	 * Method to mark all the items in the list.
	 * 
	 * @return Number of items marked.
	 *
	 * @constrains
	 *			1. The service list should not be a sorted list
	 *			2. If it is the generic list then it should not has fav filter
	 */
	public int markAll();

	/**
	 * Method to clear mark flag for a particular item in the list.
	 * 
	 * @param index
	 *          Index of the item for which mark flag has to be cleared in the
	 *          list.
	 * 
	 * @throws IndexOutOfBoundsException
	 *          if the index is out of range (index < 0 || index >= size()).
	 * 
	 * @return 	True if flag is cleared successfully else false.
	 *
	 * @constrains
	 *			1. The service list should not be a sorted list
	 *			2. If it is the generic list then it should not has fav filter	 
	 */
	public boolean clear(int index) throws IndexOutOfBoundsException;

	/**
	 * Method to clear mark flag for all items in the list.
	 * 
	 * @return Number of items cleared.
	 *
	 * @constrains
	 *			1. The service list should not be a sorted list
	 *			2. If it is the generic list then it should not has fav filter	 
	 */
	public int clearAll();

	/**
	 * Method to remove marked items in the list.
	 * 
	 * @return  Number of items removed.
	 *
	 * @throws  UnsupportedOperationException
	 *			This exception will be thrown when the service list as
	 *			read only list
	 *
	 * @constrains
	 *			1. The service list should not be a sorted list
	 */
	public int removeAllMarked() throws UnsupportedOperationException;

	/**
	 * Method to find the marked status in the list
	 * 
	 * @param index
	 *			Index of the item to get the mark state
	 *
	 * @throws IndexOutOfBoundsException
	 *			if the index is out of range (index < 0 || index >= size()).
	 *
	 * @return the status as either marked or unmarked
	 */
	public boolean isMark(int index) throws IndexOutOfBoundsException;
}
