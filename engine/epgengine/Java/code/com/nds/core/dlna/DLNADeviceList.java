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
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  
 *  File Name           :  DLNADeviceList.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;

/**
 * <p>
 * <code>DLNADeviceList</code> represents the list of DLNA Devices. <br>
 * 
 * </p>
 */

public class DLNADeviceList extends ListImpl {

	/**
	 * Size of the Device List.
	 */
	private int size = 0;

	/**
	 * Handle for Device discovery session, this list devices were discovered
	 * in.
	 */
	private int discoverySessionHandle = DLNAConstants.INVALID_HANDLE;

	/**
	 * Constructor.
	 * 
	 * @param sesionHandle
	 *            Handle for Device discovery session.
	 * @throws DLNAException
	 *             If the Device List can't be fectched.
	 */
	protected DLNADeviceList(int sesionHandle) throws DLNAException {
		this.discoverySessionHandle = sesionHandle;
		if (natGetDeviceList() == DLNAConstants.ERROR) {
			throw new DLNAException(
					DLNAException.DLNA_DEVICE_LIST_NOT_AVAILABLE);
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#get(int)
	 */
	public Object get(int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size) {
			throw new IndexOutOfBoundsException();
		}

		final DLNADevice device = new DLNADevice();
		if (natGetDeviceAtIndex(index, device) == DLNAConstants.ERROR) {
			/*
			 * This error condition should not occur, as device is created from
			 * an exising list.
			 */
		}

		return device;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#get(String)
	 */
	public Object get(String udn) throws NullPointerException {
		if (udn == null) {
			throw new NullPointerException();
		}

		DLNADevice device = new DLNADevice();
		if (natGetDeviceFromUDN(udn, device) == DLNAConstants.ERROR) {
			device = null;
		}

		return device;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#size()
	 */
	public int size() {
		return this.size;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#contains(java.lang.Object)
	 */
	public boolean contains(Object device) {
		int listIndex = DLNAConstants.INVALID_INDEX;

		if (device == null) {
			try {
				throw new IllegalArgumentException();
			} catch (IllegalArgumentException e) {
				e.printStackTrace();
			}
		}
		listIndex = natGetDeviceIndexInList((DLNADevice) device);

		return ((listIndex != DLNAConstants.INVALID_INDEX) ? true : false);
	}

	/* Unsupported methods of ListImpl. */

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#destroy()
	 * 
	 * Note: This method is not supported on this List.
	 */
	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#add(java.lang.Object)
	 * 
	 * Note: This method is not supported on this List.
	 */
	public boolean add(Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#add(int, java.lang.Object)
	 * 
	 * Note: This method is not supported on this List.
	 */
	public void add(int index, Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#set(int, java.lang.Object)
	 * 
	 * Note: This method is not supported on this List.
	 */
	public Object set(int index, Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#remove(int)
	 * 
	 * Note: This method is not supported on this List.
	 */
	public Object remove(int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#remove(java.lang.Object)
	 * 
	 * Note: This method is not supported on this List.
	 */
	public boolean remove(Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#removeAll()
	 * 
	 * Note: This method is not supported on this List.
	 */
	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/* ** Native Functions ** */
	private native int natGetDeviceList();

	private native int natGetDeviceAtIndex(int devIndex, DLNADevice device);

	private native int natGetDeviceIndexInList(DLNADevice device);

	private native int natGetDeviceFromUDN(String udn, DLNADevice device);

}
//[FEATURE_MEDIA_EXTENDER_END]//