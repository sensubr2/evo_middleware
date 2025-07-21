package com.nds.droid.app.testcases.NegativeSIData;

import java.io.IOException;
import java.util.Enumeration;
import java.util.Hashtable;
import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.gsa.GlobalSearchParamBag;
import com.nds.droid.app.helper.gsa.GlobalSearchQueryBuilder;
import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.app.helper.gsa.IGSAQueryBuilder;
import com.nds.droid.app.helper.gsa.IGlobalSearchResultListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.GridQueryDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.metadata.Media;

/**
 * This class shall test the following. 1. catch up events in First 6 hour
 * negative SI data for IP service. 2. Pick any one of the catch up-able event
 * from the list for a given service and find out if Poster URL is available or
 * not for that particular event.3.Make a RMD query using the IP event and in
 * the response Media section check if the trailer content is available or not
 * for that particular event.
 * 
 * @author Sandesh Mainkar *
 */
public class NegativeGridCatchupEventsPosters extends TestCase implements
		IGlobalSearchResultListener, MetadataRequestListener {

	private String testcaseName = "NegativeGridCatchupEventsPosters";
	private int[] duration = new int[2];
	private int[] durationEvent = new int[2];
	private boolean testResult = true;
	private int catchupEvtCnt = 0;
	private int LOCATOR_SIZE = 141;
	private Hashtable srvList = null;
	private GlobalSearchQueryBuilder queryBuilder = null;
	private GlobalSearchQueryBuilder queryBuilder1 = null;
	private int serviceNo;
	private Event[] eventArray = new Event[100];
	private ServiceLocator[] locator = new ServiceLocator[1];
	private MetadataManager mMgr = null;
	private RequestInfo requestInfo;
	private IPEvent ipevent = null;
	private String regionID = null;
	int catalogueID = 0;
	private String currency;
	private long caSystemID;
	private boolean isTrailerAvailable = false;
	private MetadataRequest metadataRequest = null;
	private ParamBag paramBag = null;
	private Hashtable hashtable = null;
	private MetadataDescriptor metadataDescriptor = null;
	private DroidConfig droidCfg = null;
	private GlobalSearchParamBag gparamBag = null;
	private MetadataList relatedMetadataList = null;
	private Media media = null;
	private SearchResultGridItem gsGridItem = null;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testcaseName + "init start");

		readDroidCfgParam();

		srvList = GlobalSearchQueryUtil.getEPGServiceList(LOCATOR_SIZE);
		if ((srvList == null)) {
			TestLog.debug(testcaseName
					+ " init() service list is null or size id not "
					+ LOCATOR_SIZE + " , so it will FAIL !!");
			testResult = false;
			return true;
		}
		duration = getDuration();

		droidCfg = new DroidConfig();
		try {
			droidCfg.openDroidCfgFile();

			serviceNo = droidCfg.getInteger("COMMON", "SERVICENUM_POSTER_UIC");

			droidCfg.closeFile();
		} catch (IOException e) {
			TestLog.info("init, IOException while openDroidCfgFile or closeFile call "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e1) {
			TestLog.debug("init, InvalidParameterException while openDroidCfgFile or closeFile call "
					+ e1.getMessage());
			e1.printStackTrace();
		}
		gparamBag = new GlobalSearchParamBag();
		gparamBag.setParam(new Integer(GlobalSearchQueryBuilder.ORIGIN_FILTERS),
				getContentOriginalFilter());
		gparamBag.setParam(new Integer(
				GlobalSearchQueryBuilder.RESULT_ELEMENT_TYPE), new Integer(
				SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM));
		gparamBag.setParam(new Integer(
				GlobalSearchQueryBuilder.GRID_ELEMENT_TYPE), new Integer(
				SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE));
		gparamBag.setParam(new Integer(GlobalSearchQueryBuilder.SOURCE),
				new Integer(SourceType.BROADCAST));
		gparamBag.setParam(new Integer(
				GlobalSearchQueryBuilder.START_TIME_END_TIME), duration);
		gparamBag.setParam(new Integer(GlobalSearchQueryBuilder.LOCATORS),
				getLocators(srvList, serviceNo));
		gparamBag.setParam(new Integer(GlobalSearchQueryBuilder.DIRECTION),
				new Integer(GridQueryDirection.GRID_QUERY_DIRECTION_REVERSE));

		queryBuilder = new GlobalSearchQueryBuilder();
		queryBuilder.buildGlobalSearchFilter()
				.buildGlobalSearchParameter(gparamBag)
				.buildGlobalSearchProvider(getSortCriteria())
				.build(IGSAQueryBuilder.GRID_QUERY);

		TestLog.debug(testcaseName + " Global search query is created !!");

		TestLog.debug(testcaseName + " init , startSearch is initiated !!");
		if (testResult) {
			queryBuilder.startSearch(this);
		}

		stall(6000);
		return true;
	}

	private void readDroidCfgParam() {

		DroidConfig droidCfg = new DroidConfig();
		try {
			droidCfg.openDroidCfgFile();

			regionID = droidCfg.getString("AUTOCOMPLETE", "REGION_ID");
			catalogueID = droidCfg.getInteger("AUTOCOMPLETE", "CATALOG_ID");
			currency = droidCfg.getString("AUTOCOMPLETE", "CURRENCY");
			caSystemID = (long) droidCfg.getInteger("AUTOCOMPLETE",
					"CA_SYSTEM_ID");

			droidCfg.closeFile();
		} catch (IOException e) {
			TestLog.info("readDroidCfgParam, IOException while openDroidCfgFile or closeFile call "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e1) {
			TestLog.debug("readDroidCfgParam, InvalidParameterException while openDroidCfgFile or closeFile call "
					+ e1.getMessage());
			e1.printStackTrace();
		}

	}

	public void unInit() {
		TestLog.debug(testcaseName + " unInit started !!");
		cleanUpCode();
		cleanupRmdQuery();
		if ((testResult) && (isTrailerAvailable)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		TestLog.debug(testcaseName + "catchupcount::" + catchupEvtCnt
				+ ":testResult:" + testResult + " unInit ends !!");
	}

	public void execute() {

		TestLog.debug(testcaseName + " execute start , Fetching parameters !!");

		if (eventArray[0] != null) {
			durationEvent = getDurationEvent(eventArray[0]);
		}

		gparamBag = new GlobalSearchParamBag();
		gparamBag.setParam(new Integer(GlobalSearchQueryBuilder.ORIGIN_FILTERS),
				getContentOriginalFilterVOD());
		gparamBag.setParam(new Integer(
				GlobalSearchQueryBuilder.RESULT_ELEMENT_TYPE), new Integer(
				SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL));
		gparamBag.setParam(new Integer(GlobalSearchQueryBuilder.SOURCE),
				new Integer(SourceType.VOD));
		gparamBag.setParam(new Integer(GlobalSearchQueryBuilder.REGION_ID),
				regionID);
		gparamBag.setParam(new Integer(GlobalSearchQueryBuilder.CATALOGUE_ID),
				new Integer(catalogueID));
		gparamBag.setParam(new Integer(
				GlobalSearchQueryBuilder.START_TIME_END_TIME), durationEvent);
		gparamBag.setParam(new Integer(GlobalSearchQueryBuilder.LOCATORS),
				locator);

		queryBuilder1 = new GlobalSearchQueryBuilder();
		queryBuilder1.buildGlobalSearchFilter()
				.buildGlobalSearchParameter(gparamBag)
				.buildGlobalSearchProvider(getSortCriteria())
				.build(IGSAQueryBuilder.CONTENT_QUERY);

		TestLog.debug(testcaseName + " Global search query is created !!");

		TestLog.debug(testcaseName + " execute , startSearch is initiated !!");
		if (testResult) {
			queryBuilder1.startSearch(this);
		}

		stall(6000);
		TestLog.debug(testcaseName + " execute ends");
	}

	private int[] getDurationEvent(Event event) {

		int duration = 0;

		try {
			duration = (event.getEventDuration() / 1000);
		} catch (ArithmeticException e) {
			TestLog.debug(testcaseName + "ArithmeticException occured!" + e);
		}
		int startTime = event.getEventStartTime();
		int endTime = startTime + (duration);

		return new int[] { startTime, endTime - 1 };
	}

	public void onResult(GlobalSearchProvider globalSearchProvider) {
		TestLog.debug(testcaseName
				+ " onResult results came for global search query !!");
		testResult = true;
		if (globalSearchProvider != null) {

			if ((globalSearchProvider.getSearchFilter().getResultElementType()) == SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM) {
				try {
					if (globalSearchProvider.getResultCount() == 0) {
						testResult = false;
						TestLog.debug(testcaseName
								+ " onResult the result count is not what is expexted, so it will FAIL !!");
					} else {
						GlobalSearchResultList gsResultList = globalSearchProvider
								.getSearchResultList();
						if ((gsResultList != null) && (gsResultList.size() > 0)) {

							checkValidityForAllEvents(gsResultList);
						}
					}
				} catch (Exception e) {
					testResult = false;
					TestLog.debug(testcaseName
							+ ", onResult, Exception is happened message is ::"
							+ e.getMessage()
							+ " , so the test case will FAIL !!");
				}

			} else if ((globalSearchProvider.getSearchFilter()
					.getResultElementType()) == SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL) {

				TestLog.debug(testcaseName + "Got into the results !!!");

				try {
					if (globalSearchProvider.getResultCount() == 0) {
						testResult = false;
						TestLog.debug(testcaseName
								+ " onResult the result count is not what is expexted, so it will FAIL !!");
					} else {
						GlobalSearchResultList gsResultList = globalSearchProvider
								.getSearchResultList();
						if ((gsResultList != null) && (gsResultList.size() > 0)) {
							checkForPosters(gsResultList);
							performRmdQueryToGetRelatedMaterial();
						}
					}
				} catch (Exception e) {
					testResult = false;
					TestLog.debug(testcaseName
							+ ", onResult, Exception is happened message is ::"
							+ e.getMessage()
							+ " , so the test case will FAIL !!");
				}
			}
		} else {
			testResult = false;
			TestLog.debug(testcaseName
					+ " onResult results object is null, so test case will FAIL !!");
		}
	}

	private void performRmdQueryToGetRelatedMaterial() {
		TestLog.debug(testcaseName
				+ "performRmdQueryToGetRelatedMaterial, start");

		TestLog.debug(testcaseName
				+ "performRmdQueryToGetRelatedMaterial, regionID = " + regionID);
		if (ipevent.getEventLocator() != null) {
			TestLog.debug(testcaseName
					+ "performRmdQueryToGetRelatedMaterial, iplocator is = "
					+ ipevent.getEventLocator());
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[1];
			hashtable = new Hashtable();

			TestLog.debug(testcaseName
					+ "performRmdQueryToGetRelatedMaterial, regionID = "
					+ regionID);
			TestLog.debug(testcaseName
					+ "performRmdQueryToGetRelatedMaterial, catalogueID = "
					+ catalogueID);
			TestLog.debug(testcaseName
					+ "performRmdQueryToGetRelatedMaterial, currency = "
					+ currency);
			TestLog.debug(testcaseName
					+ "performRmdQueryToGetRelatedMaterial, ca_system_id = "
					+ caSystemID);

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID), regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					ipevent.getEventLocator());

			try {
				TestLog.debug(testcaseName
						+ "performRmdQueryToGetRelatedMaterial, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_MEDIA_LIST;

				TestLog.debug(testcaseName
						+ "performRmdQueryToGetRelatedMaterial, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				paramArr = null;
				
				TestLog.debug(testcaseName
						+ "performRmdQueryToGetRelatedMaterial, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(
						requestInfo, paramBag);

				TestLog.debug(testcaseName
						+ "performRmdQueryToGetRelatedMaterial, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				TestLog.debug(testcaseName
						+ "performRmdQueryToGetRelatedMaterial, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				TestLog.debug(testcaseName
						+ "performRmdQueryToGetRelatedMaterial, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				TestLog.debug(testcaseName
						+ "performRmdQueryToGetRelatedMaterial, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			TestLog.debug(testcaseName
					+ "performRmdQueryToGetRelatedMaterial, event locatore is null !!!!!");
		}

		TestLog.debug(testcaseName + "performRmdQueryToGetRelatedMaterial, end");
	}

	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		TestLog.debug(testcaseName
				+ "notifyMetadataResponse, start <<<<<<<<<<<<<<<<<<<<<<<<");

		if (responseEvent != null) {
			reqStatus = responseEvent.getRequestStatus();

			if (reqStatus != null) {
				TestLog.debug(testcaseName
						+ "notifyMetadataResponse, reqStatus.getStatus = "
						+ reqStatus.getStatus());

				switch (reqStatus.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					mdList = responseEvent.getDescriptorList();
					if (mdList != null) {
						TestLog.debug(testcaseName
								+ " notifyMetadataResponse, mdList.Size = "
								+ mdList.size());
						if (mdList.size() > 0) {

							try {
								metadataDescriptor = (MetadataDescriptor) mdList
										.elementAt(0);
								RelatedMaterialQuery(metadataDescriptor);
							} catch (IllegalArgumentException e) {
								TestLog.debug(testcaseName
										+ "notifyMetadataResponse, !!!!! IllegalArgumentException = "
										+ e.getMessage());
							}
						} else {
							TestLog.debug(testcaseName
									+ "notifyMetadataResponse, mdList.size() ise ZERO !!!!!");
						}
					} else {
						TestLog.debug(testcaseName
								+ "notifyMetadataResponse, mdList is null !!!!!");
					}
					break;

				case MetadataRequestStatus.FAILURE:
					TestLog.debug(testcaseName
							+ "notifyMetadataResponse, FAILURE mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				case MetadataRequestStatus.PARTIAL:
					TestLog.debug(testcaseName
							+ "notifyMetadataResponse, PARTIAL mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				case MetadataRequestStatus.TIMEDOUT:
					TestLog.debug(testcaseName
							+ "notifyMetadataResponse, TIMEDOUT mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				default:
					TestLog.debug(testcaseName
							+ "notifyMetadataResponse, !!!!! default mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;
				}
			} else {
				TestLog.debug(testcaseName
						+ "notifyMetadataResponse, reqStatus is null !!!!!");
			}
		} else {
			TestLog.debug(testcaseName
					+ "notifyMetadataResponse, responseEvent is null !!!!!");
		}

		TestLog.debug(testcaseName + "notifyMetadataResponse, end");
	}

	/**
	 * Check for the Trailer content availability for the
	 * 
	 * metadataDescriptor passed
	 * 
	 * metadataDescriptor: MetadataDescriptor which is got
	 * 
	 * form the RMD query.
	 * 
	 * @return
	 */
	private void RelatedMaterialQuery(MetadataDescriptor metadataDescriptor) {

		try {
			relatedMetadataList = (MetadataList) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_MEDIA_LIST);

			if (relatedMetadataList != null) {

				TestLog.debug(testcaseName
						+ " relatedMetadataList is available! "
						+ relatedMetadataList.size());

				for (int count = 0; count < relatedMetadataList.size(); count++) {
					TestLog.debug("Media Item[" + count + "]--->");
					
					media = (Media) relatedMetadataList.get(count);

					if (media != null) {
						TestLog.debug("MediaUri: " + media.getUri());
						TestLog.debug("MediaType: " + media.getType());
					}
					if (media.getType() == media.TRAILER) {
						isTrailerAvailable = true;
						TestLog.debug("getRelatedMaterial: TRAILER is available for the event:: "
								+ ipevent.getEventName());
						break;
					}
				}
			}
		} catch (MetadataException e) {
			TestLog.debug("getRelatedMaterial, !!!!! MetadataException = "
					+ e.getMessageId());
		}
		if (isTrailerAvailable) {
			testResult = true;
		} else {
			TestLog.debug(testcaseName + " relatedMetadataList is NULL! ");
			TestLog.debug(testcaseName + " relatedMetadataList is NULL! ");
			testResult = false;
		}
	}

	/**
	 * Check for the poster for the gsResultList passed
	 * 
	 * gsResultList: GlobalSearchResultList which is got
	 * 
	 * form the content query.
	 * 
	 * @return
	 */
	private void checkForPosters(GlobalSearchResultList gsResultList) {

		for (int i = 0; i < gsResultList.size(); i++) {
			SearchResultItem gsResult = (SearchResultItem) gsResultList
					.elementAt(i);

			if (gsResult != null) {
				Content content = gsResult.getContent();

				switch (content.getSource()) {

				case ContentSourceType.TYPE_VOD:
					ipevent = (IPEvent) content;

					TestLog.debug(testcaseName
							+ "onGlobalSearchRetrieval, <<<<<<< list of PDL assets >>>>>>>");

					if ((null != ipevent.getEventName())
							&& (null != ipevent.getEventLocator())) {

						if (ipevent.getThumbnailURL() == null) {
							TestLog.debug(testcaseName
									+ "No thumbnails found for this particular event !!");
						} else {
							TestLog.debug(testcaseName
									+ "NegativeGridCatchupEventsPosters.checkForPosters() Poster URL is::"
									+ ipevent.getThumbnailURL());
							TestLog.debug(testcaseName
									+ "onGlobalSearchRetrieval, IP event name["
									+ i + "] = " + ipevent.getEventName());
							TestLog.debug(testcaseName
									+ "onGlobalSearchRetrieval, IP event duration = "
									+ ipevent.getEventDuration());
						}
					} else {
						testResult = false;
						TestLog.debug(testcaseName
								+ "onGlobalSearchRetrieval, event name or locator is null !!!!!");
					}

					break;

				default:
					TestLog.debug(testcaseName
							+ "onGlobalSearchRetrieval, default case !!!!!");
					break;
				}
			}
		}
	}

	private void checkValidityForAllEvents(GlobalSearchResultList gsResultList) {
		for (int i = 0; i < gsResultList.size(); i++) {
			gsGridItem = (SearchResultGridItem) gsResultList
					.elementAt(i);
			if (gsGridItem != null) {
				Service service = gsGridItem.getGridItem();
				if (!srvList.containsKey(service)) {
					TestLog.debug(testcaseName
							+ " checkValidityForAllEvents Service ::"
							+ service
							+ " not found in actual request list, so test case will FAIL !!");
					testResult = false;
					break;
				}
				ContentIterator contentIterator = gsGridItem
						.getGridItemContents();
				while (contentIterator.hasNext()) {
					Event event = (Event) contentIterator.next();
					storeEvents(event);
					if (!GlobalSearchQueryUtil.isValidEvent(event, duration[0],
							duration[1])) {
						TestLog.debug(testcaseName
								+ " *************** checkValidityForAllEvents the event is not valid, so test case will FAIL !! *****************");
						testResult = false;
						break;
					} else if (isCatchupEvent(event)) {
						catchupEvtCnt++;

					}
				}
			}
		}
	}

	/**
	 * This will store the list of catchup- events in the eventArray[]
	 * 
	 * @return
	 */
	private void storeEvents(Event event) {

		eventArray[catchupEvtCnt] = event;
	}

	private boolean isCatchupEvent(Event event) {
		boolean isCatchup = false;
		DVBEvent dvbevent = (DVBEvent) event;
		isCatchup = dvbevent.isCatchUpAvailable();
		TestLog.debug(testcaseName + " isCatchupEvent event :: "
				+ event.getEventName() + " event startTime "
				+ dvbevent.getEventStartTime() + " catch up flag ::"
				+ isCatchup);
		return isCatchup;
	}

	/**
	 * This will give us past 6 hour window duration.
	 * 
	 * start time is = current time - 6 hour end time is = start time.
	 * 
	 * @return
	 */
	private int[] getDuration() {
		int currentTime = EPGTime.getUTCCurrentTime();
		int startTime = currentTime - 6 * 60 * 60;
		int[] duration = new int[] { startTime, currentTime };
		return duration;
	}

	/**
	 * Get the Sort critera.
	 * 
	 * @return
	 */
	private SortCriteria getSortCriteria() {
		SortCriteria sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
		return sortCriteria;
	}

	/**
	 * Get the content filter object.
	 * 
	 * @return
	 */
	private ContentOriginFilter[] getContentOriginalFilter() {
		ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.BROADCAST);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);
		return originFilters;
	}

	private ContentOriginFilter[] getContentOriginalFilterVOD() {
		TestLog.debug(testcaseName + " getContentOriginalFilterVOD()");
		ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.VOD);
		TestLog.debug(testcaseName
				+ " getContentOriginalFilterVOD() originFilters ::"
				+ originFilters[0]);
		origins[0] = ContentOriginType.REMOTE_NETWORK;
		originFilters[0].setOrigin(origins);
		return originFilters;
	}

	private void cleanUpCode() {
		duration = null;
		droidCfg = null;
		gparamBag = null;
		relatedMetadataList = null;
		media = null;
		gsGridItem = null;
		durationEvent = null;
		eventArray = null;
		locator = null;
		duration = null;
		durationEvent = null;
		ipevent = null;
		
		if (queryBuilder != null) {
			queryBuilder.stopSearch();
			queryBuilder = null;
		}
		if (queryBuilder1 != null) {
			queryBuilder1.stopSearch();
			queryBuilder1 = null;
		}
		if (srvList != null) {
			srvList.clear();
			srvList = null;
		}
	}

	private void cleanupRmdQuery(){
		TestLog.debug("cleanupRmdQuery, start");

		if (metadataRequest != null) {
			try {
				TestLog.debug("cleanupRmdQuery, metadataRequest.destroy called");
				metadataRequest.destroy();
			} catch (MetadataException e) {
				TestLog.debug("cleanupRmdQuery, !!!!! MetadataException on destroy = " + e.getMessageId());
				e.printStackTrace();
			}			
		}
		
		if (paramBag != null) {
			TestLog.debug("cleanupRmdQuery, parambag.destroy called");
			paramBag.destroy();
		}
						
		mMgr = null;
		metadataRequest = null;
		requestInfo = null;
		hashtable = null;
		paramBag = null;
		metadataDescriptor = null;
		
		TestLog.debug("cleanupRmdQuery, end");		
	}
	
	
	private ServiceLocator[] getLocators(Hashtable epgServiceList, int serviceNo) {

		Enumeration keys = epgServiceList.keys();
		int index = 0;
		while (keys.hasMoreElements()) {
			Service key = (Service) keys.nextElement();

			TestLog.debug("Channel Number is:"
					+ ((DVBService) key).getServiceChannelNumber()
					+ "service number is :" + serviceNo);

			if (((DVBService) key).getServiceChannelNumber() == serviceNo) {
				TestLog.debug("Setting the locator here !");
				locator[index] = (ServiceLocator) epgServiceList.get(key);
				break;
			}
		}

		return locator;
	}
}
