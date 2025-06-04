/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            : MHC_DROID        
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrGsa    	  
 * 	File Name  				: Mrdvr_GSAHelperClass.java             
 * 	Author  				: SunilH                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrAggregateListing;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEvent;

/**
 * MRdvr Gsa Helper methods.
 * 
 * */
public class Mrdvr_GSAHelperClass {

	final static public int INVALID = -1;
	final static public long LONG_INVALID = 0;
	public static int PAGE_SIZE = 10;

	/**
	 * default contructor
	 */
	public Mrdvr_GSAHelperClass() {

	}

	/**
	 * param
	 * 
	 * 
	 * */
	public GlobalSearchProvider getSearchProvider(int sourceType,
			DVRFilter[] dvrFilters, int sortOrder, int sortType,
			GlobalSearchListener globalSearchListener, int contentViewedFilter,
			int contentResidentFilter) {

		GlobalSearchManager globalSearchManager = null;
		GlobalSearchProvider globalSearchProvider = null;
		GlobalSearchFilter globalSearchFilter = null;
		SortCriteria sortCriteria = null;

		TestLog
				.info("Mrdvr_GSAHelperClass: getSearchProvider() : Sort Order is "
						+ sortOrder);
		TestLog
				.info("Mrdvr_GSAHelperClass: getSearchProvider() : Sort Type is "
						+ sortType);

		TestLog
				.info("Mrdvr_GSAHelperClass: getSearchProvider() : contentViewedFilter is  "
						+ contentViewedFilter);
		TestLog
				.info("Mrdvr_GSAHelperClass: getSearchProvider() : contentResidentFilter is  "
						+ contentResidentFilter);

		if (sourceType > 0 && sortOrder > 0 && sortType > 0
				&& globalSearchListener != null
				&& contentViewedFilter >= INVALID
				&& contentResidentFilter >= INVALID) {

			/**
			 * get Global Search Listner
			 * */
			globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();

			/**
			 * set Threshold
			 * */
			globalSearchFilter.setThreshold(5);

			/**
			 * 
			 * filter for search source type
			 * */
			globalSearchFilter.setSource(sourceType);

			/**
			 * filter for content status i.e Fully recorded or partially
			 * recorded etc.
			 **/
			if (dvrFilters != null)
				globalSearchFilter.setDVRFilters(dvrFilters);

			/**
			 * TO set collapse result to be fetched.
			 * */
			// globalSearchFilter.collapseResults(true);

			/**
			 * filter for max result
			 * */
			// globalSearchFilter.setMaxResults(MrdvrGsaSuite.MAX_RESULTS);

			/**
			 * filter for Content Viewed status
			 * */
			if (contentViewedFilter != INVALID)
				globalSearchFilter.setContentViewedStatus(contentViewedFilter);

			/**
			 * filter for storage type of an event on HDD i.e Permanently and
			 * temporarily.
			 * 
			 * */
			if (contentResidentFilter != INVALID)
				globalSearchFilter
						.setContentResidentStatus(contentResidentFilter);

			/**
			 * Sort Criteria instance to set to Global search Filter and set
			 * order and type of sort
			 * */
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(sortOrder);
			sortCriteria.setType(sortType);

			globalSearchManager = GlobalSearchManager.getInstance();
			globalSearchProvider = globalSearchManager.getGlobalSearchProvider(
					globalSearchFilter, sortCriteria, globalSearchListener);

		} else {
			TestLog
					.info("Mrdvr_GSAHelperClass: Event status is invalid or sort type or sort order invalid or listner is null");
		}

		return globalSearchProvider;
	}

	public GlobalSearchProvider getSearchProvider(int sourceType,
			DVRFilter[] dvrFilters, int sortOrder, int sortType,
			GlobalSearchListener globalSearchListener, int contentViewedFilter,
			int contentResidentFilter, int thresholdLimit) {

		GlobalSearchManager globalSearchManager = null;
		GlobalSearchProvider globalSearchProvider = null;
		GlobalSearchFilter globalSearchFilter = null;
		SortCriteria sortCriteria = null;

		TestLog
				.info("Mrdvr_GSAHelperClass: getSearchProvider() : Sort Order is "
						+ sortOrder);
		TestLog
				.info("Mrdvr_GSAHelperClass: getSearchProvider() : Sort Type is "
						+ sortType);

		TestLog
				.info("Mrdvr_GSAHelperClass: getSearchProvider() : contentViewedFilter is  "
						+ contentViewedFilter);
		TestLog
				.info("Mrdvr_GSAHelperClass: getSearchProvider() : contentResidentFilter is  "
						+ contentResidentFilter);

		TestLog
				.info("Mrdvr_GSAHelperClass: getSearchProvider() : thresholdLimit is "
						+ thresholdLimit);

		if (sourceType > 0 && sortOrder > 0 && sortType > 0
				&& globalSearchListener != null
				&& contentViewedFilter >= INVALID
				&& contentResidentFilter >= INVALID) {

			/**
			 * get Global Search Listner
			 * */
			globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();

			/**
			 * set threshould limit
			 * */
			if (thresholdLimit != Mrdvr_GSAHelperClass.INVALID)
				globalSearchFilter.setThreshold(thresholdLimit);

			/**
			 * 
			 * filter for search source type
			 * */
			globalSearchFilter.setSource(sourceType);
			/**
			 * Extended Search Param for GSA to provide search item type and
			 * search server location URL.
			 * */

			if (dvrFilters != null)
				globalSearchFilter.setDVRFilters(dvrFilters);
			/**
			 * filter for max result
			 * */
			// globalSearchFilter.setMaxResults(MrdvrGsaSuite.MAX_RESULTS);

			/**
			 * filter for Content Viewed status
			 * */
			if (contentViewedFilter != INVALID)
				globalSearchFilter.setContentViewedStatus(contentViewedFilter);

			/**
			 * filter for storage type of an event on HDD i.e Permanently and
			 * temporarily.
			 * 
			 * */
			if (contentResidentFilter != INVALID)
				globalSearchFilter
						.setContentResidentStatus(contentResidentFilter);

			/**
			 * Sort Criteria instance to set to Global search Filter and set
			 * order and type of sort
			 * */

			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(sortOrder);
			sortCriteria.setType(sortType);

			globalSearchManager = GlobalSearchManager.getInstance();
			globalSearchProvider = globalSearchManager.getGlobalSearchProvider(
					globalSearchFilter, sortCriteria, globalSearchListener);

		} else {
			TestLog
					.info("Mrdvr_GSAHelperClass: Event status is invalid or sort type or sort order invalid or listner is null");
		}

		return globalSearchProvider;
	}

	/**
	 * method: getPage() param1: globalSearchProvider type GlobalSearchProvider
	 * param2: retrievalDirection type int method to retrieve page from
	 * globalSearchProvider after search completed
	 * */
	public boolean getPage(GlobalSearchProvider globalSearchProvider,
			int retrievalDirection) {

		boolean retrieveInitiated = false;
		RetrievalConfig retrievalConfig = null;

		TestLog.info("  retrievalDirection is " + retrievalDirection);

		if (globalSearchProvider != null) {

			try {

				retrievalConfig = new RetrievalConfig();
				retrievalConfig.setDirection(retrievalDirection);
				retrievalConfig.setSize(PAGE_SIZE);

				globalSearchProvider.retrievePage(retrievalConfig);

				retrieveInitiated = true;
				TestLog.info("Mrdvr_GSAHelperClass : retrive sucess "
						+ retrieveInitiated);

			} catch (GlobalSearchException e) {
				TestLog
						.info("Mrdvr_GSAHelperClass: GlobalSearchException : while retrive page   "
								+ e.getMessageId());
			}
		} else {
			TestLog
					.info("Mrdvr_GSAHelperClass :Globlas search provider is null");
		}

		return retrieveInitiated;
	}

	/**
	 * method to get GSDVRFilter
	 * */
	DVRFilter getGSDVRFilter(int bookingType, long eventStatus,
			int classifiactionType) {

		TestLog.info("Mrdvr_GSAHelperClass : getDVRFilters bookingType "
				+ bookingType + " eventStatus" + eventStatus
				+ " classifiactionType " + classifiactionType);

		DVRFilter dvrFilter = DVRFilter.getDVRFilter();
		TestLog.info("Mrdvr_GSAHelperClass : getGSDVRFilter() 0 ");

		if (bookingType != INVALID)
			dvrFilter.setBookingType(bookingType);

		if (bookingType != LONG_INVALID)
			dvrFilter.setEventStatus(eventStatus);

		if (classifiactionType != INVALID)
			dvrFilter.setClassificationType(classifiactionType);

		TestLog.info("Mrdvr_GSAHelperClass : getGSDVRFilter() end ");

		return dvrFilter;

	}

	/**
	 * Method to check the booking type results.
	 * 
	 * @param globalSearchProvider
	 *            GlobalSearchProvider
	 * 
	 * @param DVRFilter
	 *            DVRFilter
	 */
	public boolean checkForBookingType(
			GlobalSearchProvider globalSearchProvider, DVRFilter[] dvrFilters) {

		GlobalSearchResultList gsResultList = null;
		DVRFilter dvrfilter = null;
		int bookingType = -1;
		boolean isTestCasePass = false;
		if (globalSearchProvider != null && dvrFilters != null) {
			TestLog
					.info(" Mrdvr_GSAHelperClass: checkForBookingType() length of dvrfilter "
							+ dvrFilters.length);

			if (dvrFilters.length > 0) {
				dvrfilter = dvrFilters[0];
				bookingType = dvrfilter.getBookingType();
				TestLog
						.info(" Mrdvr_GSAHelperClass: checkForBookingType() bookingType "
								+ bookingType);
			}

			try {
				/**
				 * get result list
				 * */
				gsResultList = globalSearchProvider.getSearchResultList();
			} catch (GlobalSearchException e1) {
				TestLog
						.info(" Mrdvr_GSAHelperClass: GlobalSearchException while getting result list"
								+ e1.getMessageId());
			}

			if (gsResultList != null) {
				if (gsResultList.size() > 0) {
					/**
					 * print result list
					 * */
					MrdvrAggregateListingSuite
							.printGlobalSearchResultList(gsResultList);
					for (int index = 0; index < gsResultList.size(); index++) {
						SearchResultItem gsResultsOne = (SearchResultItem) gsResultList
								.elementAt(index);
						Content content = gsResultsOne.getContent();
						TestLog.info("Content Source " + content.getSource());
						TestLog.info("Content orgin " + content.getOrigin());

						if (content.getSource() == ContentSourceType.TYPE_RECORDED) {
							XTVEvent xtvEvent = (XTVEvent) content;

							try {
								int resultBookingType = xtvEvent
										.getEventBookingType();
								TestLog.info(" resultBookingType "
										+ resultBookingType);

								if (resultBookingType == bookingType) {
									TestLog.info("Booking type are matching ");

									isTestCasePass = true;
								} else {
									TestLog
											.info("booking type are not matching resultBookingType "
													+ resultBookingType
													+ " bookingType");
									isTestCasePass = false;
									break;
								}
								if (bookingType == ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_PUSH) {
									if (resultBookingType == BookingType.XPUSH) {
										isTestCasePass = true;
									}
								}
							} catch (BookingException e) {
								TestLog
										.info("BookingException while booking type "
												+ e.getMessageId());
							}
						} else if (content.getSource() == ContentSourceType.TYPE_PDL) {
							PDLEvent pdlEvent = (PDLEvent) content;

							try {
								if (pdlEvent.getEventBookingType() == bookingType) {
									TestLog.info("Booking type are matching ");
									isTestCasePass = true;
								} else {
									TestLog
											.info("booking type are not matching");
									isTestCasePass = false;
									break;
								}
							} catch (BookingException e) {
								TestLog
										.info("BookingException while booking type "
												+ e.getMessageId());
							}
						}

					}

				} else {
					/**
					 * pass test case is result list is zero , because we are
					 * checking for booking type
					 * */
					isTestCasePass = true;
				}

			}

		} else {
			TestLog
					.info("Mrdvr_GSAHelperClass checkForBookingType() globalsearchprovider or dvrfilter are null");
		}

		return isTestCasePass;
	}

	/**
	 * @param gsResultList
	 * @param sequenceName
	 * @return true/ false
	 */
	public static boolean checkForClassificationType(
			GlobalSearchResultList gsResultList, int classificationType) {
		boolean isTestCasePass = false;
		for (int i = 0; i < gsResultList.size(); i++) {
			SearchResultItem gsResultsOne = (SearchResultItem) gsResultList
					.elementAt(i);
			Content content = gsResultsOne.getContent();
			TestLog.info("Content Source " + content.getSource());
			TestLog.info("Content orgin " + content.getOrigin());
			if (content.getSource() == ContentSourceType.TYPE_RECORDED) {
				XTVEvent xtvEvent = (XTVEvent) content;

				try {
					if (xtvEvent.getEventBookingType() == classificationType) {
						TestLog.info("Booking type are matching ");
						isTestCasePass = true;
					} else {
						TestLog.info("booking type are not matching");
						isTestCasePass = false;
						break;
					}
				} catch (BookingException e) {
					TestLog.info("BookingException while booking type "
							+ e.getMessageId());
				}
			}

		}

		return isTestCasePass;
	}

}
