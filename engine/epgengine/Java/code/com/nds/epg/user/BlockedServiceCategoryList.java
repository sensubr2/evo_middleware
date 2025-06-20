/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.user
 *  File Name           :  BlockedServiceCategoryList.java
 *  Author              :  VGONUPAL
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.5  $$Author:   ajaym  $$Date:   Apr 27 2007 18:52:58  $
 *
 ******************************************************************************/

package com.nds.epg.user;

import java.util.NoSuchElementException;
import com.nds.epg.appbase.ListIterator;
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.appbase.InvalidParameterException;
/**
 * This <code>BlockedServiceCategoryList </code> interface is used to iterate through
 * the list of service categories that are blocked by the super user. It also provides
 * simple operations like adding and removing the services to the list of Blocked
 * Service categories.
 */
public interface BlockedServiceCategoryList extends ListIterator {

	/**
	 * Sets a given service category as a blocked at the first available empty
	 * slot. There will be no duplicate entries in the list of blocked service categories.
	 * Note: The changes made are only reflected in the Local Cache, and the
	 * application should call commit from the SuperUser to save the changes
	 * permanently.
	 * 
	 * @param service category
	 *            The service category which has to be added to the list
	 * @throws InvalidParameterException
	 *             If the service category to be added is empty
	 * @throws IndexOutOfBoundsException
	 *             If the list is full
	 */
	public void setBlockedServiceCategory(ServiceCategory serviceCategory)
			throws InvalidParameterException,IndexOutOfBoundsException;


	/**
	 * Removes a given service category from the list of blocked service categories.
	 * Note: The changes made are reflected only in the local cache and the application
	 * will have to call commit from the SuperUser to save the changes
	 * permanently.
	 *
	 * @param service category
	 *            The service category which has to be added to the list
	 * @throws NoSuchElementException
	 *             If the service category to be added is an invalid 
	 */
	public void remove(ServiceCategory serviceCategory) throws NoSuchElementException;

	/**
	 * This method clears the list of the blocked service cateogries, such that none of
	 * the service cateogries are blocked. Note: The changes made are reflected only in
	 * the local cache and the application will have to call commit from the
	 * SuperUser to save the changes permanently.
	 *
	 * @throws IllegalStateException
	 *             If the operation failed
	 * @throws NoSuchElementException
	 *             If the list is already empty
	 */
	public void removeAll() throws IllegalStateException,
			NoSuchElementException;

}

