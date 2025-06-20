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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.cam									*
 *  File Name           :  CAMListImpl.java     								*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  List of CAMs											*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   latishg  $$Date:   Dec 15 2006 15:47:46  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_CAM_START]//

package com.nds.core.epg.videoguard.cam;

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.videoguard.cam.CAMException;
import com.nds.epg.videoguard.cam.CAMInfo;
import com.nds.epg.videoguard.cam.CAMList;

public class CAMListImpl extends ListIteratorImpl implements CAMList {

	public CAMListImpl() throws CAMException {

		int isListCreated = JNI.ERROR;
		final int size = natCreateCAMList();
		if (size > 0) {
			for (int i = 0; i < size; i++) {
				this.add(new Integer(0));
			}
			isListCreated = natGetCAMList(this.getElementData(), 0, size);

			natDestroyCAMList();
			if (isListCreated != JNI.OK) {
				throw new CAMException(CAMException.CAM_LIST_CREATION_FAILED);
			}
		}
	}

	/**
	 * Get all elements of the list in an array.
	 * 
	 * @return Object array of the list items.
	 */
	private Object[] getElementData() {
		return super.elementData;
	}

	public Object previous() throws NoSuchElementException {
		return getCAMInfo(((Integer) super.previous()).intValue());
	}

	public Object next() throws NoSuchElementException {
		return getCAMInfo(((Integer) super.next()).intValue());
	}

	public Object elementAt(int index) throws NoSuchElementException {
		return getCAMInfo(((Integer) super.elementAt(index)).intValue());
	}

	public Object getCurrentElement() throws NoSuchElementException {
		return getCAMInfo(((Integer) super.getCurrentElement()).intValue());
	}

	private CAMInfo getCAMInfo(int camID) throws NoSuchElementException {
		CAMInfo camInfo = null;

		try {
			camInfo = new CAMInfoImpl(camID);
		} catch (InvalidParameterException e) {
			throw new NoSuchElementException();
		} catch (CAMException e) {
			throw new NoSuchElementException();
		}

		return camInfo;
	}

	private static native int natCreateCAMList();

	private static native int natGetCAMList(Object[] elementData,
			int startIndex, int size);

	private static native int natDestroyCAMList();
}
//[FEATURE_CAM_END]//
