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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  Proj.com.nds.core.ip                  				*
 *  File Name           :  ServerInfoList.java	     	        				*
 *  Author              :  SHIV KEDIA                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  List of server information                         	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.ip;

import java.util.NoSuchElementException;
import com.nds.core.util.ListIterator;

/**
 * <p>
 * <code>ServerInfoList</code> represents the list of available information on
 * reuested server(@link com.nds.core.ip.ServerInfoType). <br>
 * This interface provides iteration through all the ServerInfo objects.
 * ServerInfoList is a ListIterator, it supports all the ListIterator
 * functionality.
 */

public interface ServerInfoList extends ListIterator {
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
	 * Method will check for furtehre elments in the List
	 */
	public boolean hasMoreElements();

	/**
	 * Method will check weather List is Empty or Not.
	 */
	public boolean isEmpty();
}

