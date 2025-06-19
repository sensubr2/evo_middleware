/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.si.metadata
 *  File Name           :  SIMetadataListImpl.java
 *  Author              :  Ravikumara Siddappa
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.si.metadata;

import com.nds.core.epg.appbase.DVBStringImpl;
import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.si.metadata.SIMetadata;
import com.nds.epg.si.metadata.SIMetadataList;
import com.nds.epg.si.metadata.SIMetadataProvider;

public class SIMetadataListImpl extends ListImpl implements SIMetadataList {

	private SIMetadata[] dataObjList;

	private long reqHandle;

	private int listSize;

	protected SIMetadataListImpl(final long reqHandle, final int listSize,
			final int[] property) {
		this.listSize = listSize;
		this.reqHandle = reqHandle;

		if (listSize > 0) {
			dataObjList = new SIMetadata[listSize];

			byte[] extendedInfo;
			final Integer charSet = Integer.valueOf("0");
			for (int i = 0; (i < listSize && i < property.length); i++) {
				dataObjList[i] = new SIMetadataImpl();
				if (property[i] == SIMetadataProvider.SI_METADATA_PROPERTY_LONG_SYNOPSIS) {
					extendedInfo = natGetExtendedSynopsis(dataObjList[i],
							this.reqHandle, charSet);

					if ((extendedInfo != null) && (extendedInfo.length > 0)) {
						final DVBStringImpl description = new DVBStringImpl(
								extendedInfo, charSet.intValue());
						((SIMetadataImpl) dataObjList[i])
								.setMetadata(description);
					}
				}
			}
		}
	}

	public Object get(final int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException();
		}

		if (this.dataObjList != null) {
			return dataObjList[index];
		} else {
			return null;
		}
	}

	public int size() {
		return this.listSize;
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

	private static native byte[] natGetExtendedSynopsis(SIMetadata metadataObj,
			long reqHandle, Integer charset);
}
