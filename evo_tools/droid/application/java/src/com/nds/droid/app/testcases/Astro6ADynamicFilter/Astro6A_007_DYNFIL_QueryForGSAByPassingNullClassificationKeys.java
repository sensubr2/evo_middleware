package com.nds.droid.app.testcases.Astro6ADynamicFilter;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Query For GSA By Passing Null ClassificationKeys
 * 
 * */
public class Astro6A_007_DYNFIL_QueryForGSAByPassingNullClassificationKeys
		extends TestCase implements GlobalSearchListener {

	private String testcasename = "Astro6A_007_DYNFIL_QueryForGSAByPassingNullClassificationKeys  ";
	private boolean isTestCase;

	private boolean retrieveInitiated;
	private GlobalSearchResultList gsResult;
	private boolean recordedResult;
	private GlobalSearchProvider gsProvider = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testcasename + ":init start");
		boolean status = false;
		String keys[] = null;
		MetadataList classificationKeys = Astro6ADynamicFilterSuite.classificationKeys;
		if (classificationKeys != null && classificationKeys.size() > 0) {

			keys = new String[Astro6ADynamicFilterSuite.classificationKeys
					.size() + 1];

			for (int i = 0; i < classificationKeys.size(); i++) {
				keys[i] = (String) classificationKeys.get(i);
			}
		}

		GlobalSearchManager globalSearchManager = GlobalSearchManager
				.getInstance();

		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();

		try {

			globalSearchFilter
					.setRegionId(DynamicFilterHelper.TEST_CATALOGUE_ID_DROID_STRING);
			globalSearchFilter
					.setCatalogueId(DynamicFilterHelper.TEST_CATALOGUE_ID_DROID_INT);
			globalSearchFilter.setSource(SourceType.VOD);
			globalSearchFilter.setFilterClassificationKeys(keys);
			SortCriteria sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			gsProvider = globalSearchManager.getGlobalSearchProvider(
					globalSearchFilter, sortCriteria, this);

		} catch (IllegalArgumentException e) {
			TestLog.info(testcasename + "IllegalArgumentException");
			isTestCase = true;
		}

		TestLog.info(testcasename + ":inti end. status is ? " + status);
		return isTestCase;
	}

	public void execute() {
		TestLog.info(testcasename + ":excute start");

		try {
			gsProvider.dispose();
			TestLog.info(testcasename + ":excute : dispose called ");

			stall(DynamicFilterHelper.TEST_WAIT_FOR_40_SEC);
		} catch (GlobalSearchException e) {
			TestLog.info(testcasename
					+ "GlobalSearchException : while dispose "
					+ e.getMessageId());
		}

		TestLog.info(testcasename + ":excute : ends");
	}

	public void unInit() {
		TestLog.info(testcasename + ":unUnit start");

		if (isTestCase) {
			TestLog.info(testcasename + ":unUnit : Test case pass");
			setResult(PASS);
		} else {
			TestLog.info(testcasename + ":unUnit : Test case fail");
			setResult(FAIL);
		}

		TestLog.info(testcasename + ":unInit end");

	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testcasename + "onGlobalSearchClose : callback " + status);
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testcasename + "onGlobalSearchError : callback " + status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback " + status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info(testcasename + "onGlobalSearchRetrieval : callback");

		try {
			gsResult = globalSearchProvider.getSearchResultList();
			recordedResult = true;
		} catch (GlobalSearchException e) {
			TestLog.info(testcasename
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());
			recordedResult = false;
		}

		if (recordedResult == true) {
			TestLog.info(testcasename + "gsResult : size" + gsResult.size());

			for (int i = 0; i < gsResult.size(); i++) {
				SearchResultItem gsResultsOne = (SearchResultItem) gsResult
						.elementAt(i);
				TestLog.info("testcasename +CurrentIndex: "
						+ gsResult.getCurrentIndex());

				printGlobalSearchResult(gsResultsOne);
				int sourceOfResults = gsResultsOne.getContent().getSource();
				Content content = gsResultsOne.getContent();
				Event event = null;

				if (content.getSource() == ContentSourceType.TYPE_VOD) {
					event = (IPEvent) content;
					TestLog.info(testcasename + "VOD COntent " + event);
					if (event != null)
						isTestCase = true;

				}

				String eventName = event.getEventName();
				TestLog.info("eventName: " + eventName);

			}

		}

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		TestLog.info(testcasename + "onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info(testcasename + "SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info(testcasename + "SEARCH INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info(testcasename + "SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {

			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog
							.info(testcasename
									+ "onGlobalSearchStart: getPage() totalResultCount is :  "
									+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(5);

					globalSearchProvider.retrievePage(retrievalConfig);

					retrieveInitiated = true;
					TestLog.info("onGlobalSearchStart : retrive sucess "
							+ retrieveInitiated);
					stall(DynamicFilterHelper.TEST_WAIT_FOR_40_SEC);

				} catch (GlobalSearchException e) {
					TestLog
							.info(testcasename
									+ "onGlobalSearchStart: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}
			} else {
				TestLog
						.info(testcasename
								+ "onGlobalSearchStart :Globlas search provider is null");
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testcasename + "onGlobalSearchStop : callback " + status);
	}

	public static void printGlobalSearchResult(SearchResultItem gsResult) {
		DVBEventLocator evtLoc = null;
		DVBServiceLocator svcLoc = null;
		XTVEventLocator xtvLoc = null;

		TestLog.info("");
		if (gsResult != null) {
			TestLog.info("Is Collapsed: " + gsResult.isCollapsed());
			TestLog.info("Result Attributes: " + gsResult.getAttributes());
			TestLog.info("Relevency Score: " + gsResult.getRelevancyScore());
			TestLog.info("Content: " + gsResult.getContent());

			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());

				switch (content.getSource()) {
				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_CATCHUP_TV:
					IPEvent ipEvent = (IPEvent) content;
					String progIdStr = new String(Integer.toHexString(ipEvent
							.getEventProgramID()));
					TestLog.info("ProgId{in String}: " + progIdStr);
					TestLog.info("AssetTitle: " + ipEvent.getEventName());
					TestLog
							.info("AssetGroupId: "
									+ ipEvent.getGroupProgramID());
					TestLog
							.info("AssetDuration: "
									+ ipEvent.getEventDuration());
					TestLog.info("AssetRating: " + ipEvent.getEventRating());
					TestLog.info("AssetStartTime: "
							+ ipEvent.getEventStartTime());
					TestLog.info("AssetCatalogueId: "
							+ ipEvent.getEventCatalogID());
					TestLog.info("Thumbnail URL: " + ipEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + ipEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ ipEvent.getYearOfRelease());
					break;
				default:
					TestLog.info("Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}
	}
}
