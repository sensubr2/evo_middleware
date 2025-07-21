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
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.xtvsi.IPEvent;


/**
 * Query GSA by passing classification keys
 * 
 */
public class Astro6A_006_DYNFIL_QueryForGSAByPassingClassificationKeys extends
		TestCase implements GlobalSearchListener {

	private static final int PAGE_SIZE = 4;
	private String testcasename = "Astro6A_006_DYNFIL_QueryForGSAByPassingClassificationKeys  ";
	private boolean isTestCase;

	private boolean retrieveInitiated;
	private GlobalSearchResultList gsResult;
	private boolean resultGot;
	private GlobalSearchProvider gsProvider = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testcasename + ":init start");
		boolean status = false;
		String keys[] = null;
		MetadataList classificationKeys = Astro6ADynamicFilterSuite.classificationKeys;
		if (classificationKeys != null && classificationKeys.size() > 0) {
			keys = new String[Astro6ADynamicFilterSuite.classificationKeys
					.size()];
			for (int i = 0; i < classificationKeys.size(); i++) {
				keys[i] = (String) classificationKeys.get(i);
				TestLog.info(testcasename+" classifiaction key   "+keys[i]);				
			}
		}
		
		// size 8 also fail
		
		
		/* keys=new String[10];
		 
		 keys[0]="SushiBar";
		 keys[1]="d_ppv";
		 keys[2]="urn:astro.com.my:stbcatalogue:mainCS";
		 keys[3]="All Categories";
		 keys[4]="Download";
		 keys[5]="sub_filter_1_1";
		 keys[6]="f_p2"; 
		 keys[7]="f_p3";
		 keys[8]="astro/english";
		 keys[9]="d_catchup";*/
		 
		
		 
		 
		 
		 
		 
		TestLog.info(testcasename + ":classificationKeys "+classificationKeys.size());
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
			TestLog.info("set filter type wded");
			globalSearchFilter.setFilterClassificationKeys(keys);
			TestLog.info("set filter type");
			
			SortCriteria sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
			gsProvider = globalSearchManager.getGlobalSearchProvider(
					globalSearchFilter, sortCriteria, this);
			TestLog.info("search start");
			gsProvider.startSearch();
			TestLog.info(testcasename + "search intiated");
			
			stall(DynamicFilterHelper.TEST_WAIT_FOR_40_SEC);
			status = true;

		} catch (IllegalArgumentException e) {
			TestLog.info(testcasename + "IllegalArgumentException");
		} catch (GlobalSearchException e) {
			TestLog.info(testcasename + "GlobalSearchException");
			e.printStackTrace();
		}

		TestLog.info(testcasename + ":inti end. status is ? " + status);
		return status;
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

		gsProvider = null;
		gsResult = null;

		System.gc();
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
			resultGot = true;
		} catch (GlobalSearchException e) {
			TestLog.info(testcasename
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());
			resultGot = false;
		}

		if (resultGot == true) {
			TestLog.info(testcasename + "gsResult : size " + gsResult.size());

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
					if (event != null) {
						isTestCase = true;
						stall(0);
					}
				}

				String eventName = event.getEventName();
				TestLog.info("eventName: " + eventName);

			}

		}

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testcasename + "onGlobalSearchStart : callback ");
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

					retrievalConfig.setSize(PAGE_SIZE);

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

				case ContentSourceType.TYPE_GROUP:
					GroupContent grpContent = (GroupContent) content;
					TestLog.info("Group Locator: " + grpContent.getLocator());
					TestLog.info("ParentGroup Locator: "
							+ grpContent.getParentLocator());
					TestLog.info("Title: " + grpContent.getTitle());
					TestLog.info("GroupType: " + grpContent.getType());
					TestLog.info("ContentBits: " + grpContent.getContentBits());
					TestLog.info("StarRating: " + grpContent.getStarRating());
					TestLog.info("ParentalRating: "
							+ grpContent.getParentalRating());
					TestLog.info("SeasonNumber: "
							+ grpContent.getSeasonNumber());
					TestLog.info("NumberOfMembers: "
							+ grpContent.getNumberOfMembers());
					TestLog.info("Thumbnail URL: "
							+ grpContent.getThumbnailURL());
					TestLog.info("Year Of Release: "
							+ grpContent.getYearOfRelease());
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
