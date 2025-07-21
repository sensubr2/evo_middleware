package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/* start global search to search from source SourceType.RECORDED : and string fields Title 
 *
 *  i.e  Start Global Search with search fields is other than title and  synopsis and get the search results.
 */
public class GlobalSearch4c extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	private int timeLimit;

	private String searchString;

	private int source;

	private int searchField;

	private TestCaseParam tcp;

	private boolean recordedResult;

	private SearchResultItem gsResultsOne;

	private int sourceOfResults;

	private boolean status = false;

	private int maxEventNumber;

	private boolean retrieveInitiated = false;

	private XTVEventFilter xEventFilter;
	private XTVManager xtvMgr;
	private XTVEventList xtvEventList;
	private DiskEvent firstEvent;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("Init started");
			tcp = param;
			xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xtvMgr = XTVManager.getInstance();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter,
					XTVSortType.EVENT_START_TIME);
			TestLog.info("xtvEventList size-->" + xtvEventList.size());
			if ((xtvEventList == null) || (xtvEventList.size() < 0)) {
				TestLog.info("recorded event list size is less than two");
				return false;
			} else {
				firstEvent = (DiskEvent) (XTVEvent) xtvEventList.elementAt(0);
				searchString = firstEvent.getName();
				String desc = firstEvent.getEventDescription();
				String longDesc = firstEvent.getEventLongDescription();
				TestLog.info("event name from hard disk" + searchString);
				TestLog.info("event desc... from hard disk  " + desc);
				TestLog.info("event longDesc .. from hard disk  " + longDesc);
			}

			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

			timeLimit = ParameterExtractor.getIntParamValue(tcp, "timeLimit");

			source = ParameterExtractor.getIntParamValue(tcp, "source");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");

			maxEventNumber = ParameterExtractor.getIntParamValue(tcp,
					"maxEventNumber");
			gsFilter.setMaxResults(maxEventNumber);

			gsFilter.setSearchField(SearchFields.ALL_STRING_FIELDS);
			gsFilter.setSource(source);
			gsFilter.setSearchString(searchString);
			gsFilter.setTimeLimit(timeLimit);
			/* Sort Filter. */
			sortCriteria = new SortCriteria();

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
		} catch (Exception e) {
			TestLog.info("Exception raised in init()");
			status = false;
		}

		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status == true) {
			try {

				gsProvider.startSearch();

			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status == true)
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);

		TestLog.info("init ended");
		return status;
	}

	public void execute() {

		TestLog.info("Execute started");
		if (recordedResult) {
			TestLog.info("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.info("TestCase FAIL");
			setResult(FAIL);
		}

		try {
			gsProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}

		TestLog.info("Execute ended");
	}

	public void unInit() {
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback");
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback");

		try {

			gsResult = globalSearchProvider.getSearchResultList();

			recordedResult = true;
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results"
					+ e.getMessageId());
			recordedResult = false;
		}

		if (recordedResult == true) {
			while (gsResult.hasMoreElements()) {
				gsResultsOne = (SearchResultItem) gsResult.next();
				TestLog.info("CurrentIndex: " + gsResult.getCurrentIndex());
				GlobalSearchSuite.printGlobalSearchResult(gsResultsOne);
				Content content = gsResultsOne.getContent();
				switch (content.getSource()) {
				case ContentSourceType.TYPE_BROADCAST:
					DVBEvent dvbEvent = (DVBEvent) content;
					TestLog.info("Name: " + dvbEvent.getEventName());
					TestLog.info("Rating: " + dvbEvent.getEventRating());
					TestLog.info("Content: " + dvbEvent.getEventContent());
					TestLog.info("Duration: " + dvbEvent.getEventDuration());
					TestLog.info("Start Time: " + dvbEvent.getEventStartTime());

					String dvbEventName = dvbEvent.getEventName();
					if (dvbEventName.startsWith(searchString)) {
						setResult(PASS);
						recordedResult = true;
						TestLog.info("TestCAse PASS");
					} else {
						setResult(FAIL);
						recordedResult = false;
						TestLog.info("TestCAse FAIL");
						break;
					}

					break;

				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;
					TestLog.info("Name: " + xtvEvent.getName());
					TestLog.info("Rating: " + xtvEvent.getEventRating());
					TestLog.info("Content: " + xtvEvent.getEventContent());
					TestLog.info("Duration: " + xtvEvent.getEventDuration());
					TestLog.info("Start Time: " + xtvEvent.getEventStartTime());
					String xtvEventName = xtvEvent.getName();
					if (xtvEventName.startsWith(searchString)) {
						recordedResult = true;
						TestLog.info("TestCAse PASS");
					} else {
						setResult(FAIL);
						recordedResult = false;
						TestLog.info("TestCAse FAIL");
						break;
					}
					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}
				sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info("sourceOfResults: " + sourceOfResults);
				TestLog.info("source: " + source);
				if (source == sourceOfResults) {
					recordedResult = true;
					TestLog.info("Results Got");
				} else {
					recordedResult = false;
					break;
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
			TestLog.info("SEARCH INITIATED");

		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info("SEARCH COMPLETED");

		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve first page. */

			retrieveStatus = GlobalSearchSuite.getPage(
					GlobalSearchSuite.PAGE_SIZE, RetrievalDirection.FIRST_PAGE,
					globalSearchProvider);
			retrieveInitiated=true;
			TestLog.info(" :onGlobalSearchStart() retrievalSucess "
					+ retrieveStatus);

			if (retrieveStatus) {
				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			} else {
				stall(GlobalSearchSuite.CLEAR_TIMER);
			}

		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStop : callback");
	}

}
