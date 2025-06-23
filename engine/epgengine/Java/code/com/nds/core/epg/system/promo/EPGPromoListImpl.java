/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  NDS Core EPG Engine                                  *
 *  Task/Module Name    :  com.nds.core.epg.system.promo                             *
 *  File Name           :  EPGPromoListImpl.java                                    *
 *  Author              :  Nitin Soni                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with EPG Promo List                *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ****************************************************************************** */
//[FEATURE_PROMO_EX_SUPPORT_START]//
package com.nds.core.epg.system.promo;

import java.util.NoSuchElementException;

import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.promo.EPGPromoList;

/**
 * <p>
 * <code>EPGPromoListImpl</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>EPGPromoListImpl</code> will implements the
 * <code>EPGPromoList</code> interface.
 * </p>
 */
public class EPGPromoListImpl extends ListImpl implements EPGPromoList {

	protected int listSize;

	protected byte listType;

	protected EPGPromoListImpl(final byte listType, final int listSize) {
		this.listSize = listSize;
		this.listType = listType;
	}

	/**
	 * Method is used to get epgPromo object.
	 *
	 * @return epgPromo object
	 *         NULL if fail to fetch epgPromo from Native.
	 */
	public Object get(final int index) throws IndexOutOfBoundsException, NoSuchElementException {
		int ret = JNI.ERROR;
		if (index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		final EPGPromoImpl epgPromo = new EPGPromoImpl();
		/* EPG passes 0 bases index, however Engine maintains 1 based index. */
		ret = natGetEPGPromoAtIndex(index+1, this.listType, epgPromo);
		if (ret == JNI.ERROR){
			throw new NoSuchElementException();
		}
		return (Object)epgPromo;
	}

	public boolean contains(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
		"add operation is not supported on read only list");
	}

	public boolean add(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
		"add operation is not supported on read only list");
	}

	public void add(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
		"add operation is not supported on read only list");
	}

	public Object set(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
		"set operation is not supported on read only list");
	}

	public Object remove(final int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
		"remove operation is not supported on read only list");
	}

	public boolean remove(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
		"remove operation is not supported on read only list");
	}

	public int size() {
		return this.listSize;
	}

	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
		"removeAll operation is not supported on read only list");
	}

	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
		"removeAll operation is not supported on read only list");
	}

	/* ** Native Functions ** */
	private static native int natGetEPGPromoAtIndex(int index, byte listType,
			EPGPromoImpl epgPromo);

}
//[FEATURE_PROMO_EX_SUPPORT_END]//

