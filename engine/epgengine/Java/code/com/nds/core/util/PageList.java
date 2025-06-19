/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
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
 *  File Name           :  PageList.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.util;

import java.util.Vector;

/**
 * <p>
 * <code>PageList</code> is an ordered collection and provides
 * <code>ListIterator</code> for bidirectional access in page list.
 * </p>
 * 
 * <p>
 * 
 * <PRE>
 * // Page Size = 2
 *         Elem(0)   Elem(1)   Elem(2)   Elem(3)   Elem(4)   ... Elem(n)   
 *       ^          ^         ^         ^         ^         ^   ^
 * Index: 0          1         2         3         4         5...n+1
 *       |                    |                   |          ... |
 * Page   0                     1                   2             ...
 * index
 * 
 * </PRE>
 * 
 * Hence if a list extend <code>PageList</code>, then application need to
 * provide the <code>PageConfig</code> object in order to get the results mapped
 * in equated pages of size provided in {@link PageConfig#setSize(int)} and
 * starting from {@link PageConfig#setStartIndex(int)}. When application call
 * {@link #getNextPage()}, it will result in the chronological next page to be
 * returned i.e. in the above diagram if the page size is 2 and application has
 * requested the results from index 0, then next page will result in 2 elements
 * to be returned from index 4 or vice versa.
 * 
 * </p>
 */
public interface PageList extends List {
	/**
	 * Method to get the next page. Next page will be returned from the current
	 * page's end index.
	 * 
	 * @return the nextPage
	 */
	public Vector getNextPage();

	/**
	 * Method to get the previous page. Previous page will be returned from the
	 * current page's start index.
	 * 
	 * @return the prevPage
	 */
	public Vector getPreviousPage();
}
