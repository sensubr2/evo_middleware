package com.nds.droid.app.helper;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceListFilter;

public class ServiceQueryHelper {

	public static void setEPGServiceListFilter(
			EPGServiceListFilter epgServiceListFilter)
			throws InvalidParameterException {

		setEPGServiceListFilter(epgServiceListFilter,
				EPGServiceListFilter.LIST_TYPE_AUTO,
				EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK);

	}

	public static void setEPGServiceListFilter(
			EPGServiceListFilter epgServiceListFilter, int listType,
			int networkType) throws InvalidParameterException {

		TestLog
				.debug("Inside ServiceListFactoryHelper.setEPGServiceListFilter()");

		if (epgServiceListFilter != null) {

			epgServiceListFilter.setListType(listType);
			TestLog.debug("Set List type as : " + listType);

			epgServiceListFilter.setNetworkType(networkType);
			TestLog.debug("Set Networktype as : " + networkType);
		}
	}

}
