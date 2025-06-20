/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VmEngine
 *  Task/Module Name    :  Stack
 *  File Name           :  Stack.java
 *  Author              :  Steve Coul
 *  Originated          :  uchai
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.3  $$Author:   CoulS  $$Date:   Nov 28 2002 16:45:18  $
 *
 ******************************************************************************/

package java.util;

/**
 * This class extends <code>java.util.Vector</code> to provide a
 * Last-In-First-Out queue, or <i>Stack</i>.
 */
public class Stack extends Vector {
	/**
	 * Create an initially empty stack.
	 */
	public Stack() {
	}

	/**
	 * Check that this stack has (no)elements.
	 * 
	 * @return <code>true</code> if the stack is empty.
	 */
	public boolean empty() {
		return this.isEmpty();
	}

	/**
	 * Return the top item of the stack, without removing it.
	 * 
	 * @return Top stack item object.
	 * @throws EmptyStackException
	 *             if the stack was empty before peek().
	 */
	public synchronized Object peek() {
		try {
			return this.lastElement();
		} catch (NoSuchElementException e) {
			throw new EmptyStackException();
		}
	}

	/**
	 * Remove and return the top stack item.
	 * 
	 * @return Top stack item object.
	 * @throws EmptyStackException
	 *             if the stack was empty.
	 */
	public synchronized Object pop() {
		try {
			Object last = this.lastElement();
			this.removeElementAt(this.size() - 1);
			return last;
		} catch (NoSuchElementException e) {
			throw new EmptyStackException();
		}
	}

	/**
	 * Push a new element to the stack.
	 * 
	 * @param item
	 *            New item to add.
	 * @return added item
	 */
	public Object push(Object item) {
		this.addElement(item);
		return item;
	}

	/**
	 * Find out how deep in the stack the given object is.
	 * 
	 * @param o
	 *            Object to look for.
	 * @return <code>-1</code> if the item is not on the stack, otherwise
	 *         returns the stack depth at which the given item will be found.
	 */
	public synchronized int search(Object o) {
		if (this.lastIndexOf(o) >= 0)
			return this.size() - this.lastIndexOf(o);
		else
			return -1;
	}

}
