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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.user										*
 *  File Name           :  OtherNetworkServicesListImpl.java              		*
 *  Author              :  Ramaraj Bijur		                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Other network service *
 *  					    module        										*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.7  $$Author:   raghug  $$Date:   Sep 03  2007 15:26:56  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.user;

import java.util.NoSuchElementException;

import com.nds.core.epg.si.service.DVBServiceFilterImpl;
import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.si.service.ServiceListImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.user.OtherNetworkServiceList;
import com.nds.epg.user.User;

/*
 *
 * Implementation of OtherNetworkServiceList, which is used to retreive the
 * stored or searched other network service list by a user.
 *
 */
public class OtherNetworkServicesListImpl extends ServiceListImpl implements
		OtherNetworkServiceList {

	/*
	 * The current filter used to retreive the list
	 */
	private DVBServiceFilterImpl filter;

	/*
	 * User service list type , USER_SERVICE_LIST_TYPE_MANUAL or
	 * USER_SERVICE_LIST_TYPE_AUTO
	 */
	private int userServiceListType;

	/*
	 * Lsit type can be Stored list or Search list.
	 */
	private int listType;

	/*
	 * Size of the current list retrieved
	 */
	private int size;

	/*
	 * Current indexing cursor
	 */
	private int listIndex;

	/*
	 * Index of element returned by most recent call to next or previous.
	 */
	private int lastRet;

	private int setFlag;

	public OtherNetworkServicesListImpl() {
		filter = null;
		userServiceListType = 0;
		listType = 0;
		size = 0;
		listIndex = 0;
		lastRet = 0;
		setFlag = 0;
	}

	public OtherNetworkServicesListImpl(final int listType, final ServiceFilter filter,
			final int userServiceListType) throws InvalidServiceFilterException {

		int ret = JNI.ERROR;

		this.filter = new DVBServiceFilterImpl(filter);
		this.userServiceListType = userServiceListType;
		this.listType = listType;
		this.setFlag  = 0;

		ret = natCreateOtherNetworkServiceListCache(listType, this.filter,
				userServiceListType);

		if (ret >= JNI.OK) {

			size = ret;

			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e) {
				/*
				 * reduadant block never will execute in this case but it
				 * requied for the java compilation.
				 */
			}
		} else {
			throw new InvalidServiceFilterException(0);
		}
	}

	public int findService(final ServiceLocator svcLoc)
			throws InvalidLocatorException, ServiceNotFoundException {

		if (svcLoc == null) {
			throw new InvalidLocatorException(0, "Null ServiceLocator object");
		}

		int list_index = JNI.ERROR;

		list_index = natFindService((DVBServiceLocatorImpl) svcLoc,
							userServiceListType, this.filter);

		if (list_index == JNI.ERROR) {
			throw new ServiceNotFoundException(0, "Service Not Found");
		}

		return list_index;
	}

	public boolean hasMoreElements() {
		return this.hasNext();
	}

	public int size() {
		return this.size;
	}

	public Object elementAt(final int idx) throws IndexOutOfBoundsException,
			NoSuchElementException {
		return getOtherNetworkServiceAtIndex(idx);
	}

	public Object next() throws java.util.NoSuchElementException {
		final Service service = getOtherNetworkServiceAtIndex(lastRet);
		listIndex = lastRet++;
		return service;
	}

	public Object previous() throws java.util.NoSuchElementException {
		final Service service = getOtherNetworkServiceAtIndex(this.listIndex - 1);
		this.lastRet = this.listIndex;
		this.listIndex--;
		return service;
	}

	public Object getCurrentElement() throws NoSuchElementException {
		return elementAt(this.listIndex);
	}

	public void remove(final Locator serviceLocator) throws NoSuchElementException {
		int index = JNI.ERROR;
		try {
			index = findService((ServiceLocator) serviceLocator);

		} catch (InvalidLocatorException e) {
			throw new NoSuchElementException("Invalid Locator");
		} catch (ServiceNotFoundException e) {
			throw new NoSuchElementException("Service Not found");
		}
		remove(index);
	}

	public void remove(final int list_index) throws NoSuchElementException,
			IndexOutOfBoundsException {

		if (isEmpty()) {
			throw new NoSuchElementException();
		}

		if ((list_index < 0) || (list_index > size)) {
			throw new IndexOutOfBoundsException("Invalid index");
		}

		final int ret = natRemoveOtherNetworkService(list_index, userServiceListType, this.filter);

		if (ret < JNI.OK) {
			throw new IndexOutOfBoundsException();
		}

		if (userServiceListType == User.USER_SERVICE_LIST_TYPE_AUTO) {
			size--;
		}
		this.setFlag = 1;
	}

	public void remove() throws IllegalStateException, NoSuchElementException {
		remove(getCurrentIndex());
	}

	public void setService(final Locator serviceLocator, final int slotNum)
			throws InvalidServiceException, IndexOutOfBoundsException {

		int ret = JNI.ERROR;

		if (userServiceListType == User.USER_SERVICE_LIST_TYPE_AUTO) {
			throw new IndexOutOfBoundsException(
					"Indexing not allowed on USER_SERVICE_LIST_TYPE_AUTO");
		}

		if ((slotNum < 0) || (slotNum > size)) {
			throw new IndexOutOfBoundsException("Invalid slot index");
		}
		if (serviceLocator == null) {
			throw new InvalidServiceException(0, "Null DVBService Object");
		}
		  ret = natSetOtherNetworkServiceAtIndex((DVBServiceLocatorImpl) serviceLocator,
		    						slotNum, userServiceListType, this.filter);

		if (ret < JNI.OK) {
			throw new IndexOutOfBoundsException("Index is out of bounds");
		}
		this.setFlag = 1;
	}

	public void setService(final Locator serviceLocator)
			throws InvalidServiceException, IndexOutOfBoundsException {

		int ret = JNI.ERROR;

		if (serviceLocator == null) {
			throw new InvalidServiceException(0, "Null DVBService Object");
		}

		    ret = natSetOtherNetworkServiceAtIndex((DVBServiceLocatorImpl) serviceLocator,
		    						size, userServiceListType, this.filter);

		if (ret < JNI.OK) {
			throw new IndexOutOfBoundsException("Index is out of Bounds.");
		}

		if (this.userServiceListType == User.USER_SERVICE_LIST_TYPE_AUTO) {
			size++;
		}

		this.setFlag = 1;
	}

	public boolean hasPrevious() {
		return (this.listIndex > 0);
	}

	public boolean hasNext() {
		return (this.lastRet < this.size);
	}

	public void removeAll() throws IllegalStateException,
			NoSuchElementException {

		int ret = JNI.ERROR;

		if (this.size == 0) {
			throw new NoSuchElementException();
		}

		ret = natRemoveAll(userServiceListType, this.filter);
		// System.out.println("natRemoveAll returned with Error Code"+ ret);

		if (ret != JNI.OK) {
			throw new IllegalStateException();
		}

		size = 0;
		listIndex = 0;
		lastRet = 0;

		this.setFlag = 1;
	}

	public void move(final int svc_index, final int to_index)
			throws IndexOutOfBoundsException {

		if(userServiceListType == User.USER_SERVICE_LIST_TYPE_MANUAL) {
			/* Throw Unsupported Operation Exception*/
		}
		if((svc_index<0 ||svc_index>=size)||(to_index<0 || to_index >= size)) {
			throw new IndexOutOfBoundsException("Invalid index");
		}

		natMoveServiceAt(svc_index, to_index, userServiceListType, this.filter);
		this.setFlag = 1;
	}
	public void swap(final int svc_index1, final int svc_index2)
			throws IndexOutOfBoundsException {

		if(userServiceListType == User.USER_SERVICE_LIST_TYPE_MANUAL) {
			/* Throw Unsupported Operation Exception*/
		}

		if((svc_index1<0 ||svc_index1>=size)||(svc_index2<0 || svc_index2 >= size)) {
			throw new IndexOutOfBoundsException("Invalid index");
		}

		natSwapServicesAt(svc_index1, svc_index2, userServiceListType, this.filter);
		this.setFlag = 1;
	}

	private Service getOtherNetworkServiceAtIndex(final int index)
			throws NoSuchElementException, IndexOutOfBoundsException {

		DVBServiceImpl ons = null;
		final DVBServiceLocatorImpl onsLocatorImpl = new DVBServiceLocatorImpl();
		int ret = JNI.ERROR;

		if (index >= size) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		try {
			ret = natGetOtherNetworkServiceAtIndex(index, this.listType,
					onsLocatorImpl, filter, userServiceListType);

			if (ret < JNI.OK) {
				throw new NoSuchElementException("Read from FFS Failed");
			}

			ons = new DVBServiceImpl(onsLocatorImpl);

		} catch (InvalidLocatorException e) {
			throw new NoSuchElementException("Invalid Locator");
		} catch (ServiceNotFoundException e) {
			throw new NoSuchElementException("Service Not Found");
		}
		return ons;
	}

	/* ** Native Functions ** */

	 private static native int natCreateOtherNetworkServiceListCache(
			int listType, DVBServiceFilterImpl filter, int userServiceListType);

	 private static native int natGetOtherNetworkServiceAtIndex(
			int index, int listType, DVBServiceLocatorImpl dvbServiceLocator,
			DVBServiceFilterImpl filter, int userServiceListType);

	 private static native int natSetOtherNetworkServiceAtIndex(
			DVBServiceLocatorImpl dvbServiceLocator, int index, int user_list_type, DVBServiceFilterImpl filter);

	 private static native int natRemoveOtherNetworkService
							(int index,  int user_list_type,  DVBServiceFilterImpl filter);

	 private static native int natRemoveAll(int user_list_type, DVBServiceFilterImpl filter);

	 private static native int natFindService(
			DVBServiceLocatorImpl serviceLocatorImpl, int user_list_type, DVBServiceFilterImpl filter);

	 private static native int natMoveServiceAt(int index, int to_index, int user_list_type, DVBServiceFilterImpl filter);

	 private static native int natSwapServicesAt(int index1, int index2, int user_list_type, DVBServiceFilterImpl filter);

}
