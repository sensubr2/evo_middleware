/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *  Project Name        :  GPRS Support on STB
 *  Task/Module Name    :  com.nds.core.epg.gprs
 *  File Name           :  BaseStationListImpl.java
 *  Author              :  
 *  Originated          :
 *  Description         :  Implements BaseStationList
 *  
 ******************************************************************************/
package com.nds.core.epg.gprs;

import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.gprs.BaseStationList;
import com.nds.epg.gprs.GPRSException;
import com.nds.epg.appbase.JNI;

/*
 * <p>
 * <code>BaseStationListImpl</code> provides implementation for
 * <code>BaseStationList</code>
 * </p>
 */
public class BaseStationListImpl extends ListImpl implements BaseStationList {

	private Object[] baseStationInfoArray;
	/*
	 * List Size to be Received from Core
	 */
	private int size = 0;

	/*
	 * Protected constructor that returns the <code>BaseStationList</code>
	 * object.
	 * 
	 * @throws - GPRSException {@link GPRSException#MEMORY_UNAVAILABLE}<br>
	 * {@link GPRSException#BASE_STATION_LIST_CREATION_FAILED}
	 */
	protected BaseStationListImpl() throws GPRSException {
		int retVal = JNI.ERROR;
		// get the scan info list size
		size = natGetBaseStationCount();
		// Get the list from native
		if (size > 0) {
			// Adding BaseStationInfo objects to the list
			baseStationInfoArray = new Object[this.size];
			for (int i = 0; i < size; i++) {
				baseStationInfoArray[i] = new BaseStationInfoImpl();
			}
			retVal = natGetBaseStationList(this.baseStationInfoArray, size);
		}
		GPRSManagerImpl.throwGPRSExceptionFromReturnStatus(retVal);
	}

	public void commitBaseStationList() throws GPRSException {
		int retVal = JNI.ERROR;

		retVal = natCommitBaseStationList();
		GPRSManagerImpl.throwGPRSExceptionFromReturnStatus(retVal);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#get(int)
	 */
	public Object get(final int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size) {
			throw new IndexOutOfBoundsException();
		}
		if (this.baseStationInfoArray == null) {
			return null;
		} else {
			return baseStationInfoArray[index];
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#contains(java.lang.Object)
	 */
	public boolean contains(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#destroy()
	 */
	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#add(java.lang.Object)
	 */
	public boolean add(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#add(int, java.lang.Object)
	 */
	public void add(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#set(int, java.lang.Object)
	 */
	public Object set(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#remove(int)
	 */
	public Object remove(final int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#remove(java.lang.Object)
	 */
	public boolean remove(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.List#removeAll()
	 */
	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public int size() {
		return this.size;
	}

	/*
	 * Native Methods
	 */
	private static native int natGetBaseStationList(Object[] obj,
			int resultCount);

	private static native int natGetBaseStationCount();

	private static native int natCommitBaseStationList();
}
