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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.util
 *  File Name           :  ListIterator.java
 *  Author              :  SHIV KEDIA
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
     * Returns true if this list iterator has more elements when
     * traversing the list in the reverse direction. 
     *
     * @return true if the list iterator has more elements when
     *	       traversing the list in the reverse direction.
     */
    boolean hasPrevious();

    /**
     * Retrieves the previous element in the list.  This method may be called
     * repeatedly to iterate through the list backwards, or intermixed with
     * calls to next() to go back and forth.
     * Alternating calls to next()and previous() will return the same
     * element repeatedly.
     *
     * @return the previous element in the list.
     * @exception NoSuchElementException if the iteration has no previous
     *            element.
     */
    Object previous();

    /**
     * Gets the index of the element that would be returned by a subsequent
     * call to next(). (Returns list size if the list iterator is at the
     * end of the list.)
     *
     * @return the index of the element that would be returned by a subsequent
     * 	       call to next(), or list size if list iterator is at end
     *	       of list.
     */
    int nextIndex();

    /**
     * Gets the index of the element that would be returned by a subsequent
     * call to previous().(Returns -1 if the list iterator is at the
     * beginning of the list.)
     * @return the index of the element that would be returned by a subsequent
     * 	       call to previous(), or -1 if list iterator is at
     *	       beginning of list.
     */
    int previousIndex();

	/**
	 * Gets the index of current element in the iterator.
	 *
	 * @return index of the current element. The index will range from 0 to
	 *         size-1.
	 */
	int getCurrentIndex();
}
