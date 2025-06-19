/* ******************************************************************************
 *                                                                              *
 *                  Copyright Synamedia, All rights reserved                    *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Engine                                               *
 *  Task/Module Name    :  com.nds.core.epg.system                              *
 *  File Name           :  BlockMenuItemListImpl.java                           *
 *  Author              :  Basavantak                                           *
 *                                                                              *
 *  Description         :  Implementation class to get block menu list info     *
 *                                                                              *
 *******************************************************************************/
package com.nds.core.epg.system;

import com.nds.core.util.ListImpl;
import com.nds.epg.system.BlockMenuItemList;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.appbase.JNI;

public class BlockMenuItemListImpl extends ListImpl implements
		BlockMenuItemList {
	private Object[] blockMenuItemObjList;
	private int listSize = 0;

	/* Default constructor */
	protected BlockMenuItemListImpl() throws PersistentStoreException {
		this.listSize = natGetBlockMenuItemListSize();

		if (this.listSize > 0) {
			blockMenuItemObjList = new Object[this.listSize];
			for (int count = 0; count < this.listSize; count++) {
				blockMenuItemObjList[count] = new BlockMenuItemImpl();
			}

			if (JNI.OK != natGetBlockMenuItemList(blockMenuItemObjList,
					this.listSize)) {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_GET_FAILED);
			}
		}
		else if (this.listSize == JNI.ERROR){
		    throw new PersistentStoreException(
						PersistentStoreException.NVRAM_GET_FAILED);
		}
	}

	public int size() {
		return this.listSize;
	}

	public Object get(final int index) {
		if (index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException();
		}
		return blockMenuItemObjList[index];
	}

	public boolean add(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public void add(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public boolean contains(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public Object remove(final int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public boolean remove(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public Object set(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	private static native int natGetBlockMenuItemListSize();

	private static native int natGetBlockMenuItemList(
			Object[] blockMenuItemObjList, int size);
}
