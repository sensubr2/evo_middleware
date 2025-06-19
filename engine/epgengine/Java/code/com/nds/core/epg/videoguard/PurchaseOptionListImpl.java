/****************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine. 
 *  Task/Module Name    :  com.nds.core.epg.videoguard
 *  File Name           :  PurchaseOptionListImpl.java
 *  Author              :  Latish Gianchandani
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   latishg  $$Date:   Oct 16 2006 15:41:44  $
 *
 ******************************************************************************/

package com.nds.core.epg.videoguard;

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.videoguard.PurchaseOptionFilter;
import com.nds.epg.videoguard.PurchaseOptionList;
import com.nds.epg.videoguard.VideoGuardException;

/**
 * <code>PurchasOptionList</code> represents the list of purchase options
 * available. This interface provides iteration through all the PurchaseOption
 * objects. PurchaseOptionList is a ListIterator, it supports all the
 * ListIterator functionality.
 * 
 */

public class PurchaseOptionListImpl extends ListIteratorImpl implements
		PurchaseOptionList {

	private Locator locator;

	/**
	 * Default constructor.
	 */
	public PurchaseOptionListImpl() {
		/* Default Constructor */
	}

	/**
	 * Constructor.
	 * 
	 * @param eventLocator
	 * @param filter
	 * @throws VideoGuardException
	 * @throws InvalidParameterException
	 */
	public PurchaseOptionListImpl(final Locator locator,
			final PurchaseOptionFilter filter) throws VideoGuardException,
			InvalidParameterException {

		if (locator == null || filter == null) {
			throw new InvalidParameterException(0);
		}
		int isListCreated = JNI.ERROR;
		final int size = natCreatePurchaseOptionList(locator, filter);
		if (size > 0) {
			for (int i = 0; i < size; i++) {
				this.add(new Integer(0));
			}
			isListCreated = natGetPurchaseOptionList(locator, filter, this
					.getElementData(), 0, size);

			natDestroyOptionList(locator, filter);
			if (isListCreated != JNI.OK) {
				throw new VideoGuardException(
						VideoGuardException.UNABLE_TO_CREATE_PURCHASE_LIST);
			}
			this.setCurrentIndex(0);
			this.locator = locator;
		}

	}

	public Object previous() throws NoSuchElementException {
		return getPurchaseOption(((Integer) super.previous()).intValue());
	}

	public Object next() throws NoSuchElementException {
		return getPurchaseOption(((Integer) super.next()).intValue());
	}

	public Object elementAt(final int idx) throws NoSuchElementException {
		return getPurchaseOption(((Integer) super.elementAt(idx)).intValue());
	}

	public Object getCurrentElement() throws NoSuchElementException {
		return getPurchaseOption(((Integer) super.getCurrentElement())
				.intValue());
	}

	/**
	 * Get all elements of the list in an array.
	 * 
	 * @return Object array of the list items.
	 */
	private Object[] getElementData() {
		return super.elementData;
	}

	private PurchaseOption getPurchaseOption(final int index)
			throws NoSuchElementException {
		PurchaseOption purchaseOption = null;

		try {
			purchaseOption = new PurchaseOptionImpl(this.locator, index);
		} catch (VideoGuardException e) {
			/*ULive01105537: Do Nothing: Should give NULL Purchaseoption object on VideoGuardException */
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			throw new NoSuchElementException();
		}
		return purchaseOption;
	}

	/**
	 * 
	 * @param locator
	 * @param filter
	 * @return
	 */
	private static native int natCreatePurchaseOptionList(Locator locator,
			PurchaseOptionFilter filter);

	/**
	 * 
	 * @param locator
	 * @param filter
	 * @param elementData
	 * @param startIndex
	 * @param size
	 * @return
	 */
	private static native int natGetPurchaseOptionList(Locator locator,
			PurchaseOptionFilter filter, Object[] elementData, int startIndex,
			int size);

	private static native int natDestroyOptionList(Locator locator,
			PurchaseOptionFilter filter);

}
