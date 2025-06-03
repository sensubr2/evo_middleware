/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PDLLite         
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDL_ListAndDeleteDownLodedAsset.java            
 * 	 Author				:	 Ajayk                 
 * 	 Date				:	 Oct 10, 2015           
 *****************************************************************************/

package com.nds.droid.app.testcases.PDL;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVManager;

/*Dependency:- These test are dependent on PDL_BookAndDownLoadMultipleAsset.
 * 
 * Test to list all the downloaded asset and delete them.
 * Steps:- 1. Make a GSA request to list the downloaded asset.
 * 2.delete them one by one .
 * 3.make a SA Request again and check the count of Downloaded asset.
 * If it is equal to zero then PASS the test case else fail the test case.
 * 
 */
public class PDL_ListAndDeleteDownLodedAsset extends TestCase implements
		GlobalSearchListener {

	private static final int MAX_RESULTS = 10;
	private static final int PAGE_SIZE = 10;
	private static final int MAX_ASSET_LIST = 6;
	private String TN = "PDL_ListAndDeleteDownLodedAsset, ";
	private ContentOriginFilter[] originFilters;
	private DVRFilter[] dvrFilterArray;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;
	private EventLocator pdlDownloadedEventLoc;
	private XTVManager xtvManager;
	private boolean resultAlreadyRetieveOnce;
	private boolean resultCountZeroAfterDeletion;
	private int initialResultCount = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		log(TN + "init, start");
		setFilterForPlannerAsset();
		performSearch(gsFilter, sortCriteria);
		log(TN + "init, end ");
		stall(6000);
		return true;
	}

	public void execute() {
		log(TN + "execute, start");
		performSearch(gsFilter, sortCriteria);
		log(TN + "execute, end ");
	}

	public void unInit() {

		log(TN + " unInit starts and resultCountZeroAfterDeletion = "
				+ resultCountZeroAfterDeletion);
		cleanupCode();
		if ((resultCountZeroAfterDeletion == true)
				&& (initialResultCount == MAX_ASSET_LIST)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	private void cleanupCode() {
		xtvManager = null;
		pdlDownloadedEventLoc = null;
		gsResultList = null;
		gsFilter = null;
		sortCriteria = null;
		gsManger = null;
		if (gsProvider != null) {
			try {
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				log(TN + "GlobalSearchException on cleanupCode = "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}
	}

	private void performSearch(GlobalSearchFilter gsFilter2,
			SortCriteria sortCriteria2) {
		log(TN + "performSearch, start");

		try {
			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

			log(TN
					+ "performSearch, startSearch called >>>>>>>>>>>>>>>>>>>>>>>>>>>");
			gsProvider.startSearch();

		} catch (GlobalSearchException e) {
			log(TN
					+ "performSearch, !!!!! GlobalSearchException on startSearch = "
					+ e.getMessageId() + "e.getMessage = " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log(TN
					+ "performSearch, !!!!! IllegalArgumentException on getGlobalSearchProvider = "
					+ e.getMessage());
			e.printStackTrace();
		}

		log(TN + "performSearch, end");
	}

	private void log(String msg) {
		TestLog.debug(" ::  " + msg);

	}

	private void setFilterForPlannerAsset() {
		log(TN + "setFilterForPlannerAsset, start");
		originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];

		// set origin filters to list pdl downloaded assets
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);
		log(TN + "origin filters set");

		dvrFilterArray = new DVRFilter[1];
		dvrFilterArray[0] = DVRFilter.getDVRFilter();
		dvrFilterArray[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);
		dvrFilterArray[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK
						| ContentFilterConstants.EVENT_STATUS_FAILED_DOWNLOAD_MASK);
		dvrFilterArray[0]
				.setClassificationType(ContentFilterConstants.CONTENT_CLASSIFICATION_FILTER_MASK_REGULAR);
		log(TN + "dvrFilterArray set");

		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setDVRFilters(dvrFilterArray);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setTimeLimit(Constants.WAIT_TIME_6_SEC);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(MAX_RESULTS);
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

		log(TN + "setFilterForPlannerAsset, end");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchStart start, status = " + status);

		if (status == SearchStatus.INITIATED) {
			log(TN + "onGlobalSearchStart, Search INITIATED");
		}

		if (status == SearchStatus.IN_PROGRESS) {
			log(TN + "onGlobalSearchStart, Search IN_PROGRESS");
		}

		if (status == SearchStatus.COMPLETED) {
			log(TN
					+ "onGlobalSearchStart, Search COMPLETED <<<<<<<<<<<<<<<<<<<<<<<<<<");

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				log(TN + "onGlobalSearchStart, totalResultCount = "
						+ totalResultCount);

				log(TN + " resultretrieved = " + resultAlreadyRetieveOnce);
				if (resultAlreadyRetieveOnce == true) {
					resultCountZeroAfterDeletion = true;
					log(TN + "zeroResultCount = "
							+ resultCountZeroAfterDeletion);
				}
				resultAlreadyRetieveOnce = true;
				if (totalResultCount > 0) {
					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PAGE_SIZE);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					log(TN + "onGlobalSearchStart, retrievePage called");
					globalSearchProvider.retrievePage(retrievalConfig);
				} else {
					log(TN + "onGlobalSearchStart, ZERO result count !!!!!");

					// search stop incase of result = 0
					log(TN
							+ "onGlobalSearchRetrieval, stopSearch called on ZERO result count !!!!!!!!!!!!!");
					gsProvider.stopSearch();
				}
			} catch (GlobalSearchException e) {
				log(TN
						+ "onGlobalSearchStart, !!!!! GlobalSearchException on getResultCount or retrievePage "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				log(TN
						+ "onGlobalSearchStart, !!!!! IllegalArgumentException on retrievePage "
						+ e.getMessage());
				e.printStackTrace();
			}
		}

		log(TN + "onGlobalSearchStart end");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchClose, start, status = " + status);

		if (status == SearchStatus.DISPOSE_SUCCESS) {
			log(TN + "onGlobalSearchClose, Search DISPOSE_SUCCESS");
		}

		log(TN + "onGlobalSearchClose, end");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResult;

		log(TN + "onGlobalSearchRetrieval, start, status = " + status);

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			log(TN
					+ "onGlobalSearchRetrieval, !!!!! GlobalSearchException on getSearchResultList, id = "
					+ e.getMessageId());
		}
		log(TN + "onGlobalSearchRetrieval, gsResultList.size = "
				+ gsResultList.size());
		
		if ((gsResultList != null) && (gsResultList.size() > 0)) {
			initialResultCount = gsResultList.size();
			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);

				if (gsResult != null) {
					Content content = gsResult.getContent();

					if (content != null) {
						switch (content.getSource()) {

						case ContentSourceType.TYPE_DOWNLOADED:
							PDLEvent pdlEvent = (PDLEvent) content;

							log(TN
									+ "onGlobalSearchRetrieval, <<<<<<< list of PDL downloaded assets >>>>>>>");

							if (pdlEvent.getName() != null) {
								log(TN
										+ "onGlobalSearchRetrieval, pdl downloaded event name = "
										+ pdlEvent.getName());
								pdlDownloadedEventLoc = pdlEvent
										.getEventLocator();
								deletePdlDownloadedAsset(pdlDownloadedEventLoc);
							}
							break;

						default:
							log(TN
									+ "onGlobalSearchRetrieval, default case !!!!!");
							break;
						}
					}
				} else {
					log(TN + "onGlobalSearchRetrieval, NULL gsResult !!!!!");
				}
			}
		} else {
			log(TN
					+ "onGlobalSearchRetrieval, gsResultList is null OR gsResultList.size() is ZERO !!!!!");
			try {
				gsProvider.stopSearch();
			} catch (GlobalSearchException e) {
				log(TN + "GlobalSearchException on stoping global search = "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}

		log(TN + "onGlobalSearchRetrieval, end");
	}

	private void deletePdlDownloadedAsset(EventLocator pdlDownloadedEventLoc) {

		log(TN + "deletePdlDownloadedAsset, start");
		xtvManager = XTVManager.getInstance();
		if (xtvManager != null) {
			try {
				log(TN + "deletePdlDownloadedAsset, cancelXTVEvent called");
				xtvManager.cancelXTVEvent(pdlDownloadedEventLoc,
						CancelOption.DELETE);
			} catch (InvalidParameterException e) {
				log(TN
						+ "deletePdlDownloadedAsset, !!!!! InvalidParameterException on cancelXTVEvent  = "
						+ e.getMessage());
				e.printStackTrace();
			} catch (BookingException e) {
				log(TN
						+ "deletePdlDownloadedAsset, !!!!! BookingException on cancelXTVEvent = "
						+ e.getMessage());
				e.printStackTrace();
			}
		} else {
			log(TN + "deletePdlDownloadedAsset, xtvManager is null !!!!!");
		}

		log(TN + "deletePdlDownloadedAsset, end");
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchStop, start status = " + status);

		if (status == SearchStatus.STOP_SUCCESS) {
			log(TN + "onGlobalSearchStop, Search STOP_SUCCESS");
		}

		if (status == SearchStatus.STOP_FAILED) {
			log(TN + "onGlobalSearchStop, Search STOP_FAILED");
		}

		try {
			log(TN + "onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();
			gsProvider = null;
		} catch (GlobalSearchException e) {
			log(TN
					+ "onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}

		log(TN + "onGlobalSearchStop, end");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchError, start, status = " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchExpand, start, status = " + status);
	}
}
