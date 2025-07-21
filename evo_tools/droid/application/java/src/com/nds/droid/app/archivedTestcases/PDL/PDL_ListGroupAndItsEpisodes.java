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
 * 	 File Name			:	 PDL_ListGroupAndItsEpisodes.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Jun 10, 2015           
 *****************************************************************************/

package com.nds.droid.app.testcases.PDL;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.xtvsi.IPEvent;

/**
 * Title: Test to perform search operation to 1) List Group asset 2) List
 * episodes of Group asset along with Title, Start time and Duration for
 * episodes. Note: here search string("group21") is configured in droid.cfg as
 * per viasat CMDC config
 * 
 * steps: 1) Configure global search filter to list Group asset and perform the
 * search 2) Configure global search filter along with parent group locator to
 * list Group episodes and perform the search 3) for episodes, get episode
 * Title, episode start time and episode duration
 * 
 * validation: 1) Search should be complete 2) Search retrieval should have > 0
 * results(should list group asset that is configured in droid.cfg file) 3)
 * should list the episodes of group and should have valid Title, start time and
 * duration to pass testcase
 * 
 */

public class PDL_ListGroupAndItsEpisodes extends TestCase implements
		GlobalSearchListener {

	private String TN = "PDL_ListGroupAndItsEpisodes, ";

	public static final int MAX_RESULTS = 100;
	private static final int PAGE_SIZE = 50;

	private GlobalSearchFilter gsFilter;
	private GlobalSearchFilter gsFilter1;
	private SortCriteria sortCriteria;
	private ContentOriginFilter[] originFilters = null;

	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;

	private int gsTotalResultCount = 0;

	private Locator groupLocator;
	private boolean groupListAvailable = false;
	private int groupListCount = 0;
	private boolean groupEpisodesAvailable = false;
	private int groupEpisodesCount = 0;
	private boolean nonNullEpisodeName = true;
	private boolean nonZeroEpisodeStartTime = true;
	private boolean nonZeroEpisodeDuration = true;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		TestLog.info(TN + "init, start, pdlliteSetupReady = "
				+ PDLSuite.pdlliteSetupReady);

		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilter(originFilters);

		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		gsFilterForGroup(gsFilter, originFilters);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);

		// perform search for listing group assets
		TestLog.info(TN + "init, performSearch for Group List");
		performSearch(gsFilter, sortCriteria);

		status = true;
		stall(Constants.WAIT_TIME_10_SEC);

		TestLog.info(TN + "init, end");
		return status;
	}

	public void execute() {
		TestLog.info(TN + "execute, start, groupListAvailable = "
				+ groupListAvailable);

		// perform search to get episodes of group if group list is available
		if (groupListAvailable == true) {

			// set global search filters
			gsFilter1 = GlobalSearchFilter.getGlobalSearchFilter();
			gsFilterForGroupEpisodes(gsFilter1, originFilters);

			// perform search for listing group episodes
			TestLog.info(TN + "execute, performSearch for Group Episodes");
			performSearch(gsFilter1, sortCriteria);

			stall(Constants.WAIT_TIME_10_SEC);
		} else {
			TestLog.info(TN
					+ "execute, Group list not available :(, groupListAvailable = "
					+ groupListAvailable);
		}

		TestLog.info(TN + "execute, end");
	}

	public void unInit() {
		TestLog.info(TN + "unInit, Entry");
		validation();
		cleanup();
		TestLog.info(TN + "unInit, end");
	}

	private void setOriginFilter(ContentOriginFilter[] originFilters) {
		TestLog.info(TN + "setOriginFilter, start");

		int[] origins = new int[1];

		// set origin filters
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.VOD);
		origins[0] = ContentOriginType.REMOTE_NETWORK;
		originFilters[0].setOrigin(origins);

		TestLog.info(TN + "setOriginFilter, end");
	}

	private void gsFilterForGroup(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters) {
		TestLog.info(TN + "gsFilterForGroup, start");

		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GROUP);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setRegionId(PDLSuite.regionID);
		gsFilter.setCatalogueId(PDLSuite.catalogueID);
		gsFilter.setClassificationId(PDLSuite.classificationID);
		gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(MAX_RESULTS);
		gsFilter.setSearchString(PDLSuite.searchString);
		gsFilter.setSearchField(SearchFields.TITLE);

		TestLog.info(TN + "gsFilterForGroup, end");
	}

	private void gsFilterForGroupEpisodes(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters) {
		TestLog.info(TN + "gsFilterForGroupEpisodes, start");

		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setRegionId(PDLSuite.regionID);
		gsFilter.setCatalogueId(PDLSuite.catalogueID);
		gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(MAX_RESULTS);
		gsFilter.setSearchField(SearchFields.TITLE);
		try {
			gsFilter.setGroupContentLocator(groupLocator);
		} catch (IllegalArgumentException e) {
			TestLog.info(TN
					+ "gsFilterForGroupEpisodes, IllegalArgumentException while setGroupContentLocator getMessage = "
					+ e.getMessage());

			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.info(TN
					+ "gsFilterForGroupEpisodes, InvalidLocatorException while setGroupContentLocator getMessage = "
					+ e.getMessage());

			e.printStackTrace();
		}

		TestLog.info(TN + "gsFilterForGroupEpisodes, end");
	}

	private void setSortCriteria(SortCriteria sortCriteria) {
		TestLog.info(TN + "setSortCriteria, start");

		sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

		TestLog.info(TN + "setSortCriteria, end");
	}

	private void performSearch(GlobalSearchFilter gsFilter,
			SortCriteria sortCriteria) {
		TestLog.info(TN + "performSearch, start");

		try {
			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

			TestLog.info(TN + "performSearch, startSearch called");
			gsProvider.startSearch();

		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "performSearch, GlobalSearchException while startSearch = "
					+ e.getMessageId() + "e.getMessage: " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info(TN
					+ "performSearch, IllegalArgumentException on getGlobalSearchProvider = "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.info(TN + "performSearch, end");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchClose, start, status = " + status);

		if (status == SearchStatus.DISPOSE_SUCCESS) {
			TestLog.info(TN + "onGlobalSearchClose, Search DISPOSE_SUCCESS");
		}

		TestLog.info(TN + "onGlobalSearchClose, end");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchError, start, status = " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchExpand, start, status = " + status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResult;

		TestLog.info(TN + "onGlobalSearchRetrieval, start, status = " + status);

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchRetrieval, GlobalSearchException getSearchResultList, id = "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			TestLog.info(TN + "onGlobalSearchRetrieval, gsResultList.size = "
					+ gsResultList.size());
		}

		if ((gsResultList != null) && (gsResultList.size() > 0)) {

			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);

				if (gsResult != null) {
					Content content = gsResult.getContent();

					if (content != null) {
						// enable below log on failure to debug
						TestLog.info(TN
								+ "onGlobalSearchRetrieval, Content Source = "
								+ content.getSource());

						switch (content.getSource()) {

						case ContentSourceType.TYPE_GROUP:
							groupListAvailable = true;
							groupListCount++;

							try {
								GroupContent event = (GroupContent) content;
								groupLocator = event.getLocator();
								Locator parentLocator = event
										.getParentLocator();

								TestLog.info(TN
										+ "onGlobalSearchRetrieval, groupLocator = "
										+ groupLocator);
								TestLog.info(TN
										+ "onGlobalSearchRetrieval, parentLocator = "
										+ parentLocator);
								if (null != event.getTitle()) {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, group title["
											+ i + "] = " + event.getTitle());
								}
							} catch (Exception e) {
								TestLog.info(TN
										+ "onGlobalSearchRetrieval, execption onGlobalSearchRetrieval "
										+ e.getMessage());
								e.printStackTrace();
							}
							break;

						case ContentSourceType.TYPE_VOD:
							TestLog.info(TN
									+ "onGlobalSearchRetrieval, TYPE_VOD ");
							groupEpisodesAvailable = true;
							groupEpisodesCount++;

							try {
								IPEvent event = (IPEvent) content;

								// get episodes title
								if (null != event.getEpisodeTitle()) {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, Episode title["
											+ i + "] = "
											+ event.getEpisodeTitle());
								} else {
									nonNullEpisodeName = false;
								}

								// get episodes start time
								if (event.getEventStartTime() != 0) {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, Episode start time["
											+ i
											+ "] = "
											+ event.getEventStartTime()
											+ "[hrs:min:sec]["
											+ EPGTime.getHour(event
													.getEventStartTime())
											+ ":"
											+ EPGTime.getMinute(event
													.getEventStartTime())
											+ ":"
											+ EPGTime.getSecond(event
													.getEventStartTime())
											+ "]"
											+ "[doy:dom:dow]["
											+ EPGTime.getDayOfYear(event
													.getEventStartTime())
											+ ":"
											+ EPGTime.getDayOfMonth(event
													.getEventStartTime())
											+ ":"
											+ EPGTime.getDayOfWeek(event
													.getEventStartTime()) + "]");

								} else {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, ZERO :( Episode start time["
											+ i + "] = "
											+ event.getEventStartTime());
									nonZeroEpisodeStartTime = false;
								}

								// get episodes duration
								if (event.getEventDuration() != 0) {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, Episode duration["
											+ i + "] = "
											+ event.getEventDuration());
								} else {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, ZERO :( Episode duration["
											+ i + "] = "
											+ event.getEventDuration());
									nonZeroEpisodeDuration = false;
								}

							} catch (Exception e) {
								TestLog.info(TN
										+ "onGlobalSearchRetrieval, execption onGlobalSearchRetrieval "
										+ e.getMessage());
								e.printStackTrace();
							}

							break;

						default:
							TestLog.info(TN
									+ "onGlobalSearchRetrieval, default case");
							break;
						}
					}
				} else {
					TestLog.info(TN + "onGlobalSearchRetrieval, NULL gsResult");
				}
			}
		}

		try {
			TestLog.info(TN
					+ "onGlobalSearchRetrieval, gsProvider.stopSearch called");
			gsProvider.stopSearch();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchRetrieval, GlobalSearchException for gsProvider.stopSearch = "
					+ e.getMessage());
			e.printStackTrace();
		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchStart start, status = " + status);

		if (status == SearchStatus.INITIATED) {
			TestLog.info(TN + "onGlobalSearchStart, Search INITIATED");
		}

		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info(TN + "onGlobalSearchStart, Search IN_PROGRESS");
		}

		if (status == SearchStatus.COMPLETED) {
			TestLog.info(TN + "onGlobalSearchStart, Search COMPLETED");

			try {
				gsTotalResultCount = globalSearchProvider.getResultCount();
				TestLog.info(TN + "onGlobalSearchStart, gsTotalResultCount = "
						+ gsTotalResultCount);

				if (gsTotalResultCount > 0) {
					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PAGE_SIZE);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					globalSearchProvider.retrievePage(retrievalConfig);
				} else {
					TestLog.info(TN + "onGlobalSearchStart, ZERO result count");

					// stop incase result = 0
					try {
						TestLog.info(TN
								+ "onGlobalSearchRetrieval, gsProvider.stopSearch called");
						gsProvider.stopSearch();
					} catch (GlobalSearchException e) {
						TestLog.info(TN
								+ "onGlobalSearchRetrieval, GlobalSearchException for gsProvider.stopSearch = "
								+ e.getMessage());
						e.printStackTrace();
					}
				}
			} catch (GlobalSearchException e) {
				TestLog.info(TN
						+ "onGlobalSearchStart, GlobalSearchException : while gsTotalResultCount or retrievePage "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				TestLog.info(TN
						+ "onGlobalSearchStart, IllegalArgumentException : while retrievePage "
						+ e.getMessage());
				e.printStackTrace();
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchStop, start status = " + status);

		if (status == SearchStatus.STOP_SUCCESS) {
			TestLog.info(TN + "onGlobalSearchStop, Search STOP_SUCCESS");
		}

		if (status == SearchStatus.STOP_FAILED) {
			TestLog.info(TN + "onGlobalSearchStop, Search STOP_FAILED");
		}

		try {
			TestLog.info(TN + "onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.info(TN + "onGlobalSearchStop, end");
	}

	private void validation() {
		TestLog.info(TN + "validation, start");

		TestLog.info(TN + "validation, groupListAvailable = "
				+ groupListAvailable + ", groupListCount = " + groupListCount);
		TestLog.info(TN + "validation, groupEpisodesAvailable = "
				+ groupEpisodesAvailable + ", groupEpisodesCount = "
				+ groupEpisodesCount);
		TestLog.info(TN + "validation, nonNullEpisodeName = "
				+ nonNullEpisodeName);
		TestLog.info(TN + "validation, nonZeroEpisodeStartTime = "
				+ nonZeroEpisodeStartTime);
		TestLog.info(TN + "validation, nonZeroEpisodeDuration = "
				+ nonZeroEpisodeDuration);

		if ((groupListAvailable == true) && (groupListCount > 0)
				&& (groupEpisodesAvailable == true) && (groupEpisodesCount > 0)
				&& (nonNullEpisodeName == true)
				&& (nonZeroEpisodeStartTime == true)
				&& (nonZeroEpisodeDuration == true)) {
			TestLog.info(TN + "validation, Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(TN + "validation, Test case FAIL");
			setResult(FAIL);
		}
		TestLog.info(TN + "validation, end");
	}

	private void cleanup() {
		TestLog.info(TN + "cleanup, start");

		if (gsProvider != null) {
			try {
				TestLog.info(TN + "cleanup, gsProvider.dispose called");
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(TN + "cleanup, GlobalSearchException"
						+ e.getMessageId());
			}
		}

		gsFilter = null;
		gsFilter1 = null;
		sortCriteria = null;
		originFilters = null;
		gsManger = null;
		gsProvider = null;
		gsResultList = null;

		System.gc();

		TestLog.info(TN + "cleanup, end");
	}
}
