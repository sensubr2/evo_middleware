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
 *  Task/Module Name    :  Enumeration
 *  File Name           :  Enumeration.java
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
 * An object that implements the <code>Enumeration</code> interface will
 * generate a series of elements, one at a time.
 * <p>
 * Each call to the <code>nextElement</code> method return the next element in
 * the series.
 * <p>
 * For example, to print all elements of a vector v:
 * 
 * <pre>
 * for (Enumeration e = v.elements(); e.hasMoreElements();) {
 * 	System.out.println(e.nextElement());
 * }
 * </pre>
 */

public interface Enumeration {

	/**
	 * Tests if this enumeration contains more elements.
	 * 
	 * @return <code>true</code> if there are more elements in the series.
	 */
	public boolean hasMoreElements();

	/**
	 * Get the next element in the series.
	 * 
	 * @throws NoSuchElementException
	 *             if there are no more elements in the series.
	 */
	public Object nextElement();
}
