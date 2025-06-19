/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  IPVOD & PDL                                          *  	
 *  Task/Module Name    :  com.nds.core.ip										*
 *  File Name           :  ErrorInfoList.java           						*
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         : Interfaces for  Diagnostics Error Code infolist		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.ip;

import java.util.NoSuchElementException;

import com.nds.core.util.ListIterator;

/**
 * <p>
 * <code>ErrorInfoList</code> interface will be used to access the list of ErrorInfo objects.
 * </p>
 * 
 * <p>
 * <code>ErrorInfoList</code> will extends ListIterator interface.
 * </p>
 */
public interface ErrorInfoList extends ListIterator {

	/**
	 * Method will return the object at passed index.
	 */
	public Object elementAt(int index) throws NoSuchElementException;

	/**
	 * Method will return the current elment at list Index.
	 */
	public Object getCurrentElement() throws NoSuchElementException;

	/**
	 * Method will return the current index of the List
	 */
	public int getCurrentIndex();

	/**
	 * Method will set the current Index at List.
	 */
	public void setCurrentIndex(int index) throws IndexOutOfBoundsException;

	/**
	 * Method will return the size of the List
	 */
	public int size();

	/**
	 * Method will check if the list has more elements.
	 */
	public boolean hasMoreElements();

	/**
	 * Method will check weather List is Empty or Not.
	 */
	public boolean isEmpty();
}
