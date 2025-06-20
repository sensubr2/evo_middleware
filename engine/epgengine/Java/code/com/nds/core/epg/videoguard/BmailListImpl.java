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
 *  Task/Module Name    :  com.nds.core.epg.videoguard
 *  File Name           :  BmailListImpl.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $Author:   dipankard  $Date:   May 29 2006 18:50:10  $
 *
 ******************************************************************************/

//[FEATURE_BMAIL_START]//
package com.nds.core.epg.videoguard;

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.videoguard.Bmail;
import com.nds.epg.videoguard.BmailException;
import com.nds.epg.videoguard.BmailFilter;
import com.nds.epg.videoguard.BmailList;

public class BmailListImpl extends ListIteratorImpl implements BmailList {

	public BmailListImpl(final BmailFilter bmfobj) throws BmailException {
		int isListCreated = JNI.ERROR;
		int size = -1;

		size = natCreateBmailList(bmfobj.getBmailFilterMask(), bmfobj
				.getBmailFilterDestinations(),bmfobj.getBmailSlotMask());
		if (size > 0) {
			for (int i = 0; i < size; i++) {
				this.add(new Integer(0));
			}
			isListCreated = natGetBmailList(this.getElementData(), size);
			if (isListCreated != JNI.OK) {
				throw new BmailException(BmailException.UNABLE_TO_CREATE_LIST);
			}
			this.setCurrentIndex(0);
		}

	}

	public Object previous() throws NoSuchElementException {
		Bmail bmail = null;
		try {
			bmail = new BmailImpl(((Integer) super.previous()).intValue());
		} catch (BmailException be) {
			throw new NoSuchElementException();
		}
		return bmail;
	}

	public Object next() throws NoSuchElementException {
		Bmail bmail = null;
		try {
			bmail = new BmailImpl(((Integer) super.next()).intValue());
		} catch (BmailException be) {
			be.printStackTrace();
			throw new NoSuchElementException();
		}
		return bmail;
	}

	public Object elementAt(final int index) throws NoSuchElementException {
		Bmail bmail = null;
		try {
			bmail = new BmailImpl(((Integer) super.elementAt(index)).intValue());
		} catch (BmailException e) {
			throw new NoSuchElementException();
		}
		return bmail;
	}

	public Object getCurrentElement() throws NoSuchElementException {
		Bmail bmail = null;
		try {
			bmail = new BmailImpl(((Integer) super.getCurrentElement())
					.intValue());
		} catch (BmailException e) {
			throw new NoSuchElementException();
		}
		return bmail;
	}

	private Object[] getElementData() {
		return super.elementData;
	}

	/***************************************************************************
	 * NATIVE DECLARATION *
	 **************************************************************************/

	/**
	 * 
	 * @param bmail_filter
	 * @param destinations
	 * @param slot_mask
	 * @return
	 */
	private native static int natCreateBmailList(int bmail_filter,
			char[] destinations,int slot_mask);

	/**
	 * 
	 * @param list
	 * @return
	 */
	private native static int natGetBmailList(Object[] elementData, int size);

}
//[FEATURE_BMAIL_END]//
