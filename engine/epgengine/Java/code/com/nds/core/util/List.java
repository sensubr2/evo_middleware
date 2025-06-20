/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.util									*
 *  File Name           :  DVBServiceList.java                 					*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   surendras  $$Date:   Apr 26 2006 18:35:40  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.util;


/**
 * <p>
 * <code>List</code> is an ordered collection and provides
 * <code>ListIterator</code> for bidirectional. access in List.
 * </p>
 * 
 */
public interface List {

	/**
	 * Return the number of elements present in the List.
	 * 
	 * @return the number of elements in this list.
	 */
	public int size();

	/**
	 * Returns true if this list contains no elements.
	 * 
	 * @return <code>true</code> if the list is empty
	 */
	public boolean isEmpty();

	/**
	 * Returns the <code>listIterator</code> to navigate in List.
	 * 
	 * @return <code>ListIterator</code> of the elements in this list.
	 * 
	 */
	public ListIterator listIterator();

	/**
	 * Returns a list iterator of the elements in this list, starting at the
	 * specified position in this list. The specified index indicates the first
	 * element that would be returned by an initial call to the next method
	 * 
	 * @return <code>ListIterator</code> of the elements in this list,
	 *         starting at the specified position in this list. .
	 * 
	 * @throws IndexOutOfBoundsException
	 *             if the index is out of range (index < 0 || index >= size()).
	 */
	public ListIterator listIterator(int index)
			throws IndexOutOfBoundsException;

	/**
	 * Gets the object pointed by the index
	 * 
	 * @return Object at the index
	 * @throws IndexOutOfBoundsException
	 *             if the index is out of range (index < 0 || index >= size()).
	 */

	public Object get(int index) throws IndexOutOfBoundsException;

	/**
	 * Method to check whether the object is present in the list.
	 *
	 * @return
	 *     <code>true</code> if this list contains the specified element.
	 *     <code>false</code> if this list does not contain the specified element.
	 */
	public boolean contains(Object object);

	/**
	 * Method to destroy the list. Once this function is called then Application
	 * should not use the List object for any further query.
	 */
	public void destroy();

	/**
	 * Method to append the specified object to the end of this list.
	 *
	 * @param     object to be added
	 *
	 * @return
	 *        <code>true</code> if the object is added
	 *        <code>false</code> if the object could not be added
	 *
	 * @throws UnsupportedOperationException.
	 *             if the add method is not supported by the list.
	 * 
	 */
	public boolean add(Object object);

	/**
	 * Method to insert the specified object at the specified position in the
	 * list. Shifts the object currently at that position (if any) and any
	 * subsequent elements.
	 *
	 * @param
	 *        index    the position in the list to insert the object.
	 *        object   the object to be added.
	 *
	 * @throws UnsupportedOperationException.
	 *             if the add method is not supported by the list.
	 */
	public void add(int index, Object object);

	/**
	 * Method to replace the object at the specified position in this list with
	 * the specified object.
	 *
	 * @param
	 *        index    position at which the object should be inserted.
	 *        object   object to be inserted in this list.
	 *
	 * @return
	 *         object    object inserted in the list.
	 *
	 * @throws UnsupportedOperationException.
	 *             if the set method is not supported by the list.
	 */
	public Object set(int index, Object object);

	/**
	 * Method to remove the object at the specified position in this
	 * list.Shifts any subsequent elements to the left in the list(subtracts one
	 * from their indices). Returns the element that was removed from the list.
	 *
	 * @param
	 *        index    position of the object which should be removed.
	 *
	 * @return
	 *         object    object removed from the list.
	 *
	 * @throws UnsupportedOperationException.
	 *             if the remove method is not supported by the list.
	 */
	public Object remove(int index);

	/**
	 * Method to removes the specified object from the list.
	 *
	 * @param
	 *        object   object to be removed from the list.
	 *
	 * @return
	 *        <code>true</code> if the object was removed.
	 *        <code>false</code> if the object could not be removed.
	 * @throws UnsupportedOperationException.
	 *             if the remove method is not supported by the list.
	 */
	public boolean remove(Object object);

	/**
	 * Method to removes all the object from the list.
	 *
	 * @return
	 *        <code>true</code> if all the objects were removed from the list.
	 *        <code>false</code> if the objects could not be removed from the list.
	 *
	 * @throws UnsupportedOperationException.
	 *             if the removeAll method is not supported by the list.
	 */
	public boolean removeAll();
}
