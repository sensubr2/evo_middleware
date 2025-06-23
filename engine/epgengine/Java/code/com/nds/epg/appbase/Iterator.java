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
 *  $Revision:   1.3  $$Author:   preethin  $$Date:   Apr 25 2007 10:28:14  $
 *
 ******************************************************************************/

package com.nds.epg.appbase;

import java.util.NoSuchElementException;

/**
 * <p>
 * Iterator interface describes the interface for navigating through an iterator
 * </p>
 * <p>
 * An iterator for lists that allows the programmer to traverse the list in
 * either direction, modify the list during iteration, and obtain the iterator's
 * current position in the list. A ListIterator has no current element; its
 * cursor position always lies between the element that would be returned by a
 * call to previous() and the element that would be returned by a call to
 * next(). In a list of length n, there are n+1 valid index values, from 0 to n,
 * inclusive.
 * </p> 
 * <PRE>
 *
 *         Element(0)   Element(1)   Element(2)   ... Element(n)   
 *       ^            ^            ^            ^               ^
 * Index: 0            1            2            3               n+1
 *
 * </PRE>
 * <p>
 * Note that the remove() and set(Object) methods are not defined in terms of
 * the cursor position; they are defined to operate on the last element returned
 * by a call to next() or previous().
 * </p>
 * <p>
 * This interface will be extended by the ListIterator, MosaicIterator etc.
 * </p>
 */
public interface Iterator {
	/**
	 * Return the number of elements defined in the iterator.
	 * 
	 * @return the number of elements defined in the iterator.
	 */
	public int size();

	/**
	 * Returns the index of current element in the iterator.
	 * 
	 * @return index of the current element. The index will be start from 0 to
	 *         size-1.
	 */
	public int getCurrentIndex();

	/**
	 * Get the <code>Object</code> from the current index in the iterator.
	 * 
	 * @param index
	 *            of the iterator object.
	 * @return Object from the current iterator.
	 * @throws NoSuchElementException
	 *             when the index is out of bounds.
	 */
	public Object elementAt(int index) throws NoSuchElementException;
}