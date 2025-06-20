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
 *  File Name           :  BlockedServiceList.java
 *  Author              :  LatishG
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

import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;

/**
 * This <code>BlockedServiceList </code> interface is used to iterate through
 * the list of services that are blocked by the super user. It also provides
 * simple operations like adding and removing the services to the list of Blocked
 * Services.
 */
public interface BlockedServiceList extends ServiceList {

	/**
	 * Sets a given service as a blocked services at the first available empty
	 * slot. There will be no duplicate entries in the list of blocked services.
	 * Note: The changes made are only reflected in the Local Cache, and the
	 * application should call commit from the SuperUser to save the changes
	 * permanently.
	 *
	 * @param service
	 *            The service which has to be added to the list
	 * @throws InvalidServiceException
	 *             If the service to be added is an invalid service
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using the LIST_TYPE_BLOCKED filter.
	 */
	public void setBlockedService(Service service)
			throws InvalidServiceException, InvalidFilterException;

	/**
	 * Sets the given service as blocked in the list of blocked services at the
	 * given index. There will be no duplicate entries in the list of blocked
	 * services. Note: The changes made are reflected only in the local cache
	 * and the application will have to call commit from the SuperUser to save
	 * the changes permanently.
	 *
	 * @param service
	 *            The service which has to be added to the list
	 * @param slotNum
	 *            slotNum at which the blocked service is to be added
	 * @throws InvalidServiceException
	 *             If the service to be added is an invalid service
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using the LIST_TYPE_BLOCKED filter.
	 */
	public void setBlockedService(Service service, int slotNum)
			throws InvalidServiceException, IndexOutOfBoundsException,
			InvalidFilterException;

	/**
	 * Removes the service from the list of Blocked services, which is at the
	 * given slotNum. Note: The changes made are reflected only in the local
	 * cache and the application will have to call commit from the SuperUser to
	 * save the changes permanently.
	 *
	 * @param slotNum
	 *            slotNum at which the service is to be removed
	 * @throws NoSuchElementException
	 *             If there is no service blocked at the given index
	 * @throws IndexOutOfBoundsException
	 *             If the index is out of bounds of the size of the list
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using an invalid filter.
	 */
	public void remove(int slotNum) throws NoSuchElementException,
			IndexOutOfBoundsException, InvalidFilterException;

	/**
	 * Removes a given service from the list of blocked services. Note: The
	 * changes made are reflected only in the local cache and the application
	 * will have to call commit from the SuperUser to save the changes
	 * permanently.
	 *
	 * @param service
	 *            The service which has to be removed from the list
	 * @throws NoSuchElementException
	 *             If the service to be added is an invalid service
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using an invalid filter.
	 */
	public void remove(Service service) throws NoSuchElementException,
			InvalidFilterException;

	/**
	 * This method clears the list of the blocked services, such that none of
	 * the services are blocked. Note: The changes made are reflected only in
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