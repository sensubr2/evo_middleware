/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.AppBase
 *  File Name           :  Iterator.java
 *  Author              :  Ramaraj Bijur
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   preethin  $$Date:   Apr 25 2007 10:20:26  $
 *
 ******************************************************************************/

package com.nds.epg.appbase;

import java.util.NoSuchElementException;

/**
 * <p>
 * ListIterator interface describes the interface for navigating a list iterator
 * </p>
 * 
 * <p>
 * This interface will be extended by the several Applications classes.
 * </p>
 * 
 */
public interface ListIterator extends Iterator {
	/**
	 * Returns whether the list has a more elements or not w.r.t current index.
	 * 
	 * @return <code>true</code> if the list has a more elements.
	 */
	public boolean hasMoreElements();

	/**
	 * Returns whether the list has a previous element or not
	 * 
	 * @return <code>true</code> if the list has a previous element.
	 */
	public boolean hasPrevious();

	/**
	 * Returns the previous element in the <code>listIterator</code>.
	 * 
	 * @return previous <code>Object</code> from the list iterator.
	 * @throws NoSuchElementException if there is no such element
	 */
	public Object previous() throws NoSuchElementException;

	/**
	 * Returns whether the list has a next element or not
	 * 
	 * @return <code>true</code> if the list has a next element.
	 */
	public boolean hasNext();

	/**
	 * Returns the next element in the <code>listIterator</code>.
	 * 
	 * @return next <code>Object</code> from the list iterator.
	 * @throws NoSuchElementException if there is no such element.
	 */
	public Object next() throws NoSuchElementException;

	/**
	 * Removes the element at the current index
	 * 
	 * @throws UnsupportedOperationException
	 *             when the operation can not be performed
	 * @throws IllegalStateException
	 *             when the operation failed
	 */
	public void remove() throws UnsupportedOperationException,
			IllegalStateException;

	/**
	 * set the current index of the iterator.
	 * 
	 * @param index will be set it as the iterator current index.
	 * @throws IndexOutOfBoundsException if the index value is
	 * 							out of bounds
	 */
	public void setCurrentIndex(int index) throws IndexOutOfBoundsException;

	/**
	 * Gets the element pointed by the current index
	 * 
	 * @return Object at the current index
	 * @throws NoSuchElementException
	 *             if no Object exists at the current index
	 */
	public Object getCurrentElement() throws NoSuchElementException;

	/**
	 * Check to see if the list is empty
	 * 
	 * @return <code>true</code> if the list is empty
	 */
	public boolean isEmpty();
}