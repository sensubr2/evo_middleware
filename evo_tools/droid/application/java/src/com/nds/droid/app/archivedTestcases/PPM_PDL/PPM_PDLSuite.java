/**
 * 
 */
package com.nds.droid.app.testcases.PPM_PDL;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.xtvsi.IPEvent;

/**
 * @author SilambarasanM PDLSuite Init() : Start a GSA query to list all the
 *         free PDL asset available
 * 
 */
public class PPM_PDLSuite extends Suite implements GlobalSearchListener,
		TimerListener {

	private String suiteName = "PPM_PDLSuite";
	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	SearchResultItem gsResultsOne = null;

	private boolean pdlResult;

	private boolean retrieveInitiated;

	private Content content;

	private TimerManager timerManager;

	public static IPEvent ShortPDLEventList[] = null;
	public static IPEvent MaximumPDLEventList[] = null;

	public final static String DBS_REGIONID = "24833";
	public final static int DBS_CATALOGUEID = 24833;

	public static final String REGIONID = DBS_REGIONID;
	public static final int CATALOGUEID = DBS_CATALOGUEID;

	public void init(TestCaseParam param) {
		try {
			TestLog.info(suiteName + "Init started");

			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			timerManager = TimerManager.getInstace();
			ShortPDLEventList = new IPEvent[5];
			MaximumPDLEventList = new IPEvent[13];

			gsFilter.setMaxResults(50);
			gsFilter.setRegionId(REGIONID);
			gsFilter.setCatalogueId(CATALOGUEID);

			gsFilter.setSearchField(SearchFields.TITLE);
			gsFilter.setLanguage(4, ISO639Lang.English);
			gsFilter.setSource(SourceType.VOD);
			gsFilter.setSearchString("CIFTA");
			gsFilter.setTimeLimit(3 * 60 * 1000);
			/* Sort Filter. */
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

		} catch (Exception e) {
			TestLog.info(suiteName + "Exception raised in init()");
		}

		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.info(suiteName + "init[] InvalidParameterException"
					+ e.getMessageId());
		}

		stall(PPMContantFields.WAIT_FOR_PDL_CONFIG);
		timerManager.setWaitTime(2 * 60 * 1000);

	}

	public void unInit() {

		TestLog.info(suiteName + "unInit[] Entry");
		if (gsProvider != null)
			try {
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(suiteName + "unInit[] GlobalSearchException"
						+ e.getMessageId());
			}

		timerManager.deRegisterTimerListener(this);
		gsManager = null;
		gsProvider = null;
		gsFilter = null;
		gsManager = null;
		sortCriteria = null;
		ShortPDLEventList = null;
		MaximumPDLEventList = null;
		gsResult = null;

		TestLog.info(suiteName + "unInit[] Exit");
	}

	public void waitTimeComplete() {

		TestLog.info("Inside waitTimeComplete()");

		try {

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this); // wait for 3 minutes
			gsProvider.startSearch();
			TestLog.info("start search ");
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException  raised: While search start "
					+ e.getMessageId());
		}

		TestLog.info("End waitTimeComplete()");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(suiteName + " " + "onGlobalSearchError ");
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info("onGlobalSearchRetrieval : sucess " + status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();
			pdlResult = true;
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results"
					+ e.getMessageId());
			pdlResult = false;
		}
		int eventIndex = 0;
		if (pdlResult) {
			for (int i = 0; i < gsResult.size(); i++) {
				if (i == 13)
					break;
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info("CurrentIndex: " + gsResult.getCurrentIndex());

				// GlobalSearchSuite.printGlobalSearchResult(gsResultsOne);

				content = gsResultsOne.getContent();
				IPEvent event = null;

				if (content.getSource() == ContentSourceType.TYPE_VOD) {
					event = (IPEvent) content;

					if ((event.getEventDuration() <= (3 * 60 * 1000))
							&& (eventIndex < 5)) {

						ShortPDLEventList[eventIndex] = event;
						TestLog.info("Short PDL Event Name: "
								+ event.getEventName());
						TestLog.info("Short PDL Event Duration: "
								+ (event.getEventDuration() / (60 * 1000))
								+ "mins");

						eventIndex++;

					}

					MaximumPDLEventList[i] = event;

					try {
						if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA1")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");
							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/nffstore/nffstore/nffstore/dbsvod.com/MOVIE/what.nff");
						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA10")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");
							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/nffstore/nffstore/nffstore/dbsvod.com/MOVIE/what.nff");

						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA11")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");
							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/maria.nff");
						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA12")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");
							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/rapid.nff");

						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA13")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");
							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/nffstore/nffstore/nffstore/dbsvod.com/MOVIE/what.nff");

						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA14")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");

							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/maria.nff");
						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA15")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");
							MaximumPDLEventList[i]
									.setEventURL("http://10.201.219.3/4GB.nff");

						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA16")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");

							MaximumPDLEventList[i]
									.setEventURL("http://10.201.219.3/4GB.nff");
						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA17")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");
							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/nffstore/nffstore/nffstore/dbsvod.com/MOVIE/what.nff");

						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA18")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");

							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/nffstore/nffstore/nffstore/dbsvod.com/MOVIE/what.nff");
						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA19")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");
							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/nffstore/nffstore/nffstore/dbsvod.com/MOVIE/what.nff");

						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA3")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");
							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/nffstore/nffstore/nffstore/dbsvod.com/MOVIE/what.nff");

						} else if ((MaximumPDLEventList[i].getEventName())
								.equals("CIFTA4")) {
							TestLog.info("PDL Event Name: "
									+ event.getEventName());
							TestLog.info("PDL Event Duration: "
									+ (event.getEventDuration() / (60 * 1000))
									+ "mins");
							MaximumPDLEventList[i]
									.setEventURL("http://10.201.253.131/what.nff");

						}
					} catch (Exception e) {

						TestLog.info("Exception in setting URL "
								+ e.getMessage());
					}

					try {
						ShortPDLEventList[0]
								.setEventURL("http://10.201.253.131/nffstore/nffstore/nffstore/dbsvod.com/MOVIE/what.nff");
					} catch (InvalidParameterException e) {
						TestLog.info("InvalidParameterException: "
								+ e.getMessageId());
					}

				}

			}
		}
		/* Got the retrieve success notification. Stop the timer. */
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		TestLog.info("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info("SEARCH IN_PROGRESS");

		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info("SEARCH  INITIATED");

		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info("SEARCH COMPLETED");

		}
		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve first page. */

			retrieveStatus = getPage(15, RetrievalDirection.FIRST_PAGE,
					globalSearchProvider);
			retrieveInitiated = true;
			TestLog.info(" :onGlobalSearchStart() retrievalSucess "
					+ retrieveStatus);

			if (retrieveStatus) {
				stall(PPMContantFields.GSA_WIATING_TIME);
			} else {
				stall(PPMContantFields.CLEAR_WAITING_TIME);
			}

		}

	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStop : callback");
	}

	private boolean getPage(int retrievalSize, int retrievalDirection,
			GlobalSearchProvider globalSearchProvider) {
		boolean retrieveInitiated = false;

		TestLog.info(suiteName + " getPage()  retrievalDirection is "
				+ retrievalDirection);

		if (globalSearchProvider != null) {
			try {
				int totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info(suiteName + " :getPage() :totalResultCount is :  "
						+ totalResultCount);

				RetrievalConfig retrievalConfig = new RetrievalConfig();

				retrievalConfig.setDirection(retrievalDirection);

				retrievalConfig.setSize(retrievalSize);

				globalSearchProvider.retrievePage(retrievalConfig);

				retrieveInitiated = true;
				TestLog.info(suiteName + " : getPage() : retrive sucess "
						+ retrieveInitiated);
			} catch (GlobalSearchException e) {
				TestLog.info(suiteName
						+ ": getPage() :  GlobalSearchException : while retrive page   "
						+ e.getMessageId());
			}
		} else {
			TestLog.info(suiteName
					+ " getPage()  : Global search provider is null");
		}

		return retrieveInitiated;
	}

}
