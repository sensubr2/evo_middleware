/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.xtvsi       							*
 *  File Name           :  BookmarkListImpl.java           						*
 *  Author              :  Saravana Kumar                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with user fixed skip points.    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

//[FEATURE_BOOKMARKS_START]//
package com.nds.core.epg.xtvsi;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookmarkList;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * <p>
 * <code>BookmarkListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>BookmarkListImpl</code> will implements the <code>BookmarkList</code>
 * interface.
 * </p>
 */
public class BookmarkListImpl extends ListIteratorImpl implements BookmarkList {

	/**
	 * Constructor of the Bookmark list implementation.
	 * 
	 */
	public BookmarkListImpl() {
		/* Default Constructor */
	}

	/**
	 * 
	 * @param filter
	 * @throws BookingException
	 */
	public BookmarkListImpl(final XTVEventLocator evtLoc) throws BookingException {

		/* Create the History Info Cache list. */
		int ret = JNI.ERROR;
		int bookmarkListSize = natCreateBookmarkListCache(evtLoc);
		if (bookmarkListSize > 0) {
			/* get the native data. */
			final int bookmarksArray[] = new int[bookmarkListSize];
			ret = natGetBookmarkList(evtLoc, bookmarksArray, 0,
					bookmarkListSize);
			for (int i = 0; i < bookmarkListSize; i++) {
				try {
					this.add(new Integer(bookmarksArray[i]));
				} catch (Exception e1) {
					bookmarkListSize = JNI.ERROR;
					break;
				}
			}
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				ret = JNI.ERROR;
			}
		}

		if (ret <= JNI.ERROR) {
			throw new BookingException(BookingException.BOOKMARK_FAILED);
		}
	}

	// implementation of native bookmark list methods.
	private static native int natCreateBookmarkListCache(XTVEventLocator evtLoc);

	private static native int natGetBookmarkList(XTVEventLocator evtLoc,
			int[] bookmarksArray, int startIndex, int numItems);
}
//[FEATURE_BOOKMARKS_END]//
