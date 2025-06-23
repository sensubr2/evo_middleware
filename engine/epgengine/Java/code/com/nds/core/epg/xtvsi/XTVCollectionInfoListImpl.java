package com.nds.core.epg.xtvsi;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVCollectionInfoList;
import com.nds.epg.xtvsi.XTVCollectionFilter;

public class XTVCollectionInfoListImpl extends ListIteratorImpl implements
		XTVCollectionInfoList {

	/**
	 * Constructor of the XTV Collection Information list implementation.
	 */
	public XTVCollectionInfoListImpl(final XTVCollectionFilter filter)
			throws BookingException {
		int ret = JNI.ERROR;
		// Creates the Collection info list Cache and returns me the size.
		ret = natCreateXTVCollectionInfoListCache((XTVCollectionFilterImpl) filter);
		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.add(new XTVCollectionInfoImpl(filter
							.getCollectionType()));
				} catch (Exception e1) {
					ret = JNI.ERROR;
					break;
				}
			}
			// get the native data.
			ret = natGetXTVCollectionInfoList(filter.getCollectionType(), this
					.getListObjectArray(), 0, ret, filter.getCollectionQueryType());
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				ret = JNI.ERROR;
			}
		}
		natDestoryXTVCollectionInfoListCache(filter.getCollectionType());
		if (ret <= JNI.ERROR) {
			throw new BookingException(BookingException.LIST_CREATION_FALIED);
		}
	}

	/**
	 * **************************Native method decleration
	 * *******************************
	 */

	private static native int natCreateXTVCollectionInfoListCache(
			XTVCollectionFilterImpl filter);

	private static native int natGetXTVCollectionInfoList(int collectionType,
			Object obj[], int startIndex, int numItems, int collectionQueryType);

	private static native int natDestoryXTVCollectionInfoListCache(
			int collectionType);

}

