//[FEATURE_IP_SUPPORT_START]//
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
 *  Project Name        :  IPVOD & PDL
 *  Task/Module Name    :  com.nds.core.impl.ip
 *  File Name           :  IPAdressListImpl.java           						*
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with IP address'S IPV4/IPv6
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision: $$Author:  $$Date:   $
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.ip;

import java.net.InetAddress;
import java.net.UnknownHostException;
import java.util.NoSuchElementException;
import java.util.Vector;

/**
 * <p>
 * <code>IPAddressList</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>IPAddressList</code> will extends Vector and implements the
 * <code>ListIterator</code> interface.
 * </p>
 */
class InetAddressListImpl extends Vector implements InetAddressList {

	/**
	 * Constant indicating ERROR status
	 */
	private static final int LIST_ERROR = -1;

	/**
	 * Current indexing cursor
	 */
	private int listIndex = 0;

	/**
	 * Index of element returned by most recent call to next or previous. Reset
	 * to -1 if this element is deleted by a call to remove.
	 */
	private int lastRet = 0;

	/**
	 * protected constructor of the list InetAddressListImpl implementation.
	 *
	 */
	protected InetAddressListImpl() {
		super(0, 5);
		this.listIndex = 0;
		this.lastRet = 0;
	}

	/**
	 * Constructor of the IPAddress list implementation.
	 * 
	 * @param interfaceType
	 *            : Network interfaceType should be one of :
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_DEFAULT_INTERFACE} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_ETHERNET_0} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_ETHERNET_1} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_CM_0}
	 * @param objectDeviceType
	 *            : objectDeviceType should be one of :
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_ETHERNET} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_MOCA} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_BRIDGE}
	 * US121563 is to use single interface type as a parameter in InetAddressListImpl 
	 * in place of interfaceType objectDeviceType.
	 */
	protected InetAddressListImpl(int listType, int diagnosticsInfoType,
			int interfaceType, int objectDeviceType) throws IPException {
		/* Create the IPADDRESS Cache list. */
		int ret = natCreateIPAddressListCache(listType, interfaceType,
				objectDeviceType);
		final int listSize = ret;

		if (ret > 0) {
			for (int i = 0; i < listSize; i++) {
				try {
					this.addElement(new InetAddress());
				} catch (Exception e1) {
					ret = LIST_ERROR;
					break;
				}
			}
            ret = natGetIPAddressList(diagnosticsInfoType, interfaceType,
					super.elementData, 0, listSize, objectDeviceType);
		}
		try {
			this.setCurrentIndex(0);
		} catch (IndexOutOfBoundsException e2) {
			ret = LIST_ERROR;
		}

		if (LIST_ERROR == ret) {
			throw new IPException(0, "Unable to create List");
		}
	}

	private Object getInetAddresByType(InetAddress ipAddress) {
		InetAddress inetAddress = null;
		try {
			inetAddress = InetAddress.getByAddress(ipAddress.getAddress());
		} catch (UnknownHostException e) {
			throw new NoSuchElementException(
					"elementAt: No Such Element in InetAddressList");
		}
		return inetAddress;
	}

	/**
	 * Iterator interface method implementation.
	 *
	 * @see com.nds.core.util.Iterator#hasNext() implementation of interface
	 *      methods.
	 */
	public boolean hasNext() {
		boolean isNextAvaliable = false;
		if (this.lastRet < this.size()) {
			isNextAvaliable = true;
		}
		return isNextAvaliable;
	}

	/**
	 * Iterator interface method implementation.
	 *
	 * @see com.nds.core.util.Iterator#next()
	 */
	public Object next() throws NoSuchElementException {
		InetAddress obj = null;
		try {
			obj = (InetAddress) super.elementAt(this.lastRet);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.listIndex = this.lastRet;
		this.lastRet++;
		return (this.getInetAddresByType(obj));
	}

	/**
	 * ListIterator
	 *
	 * @see com.nds.core.util interface method implementation.
	 *
	 * @see com.nds.core.util.ListIterator#hasPrevious()
	 */
	public boolean hasPrevious() {
		boolean isPrevAvaliable = false;
		if (this.listIndex > 0) {
			isPrevAvaliable = true;
		}
		return isPrevAvaliable;
	}

	/**
	 * ListIterator
	 *
	 * @see com.nds.core.util interface method implementation.
	 *
	 * @see com.nds.core.util.ListIterator#previous()
	 */
	public Object previous() throws NoSuchElementException {
		InetAddress obj = null;
		try {
			obj = (InetAddress) super.elementAt(this.listIndex - 1);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.lastRet = this.listIndex;
		this.listIndex--;
		return (this.getInetAddresByType(obj));
	}

	/**
	 * ListIterator
	 *
	 * @see com.nds.core.util interface method implementation. Returns the index
	 *      of the element that would be returned by a subsequent call to
	 *      next(). (Returns list size if the list iterator is at the end of the
	 *      list.)
	 *
	 * @return the index of the element that would be returned by a subsequent
	 *         call to next(), or list size if list iterator is at end of list.
	 */
	public int nextIndex() throws NoSuchElementException {
		if (hasNext()) {
			return listIndex + 1;
		}
		throw new NoSuchElementException();
	}

	/**
	 * ListIterator [@see com.nds.core.util] interface method implementation.
	 * Returns the index of the element that would be returned by a subsequent
	 * call to previous().(Returns -1 if the list iterator is at the beginning
	 * of the list.)
	 *
	 * @return the index of the element that would be returned by a subsequent
	 *         call to previous(), or -1 if list iterator is at beginning of
	 *         list.
	 */
	public int previousIndex() throws NoSuchElementException {
		if (hasPrevious()) {
			return listIndex - 1;
		}
		throw new NoSuchElementException();
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */
	public Object elementAt(int index) throws NoSuchElementException {
		InetAddress ipAddress = null;
		try {
			ipAddress = (InetAddress) (super.elementAt(index));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return (this.getInetAddresByType(ipAddress));
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		InetAddress ipAddress = null;
		try {
			ipAddress = (InetAddress) (super.elementAt(this.listIndex));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return (this.getInetAddresByType(ipAddress));
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */
	public int getCurrentIndex() {
		return this.listIndex;
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */
	public void setCurrentIndex(int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size()) {
			throw new IndexOutOfBoundsException();
		}
		this.listIndex = index;
		this.lastRet = index;
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */
	public int size() {
		return super.size();
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */
	public boolean hasMoreElements() {
		return this.hasNext();
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */
	public boolean isEmpty() {
		boolean isEmpty = false;
		if (this.size() == 0) {
			isEmpty = true;
		}
		return isEmpty;
	}

	/**
	 * ####### METHOD NOT SUPPORTED ########## Iterator interface method
	 * implementation.
	 *
	 * @see com.nds.core.util.Iterator#remove() For the InetAddressList this
	 *      method is not supported
	 */
	public void remove() throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	/**
	 * ####### METHOD NOT SUPPORTED ########## Iterator interface method
	 * implementation.
	 *
	 * @see com.nds.core.util interface method implementation.
	 *
	 * @see com.nds.core.util.ListIterator#add() For the InetAddressList this
	 *      method is not supported
	 */
	public void add(Object obj) throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	/**
	 * ####### METHOD NOT SUPPORTED ########## ListIterator
	 *
	 * @see com.nds.core.util interface method implementation.
	 *
	 * @see com.nds.core.util.ListIterator#set() For the InetAddressList this
	 *      method is not supported
	 */
	public void set(Object obj) throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	/* implementation of native InetAddress list methods. */
	private static native int natCreateIPAddressListCache(int listType, int interfaceType,int objectDeviceType);

	private static native int natGetIPAddressList(int diagnosticsInfoType, int interfaceType,
			Object obj[], int startIndex, int numItems, int objectDeviceType);
}
//[FEATURE_IP_SUPPORT_END]//

