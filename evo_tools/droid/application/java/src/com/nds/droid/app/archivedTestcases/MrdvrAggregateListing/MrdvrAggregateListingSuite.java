package com.nds.droid.app.testcases.MrdvrAggregateListing;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.helper.toolValidation.BoxInfo;
import com.nds.droid.app.helper.toolValidation.EventInfo;
import com.nds.droid.app.helper.toolValidation.HashKeyGenerator;
import com.nds.droid.app.helper.toolValidation.MrdvrConfigParser;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ContentStatus;
import com.nds.epg.xtvsi.DownloadStatus;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.RemindStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventStatus;

public class MrdvrAggregateListingSuite extends Suite implements TimerListener {
	private final int STALL_IP_TO_ACQUIRE = 30 * 1000;
	private final int STALL_WAIT_DEVICE_DISCOVERY = 2 * 60 * 1000; // TODO
	// please
	// change

	private final int TIMER_WAIT_TIME = 10 * 1000;
	private final int TIMER_WAIT_DEVICE_DISCOVERY = 1 * 60 * 1000;

	private TimerManager timerManager = null;
	private DeviceDiscoveryHelper deviceDiscoveryHelper = null;
	private DLNADeviceHandler handler = null;
	private MrdvrConfigParser mrdvrConfigParser = null;

	private IPDiagnostics ipDiagnostics = null;

	private int connectionStatus = -1;
	private int acqCount = 0;
	private int divDiscoveryCount = 0;
	private int fileReadingCount = 0;

	private boolean ipAcquired = false;
	private boolean isIPAdressAcquired = false;
	private boolean isBoxInfoGettingResultsStarted = false;
	private boolean isDeviceDiscoverStarted = false;

	public static final int STALL_TIME = 1 * 60 * 1000;
	public static final int STALL_SEARCH_RESULT_RETRIEVAL = 1 * 60 * 1000;
	public static final int STALL_GLOBAL_SEARCH = 1 * 60 * 1000;
	public static final int STALL_DISPOSE = 30 * 1000;
	public static final int STALL_CLEAR = 0;
	public static final int MAX_RESULTS = 100;

	public static final int ASCENDING_ORDER = 1;
	public static final int DESCENDING_ORDER = 2;

	public static final int INVALID = -1;

	public static final int FAILED_EVENTSTATUS = 3;

	public static Hashtable deviceList = null;
	public static Hashtable boxInfoList = null;

	public void init(TestCaseParam param) {
		TestLog.info("[MrdvrSortTypeFiltersSuite][init()] Inside init()");
		deviceDiscoveryHelper = new DeviceDiscoveryHelper();
		stall(5 * 60 * 1000);
		timerManager = new TimerManager();

		try {
			timerManager.registerTimerListener(this);
			stall(STALL_TIME);
			timerManager.setWaitTime(STALL_IP_TO_ACQUIRE);
		} catch (InvalidParameterException e1) {
			TestLog
					.info("[MrdvrSortTypeFiltersSuite][init()] InvalidParameterException : "
							+ e1.getMessageId());
		}

		TestLog.info("[MrdvrSortTypeFiltersSuite][init()] Exit from init()");
	}

	public void unInit() {
		TestLog.info("[MrdvrSortTypeFiltersSuite][unInit()] Inside unInit()");

		TestLog
				.info("[MrdvrSortTypeFiltersSuite][unInit()] Exit from unInit()");
	}

	public void waitTimeComplete() {
		TestLog
				.info("[MrdvrSortTypeFiltersSuite][waitTimeComplete()] Inside waitTimeComplete()");

		/*
		 * try { ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
		 * connectionStatus = ipDiagnostics.getIPConnectionStatus(); } catch
		 * (IPException e) { // TODO Auto-generated catch block
		 * e.printStackTrace(); }
		 * 
		 * TestLog.info(
		 * "[MrdvrSortTypeFiltersSuite][waitTimeComplete()] ConnectionStatus: "
		 * + connectionStatus);
		 * 
		 * if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) { ipAcquired
		 * = true; stall(STALL_CLEAR); TestLog.info(
		 * "[MrdvrSortTypeFiltersSuite][waitTimeComplete()] ConnectionStatus IPAcquired"
		 * ); }
		 */
		try {

			if (!isIPAdressAcquired && !isDeviceDiscoverStarted
					&& !isBoxInfoGettingResultsStarted) {

				ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
				connectionStatus = ipDiagnostics.getIPConnectionStatus();
				TestLog
						.info("[MrdvrSortTypeFiltersSuite][waitTimeComplete()] ConnectionStatus: "
								+ connectionStatus);

				if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
					ipAcquired = true;
					TestLog
							.info("[MrdvrSortTypeFiltersSuite][waitTimeComplete()] ConnectionStatus IPAcquired");
				}

				if (ipAcquired == true) {
					stall(STALL_WAIT_DEVICE_DISCOVERY);
					timerManager.setWaitTime(TIMER_WAIT_DEVICE_DISCOVERY);
					isIPAdressAcquired = true;

				} else if (acqCount <= 10) {
					stall(STALL_TIME);
					timerManager.setWaitTime(TIMER_WAIT_TIME);
					acqCount++;
				}

			} else if (isIPAdressAcquired && !isDeviceDiscoverStarted
					&& !isBoxInfoGettingResultsStarted) {
				handler = deviceDiscoveryHelper.getDeviceHandler();
				TestLog.info("Device discovery started");
				deviceDiscoveryHelper.startDeviceDiscovery(handler);
				stall(30 * 1000);// Wait for Device discovery
				timerManager.setWaitTime(20 * 1000);
				isDeviceDiscoverStarted = true;

			} else if (isIPAdressAcquired && isDeviceDiscoverStarted
					&& !isBoxInfoGettingResultsStarted) {

				if (deviceDiscoveryHelper.isResultsReady()) {

					TestLog
							.info("[MrdvrSortTypeFiltersSuite][waitTimeComplete()]I am results Ready");
					deviceList = deviceDiscoveryHelper.getDeviceList();

					mrdvrConfigParser = new MrdvrConfigParser();
					mrdvrConfigParser.readFile("config/MRDVR.CFG");
					isBoxInfoGettingResultsStarted = true;
					stall(50 * 1000);
					timerManager.setWaitTime(20 * 1000);

				} else if (divDiscoveryCount <= 10) {
					TestLog.info("divDiscoveryCount : " + divDiscoveryCount);
					stall(30 * 1000);// Wait for Device discovery
					timerManager.setWaitTime(10 * 1000);
					divDiscoveryCount++;
				}

			} else if (isIPAdressAcquired && isDeviceDiscoverStarted
					&& isBoxInfoGettingResultsStarted) {
				if (mrdvrConfigParser.isResultsReady()) {
					boxInfoList = mrdvrConfigParser.getBoxInfoList();
					mrdvrConfigParser.printList(mrdvrConfigParser
							.getBoxInfoList());
					stall(STALL_CLEAR);
				} else if (fileReadingCount <= 10) {
					stall(30 * 1000);// Wait BoxInfoList
					// timerManager.setWaitTime(10*1000);
					fileReadingCount++;
				}
			}

		} catch (IPException e) {
			TestLog
					.info("[MrdvrSortTypeFiltersSuite][waitTimeComplete()] IPException : "
							+ e.getMessage());
		}

		TestLog
				.info("[MrdvrSortTypeFiltersSuite][waitTimeComplete()] Exit from waitTimeComplete()");

	}

	public static int getDuration(final SearchResultItem resultItem) {

		int duration = -1;

		TestLog
				.info("MrdvrAggregateListingSuite :printGlobalSearchResult() block start");
		if (resultItem != null) {
			// TestLog.info("Is Collapsed: " + resultItem.isCollapsed());
			// TestLog.info("Result Attributes: " +
			// resultItem.getAttributes());
			// TestLog.info("Relevency Score: " +
			// resultItem.getRelevancyScore());
			// TestLog.info("Content: " + resultItem.getContent());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());
				TestLog.info("Content Origin : " + content.getOrigin());
				switch (content.getSource()) {
				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;

					printXTVEventinfo(xtvEvent);

					try {
						duration = xtvEvent.getEventRecordDuration();
					} catch (BookingException e) {

					}

					break;

				case ContentSourceType.TYPE_DOWNLOADED:
					PDLEvent pdlEvent = (PDLEvent) content;

					printPDLEventinfo(pdlEvent);

					try {
						duration = pdlEvent.getEventRecordDuration();
					} catch (BookingException e) {

					}

					break;

				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_GROUP:
					GroupContent groupContent = (GroupContent) content;

					printGroupContentinfo(groupContent);
					// duration = groupContent.getLastEpisodeRecordedDuration();
					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}
			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		TestLog.info("printGlobalSearchResult() block end");

		return duration;
	}

	public static int getStartTimeFromSearchResultItem(
			final SearchResultItem resultItem) {

		int startTime = -1;

		// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] block start");
		if (resultItem != null) {
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Is Collapsed: "
			// + resultItem.isCollapsed());
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Result Attributes: "
			// + resultItem.getAttributes());
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Relevency Score: "
			// + resultItem.getRelevancyScore());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				TestLog
						.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Content Source: "
								+ content.getSource());
				TestLog
						.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Content Origin : "
								+ content.getOrigin());
				if (content.getSource() == ContentSourceType.TYPE_RECORDED) {

					XTVEvent xtvEvent = (XTVEvent) content;
					printXTVEventinfo(xtvEvent);
					startTime = xtvEvent.getEventStartTime();

				}

			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		TestLog
				.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] StartTime : "
						+ startTime);

		// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] block end");

		return startTime;
	}

	public static int getLogicalChannelNumberFromSearchResultItem(
			final SearchResultItem resultItem) {

		int channelNumber = -1;

		// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] block start");
		if (resultItem != null) {
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Is Collapsed: "
			// + resultItem.isCollapsed());
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Result Attributes: "
			// + resultItem.getAttributes());
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Relevency Score: "
			// + resultItem.getRelevancyScore());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				TestLog
						.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Content Source: "
								+ content.getSource());
				TestLog
						.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Content Origin : "
								+ content.getOrigin());
				switch (content.getSource()) {

				case ContentSourceType.TYPE_RECORDED:

					XTVEvent xtvEvent = (XTVEvent) content;
					channelNumber = xtvEvent.getEventChannelNumber();

					break;

				case ContentSourceType.TYPE_GROUP:

					GroupContent groupContent = (GroupContent) content;
					channelNumber = groupContent.getChannelNumber();
					break;

				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		TestLog
				.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] Logical Channel Number : "
						+ channelNumber);

		// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] block end");

		return channelNumber;
	}

	public static String getEventNameFromSearchResultItem(
			final SearchResultItem resultItem) {

		String eventName = null;

		// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] block start");
		if (resultItem != null) {
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Is Collapsed: "
			// + resultItem.isCollapsed());
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Result Attributes: "
			// + resultItem.getAttributes());
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Relevency Score: "
			// + resultItem.getRelevancyScore());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				// TestLog.info("[MrdvrSortTypeFiltersSuite][getEventNameFromSearchResultItem()]Content Source: "
				// + content.getSource());
				// TestLog.info("[MrdvrSortTypeFiltersSuite][getEventNameFromSearchResultItem()]Content Origin : "
				// + content.getOrigin());
				if (content.getSource() == ContentSourceType.TYPE_RECORDED) {

					XTVEvent xtvEvent = (XTVEvent) content;
					eventName = xtvEvent.getName();

				} else if (content.getSource() == ContentSourceType.TYPE_GROUP) {

					GroupContent groupContent = (GroupContent) content;
					eventName = groupContent.getTitle();

				}

			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		TestLog
				.info("[MrdvrSortTypeFiltersSuite][getEventNameFromSearchResultItem()] Event Name : "
						+ eventName);

		// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] block end");

		return eventName;
	}

	public static long getExpirationTimeFromSearchResultItem(
			final SearchResultItem resultItem) {

		long expirationTime = -1;

		// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] block start");
		if (resultItem != null) {
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Is Collapsed: "
			// + resultItem.isCollapsed());
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Result Attributes: "
			// + resultItem.getAttributes());
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Relevency Score: "
			// + resultItem.getRelevancyScore());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				TestLog
						.info("[MrdvrSortTypeFiltersSuite][getEventNameFromSearchResultItem()]Content Source: "
								+ content.getSource());
				TestLog
						.info("[MrdvrSortTypeFiltersSuite][getEventNameFromSearchResultItem()]Content Origin : "
								+ content.getOrigin());
				if (content.getSource() == ContentSourceType.TYPE_RECORDED) {

					XTVEvent xtvEvent = (XTVEvent) content;
					expirationTime = xtvEvent.getExpirationDate();
					TestLog
							.info("[MrdvrSortTypeFiltersSuite][getExpirationTimeFromSearchResultItem()] Expiration Date : "
									+ expirationTime);
					TestLog
							.info("[MrdvrSortTypeFiltersSuite][getEventNameFromSearchResultItem()] Event Name : "
									+ xtvEvent.getName());

				} else if (content.getSource() == ContentSourceType.TYPE_DOWNLOADED) {

					PDLEvent pdlEvent = (PDLEvent) content;
					expirationTime = pdlEvent.getExpirationDate();
					TestLog
							.info("[MrdvrSortTypeFiltersSuite][getExpirationTimeFromSearchResultItem()] Expiration Date : "
									+ expirationTime);
					TestLog
							.info("[MrdvrSortTypeFiltersSuite][getEventNameFromSearchResultItem()] Event Name : "
									+ pdlEvent.getName());

				}

			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] block end");

		return expirationTime;
	}

	public static int getContentSourceTypeFromSearchResultItem(
			final SearchResultItem resultItem) {

		int sourceType = -1;

		// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] block start");
		if (resultItem != null) {
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Is Collapsed: "
			// + resultItem.isCollapsed());
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Result Attributes: "
			// + resultItem.getAttributes());
			// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()]Relevency Score: "
			// + resultItem.getRelevancyScore());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {

				sourceType = content.getSource();

			}

		} else {
			TestLog.info("NULL SearchResultItem");
		}

		TestLog
				.info("[MrdvrSortTypeFiltersSuite][getContentSourceTypeFromSearchResultItem()] Source Type : "
						+ sourceType);

		// TestLog.info("[MrdvrSortTypeFiltersSuite][getStartTimeFromSearchResultItem()] block end");

		return sourceType;
	}

	public static Event getEventFromSearchResultItem(
			final SearchResultItem resultItem) {

		Event event = null;

		if (resultItem != null) {

			Content content = resultItem.getContent();
			if (content != null) {
				TestLog
						.info("[MrdvrSortTypeFiltersSuite][getEventFromSearchResultItem()] Content Source: "
								+ content.getSource());
				TestLog
						.info("[MrdvrSortTypeFiltersSuite][getEventFromSearchResultItem()] Content Origin : "
								+ content.getOrigin());
				switch (content.getSource()) {
				case ContentSourceType.TYPE_RECORDED:
				case ContentSourceType.TYPE_DOWNLOADED:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_GROUP:
					event = (Event) content;
					break;

				default:
					TestLog
							.info("[MrdvrSortTypeFiltersSuite][getEventFromSearchResultItem()] Invalid content source type");
					break;
				}
			}
		} else {
			TestLog
					.info("[MrdvrSortTypeFiltersSuite][getEventFromSearchResultItem()] NULL SearchResultItem");
		}

		return event;
	}

	public static int getOriginFromSearchResultItem(
			final SearchResultItem resultItem) {

		int origin = -1;

		if (resultItem != null) {

			Content content = resultItem.getContent();
			if (content != null) {
				origin = content.getOrigin();
				TestLog
						.info("[MrdvrSortTypeFiltersSuite][getOriginFromSearchResultItem()] Content Origin : "
								+ origin);
			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		return origin;
	}

	public static boolean getViewedStatusFromSearchResutItem(
			final SearchResultItem resultItem) {

		boolean status = false;

		Content content = null;

		if (resultItem != null) {

			content = (Content) resultItem.getContent();

			if (content != null) {

				switch (content.getSource()) {

				case ContentSourceType.TYPE_RECORDED:

					XTVEvent xtvEvent = (XTVEvent) content;

					try {

						status = xtvEvent.getEventViewedStatus();

					} catch (BookingException e) {
						TestLog.info("BookingException : " + e.getMessageId());
					}

					break;

				case ContentSourceType.TYPE_PDL:

					PDLEvent pdlEvent = (PDLEvent) content;

					try {

						status = pdlEvent.getEventViewedStatus();

					} catch (BookingException e) {
						TestLog.info("BookingException : " + e.getMessageId());
					}

					break;

				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_GROUP:
					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}

			}

		}

		return status;
	}

	public static int getRecordStatusFromSearchResutItem(
			final SearchResultItem resultItem) {

		int eventStatus = -1;

		Content content = null;

		if (resultItem != null) {

			content = (Content) resultItem.getContent();

			if (content != null) {

				switch (content.getSource()) {

				case ContentSourceType.TYPE_RECORDED:

					XTVEvent xtvEvent = (XTVEvent) content;

					try {

						eventStatus = xtvEvent.getEventRecordStatus();
						TestLog
								.info(" getRecordStatusFromSearchResutItem XTVE NAME "
										+ xtvEvent.getName());
						TestLog
								.info("getRecordStatusFromSearchResutItem eventStatus"
										+ eventStatus);

					} catch (BookingException e) {
						TestLog.info("BookingException : " + e.getMessageId());
					}

					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}

			} else {
				TestLog.info("content is null " + content);
			}
		} else {
			TestLog.info("resultItem is null " + resultItem);
		}

		return eventStatus;
	}

	public static boolean isSeriesFromSearchResutItem(
			final SearchResultItem resultItem) {

		boolean status = false;

		Content content = null;

		if (resultItem != null) {

			content = (Content) resultItem.getContent();

			if (content != null) {

				switch (content.getSource()) {

				case ContentSourceType.TYPE_RECORDED:

					XTVEvent xtvEvent = (XTVEvent) content;

					status = xtvEvent.isSeriesEvent();

					break;

				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_GROUP:
					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}

			}

		}

		return status;
	}

	private static void printXTVEventinfo(XTVEvent xtvEvent) {

		// TestLog.info("Name: " + xtvEvent.getName());
		/*
		 * try { TestLog.info("Duration: " + xtvEvent.getEventRecordDuration());
		 * TestLog.info("Locator : " + xtvEvent.getEventLocator()); } catch
		 * (BookingException e) { TestLog.info(
		 * "[MrdvrSortTypeFiltersSuite][printXTVEventinfo()] BookingException : "
		 * + e.getMessageId()); }
		 */
		/* try { */
		TestLog.info("Name: " + xtvEvent.getName());
		// TestLog.info("Rating: " + xtvEvent.getEventRating());
		// TestLog.info("Content: " + xtvEvent.getEventContent());
		// TestLog.info("Duration: " + xtvEvent.getEventDuration());
		TestLog.info("Start Time: " + xtvEvent.getEventStartTime());
		// TestLog.info("Thumbnail URL: " + xtvEvent.getThumbnailURL());
		// //TestLog.info("Star Rating: " + xtvEvent.getStarRating());
		// TestLog.info("Year Of Release: " +
		// xtvEvent.getYearOfRelease());
		/*
		 * TestLog.info("is series event ?? : " + xtvEvent.isSeriesEvent());
		 * TestLog.info("Series Id : " + xtvEvent.getSeriesId());*/
		  try {
			TestLog.info("Event Viewed Status: " +	  xtvEvent.getEventViewedStatus());
		} catch (BookingException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		} 
		 /* 
		 * TestLog.info("Disk storage type " +
		 * xtvEvent.getEventDiskStoreType());
		 * TestLog.info("Event Record status : " +
		 * xtvEvent.getEventRecordStatus());
		 * TestLog.info("Event Record status : " +
		 * xtvEvent.getEventBookingTime());
		 */
		/*
		 * } catch (BookingException e) { TestLog.info(
		 * "[MrdvrAggregateListingSuite][printXTVEventinfo()] BookingException : "
		 * + e.getMessageId()); }
		 */

	}

	private static void printPDLEventinfo(PDLEvent pdlEvent) {

		TestLog.info("Name: " + pdlEvent.getName());
		try {
			TestLog.info("Duration: " + pdlEvent.getEventRecordDuration());
			TestLog.info("Locator : " + pdlEvent.getEventLocator());

		} catch (BookingException e) {
			TestLog
					.info("[MrdvrSortTypeFiltersSuite][printPDLEventinfo()] BookingException : "
							+ e.getMessageId());
		}
		/*
		 * try { TestLog.info("Name: " + pdlEvent.getName());
		 * TestLog.info("Rating: " + pdlEvent.getEventRating());
		 * TestLog.info("Content: " + pdlEvent.getEventContent());
		 * TestLog.info("Duration: " + pdlEvent.getEventDuration());
		 * TestLog.info("Start Time: " + pdlEvent.getEventStartTime());
		 * TestLog.info("Thumbnail URL: " + pdlEvent.getThumbnailURL());
		 * TestLog.info("Star Rating: " + pdlEvent.getStarRating());
		 * TestLog.info("Year Of Release: " + pdlEvent.getYearOfRelease());
		 * TestLog.info("is series event ?? : " + pdlEvent.isSeriesEvent());
		 * TestLog.info("Event Viewed Status: " +
		 * pdlEvent.getEventViewedStatus()); TestLog.info("Disk storage type " +
		 * pdlEvent.getEventDiskStoreType());
		 * TestLog.info("Event Record status : " +
		 * pdlEvent.getEventDownloadStatus());
		 * TestLog.info("Event Record status : " +
		 * pdlEvent.getEventBookingTime());
		 * 
		 * } catch (BookingException e) { TestLog.info(
		 * "[MrdvrAggregateListingSuite][printPDLEventinfo()] BookingException : "
		 * + e.getMessageId()); }
		 */

	}

	private static void printGroupContentinfo(GroupContent groupContent) {

		TestLog.info("Group Content name : printGroupContentInfo "
				+ groupContent.getTitle());
		// TestLog.info("Duration: "+groupContent.getLastEpisodeRecordedDuration());
		// TestLog.info("Locator: "+groupContent.getLocator());
		// TestLog.info("SubGenre: "+groupContent.getSubGenre());
		// TestLog.info("isLocked: "+groupContent.isLocked());

		/*
		 * TestLog .info("getNumberOfMembers: " +
		 * groupContent.getNumberOfMembers());
		 * TestLog.info("getParentalRating: " +
		 * groupContent.getParentalRating()); TestLog.info("getType: " +
		 * groupContent.getType()); TestLog.info("Star Rating: " +
		 * groupContent.getStarRating()); TestLog.info("Year Of Release: " +
		 * groupContent.getYearOfRelease());
		 * TestLog.info("GroupContent locator: " + groupContent.getLocator());
		 * TestLog.info("ParentGroupContent locatr: " +
		 * groupContent.getParentLocator());
		 */
	}

	/**
	 * Method to print Search Error compare SourceAndResultSame
	 * 
	 * @param status
	 *            :SearchStatus
	 */

	public static void printGlobalSearchStatus(int status) {

		TestLog.info("searchStatus  " + status);
		switch (status) {
		case SearchStatus.INITIATED:
			TestLog.info("searchStatus: Search INITIATED");
			break;
		case SearchStatus.IN_PROGRESS:
			TestLog.info("searchStatus: Search IN_PROGRESS");
			break;

		case SearchStatus.COMPLETED:
			TestLog.info("searchStatus: Search COMPLETED");
			break;
		case SearchStatus.RETRIEVAL_SUCCESS:
			TestLog.info("searchStatus: Search RETRIEVAL_SUCCESS");
			break;

		case SearchStatus.DISPOSE_SUCCESS:
			TestLog.info("searchStatus: Search DISPOSE_SUCCESS");
			break;

		case SearchStatus.FAILED:
			TestLog.info("searchStatus: Search FAILED");
			break;
		case SearchStatus.INTERRUPTED:
			TestLog.info("searchStatus: Search INTERRUPTED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("searchStatus: Search TIMEDOUT");
			break;
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("searchStatus: Search TIMEDOUT_STOP_FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("searchStatus: Search DISPOSE_FAILED");
			break;
		case SearchStatus.RETRIEVAL_FAILED:
			TestLog.info("searchStatus: Search RETRIEVAL_FAILED");
			break;
		case SearchStatus.RETRIEVAL_INSUFFICIENT:
			TestLog.info("searchStatus: Search RETRIEVAL_INSUFFICIENT");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("searchStatus: Search STOP_FAILED");
			break;
		case SearchStatus.EXPAND_RESULT_FAILED:
			TestLog.info("searchStatus: Search EXPAND_RESULT_FAILED");
			break;
		}

	}

	public static DVRFilter[] getDvrFilters(int eventstatus) {
		DVRFilter[] dvrFilters = null;

		dvrFilters = new DVRFilter[2];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);

		dvrFilters[1] = DVRFilter.getDVRFilter();
		dvrFilters[1]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);

		if (eventstatus == 1) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);
			dvrFilters[1]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);
		} else if (eventstatus == 2) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);
			dvrFilters[1]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);
		} else if (eventstatus == 3) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
			dvrFilters[1]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
		} else if (eventstatus == 4) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);
			dvrFilters[1]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);
		} else if (eventstatus == 5) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
			dvrFilters[1]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
		} else if (eventstatus == 6) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
			dvrFilters[1]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
		} else if (eventstatus == 7) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
			dvrFilters[1]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
		}
		TestLog.info("DVR is done");
		return dvrFilters;
	}

	public static DVRFilter[] getSeriesDVRFilters(int eventstatus) {
		DVRFilter[] dvrFilters = null;

		dvrFilters = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);

		if (eventstatus == 1) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);
		} else if (eventstatus == 2) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);
		} else if (eventstatus == 3) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
		} else if (eventstatus == 4) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);
		} else if (eventstatus == 5) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
		} else if (eventstatus == 6) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
		} else if (eventstatus == 7) {
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK
							| ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK);
		}

		return dvrFilters;
	}

	public static DVRFilter[] getDvrFiltersForDownloaded() {
		DVRFilter[] dvrFilters = null;

		dvrFilters = new DVRFilter[2];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);

		dvrFilters[1] = DVRFilter.getDVRFilter();
		dvrFilters[1]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_PUSH);

		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK
						| ContentFilterConstants.EVENT_STATUS_FAILED_DOWNLOAD_MASK
						| ContentFilterConstants.EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);
		dvrFilters[1]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK
						| ContentFilterConstants.EVENT_STATUS_FAILED_DOWNLOAD_MASK
						| ContentFilterConstants.EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);

		return dvrFilters;
	}

/*	public static GlobalSearchFilter setSourceType(
			GlobalSearchFilter globalSearchFilter, int sourceType) {

		if (globalSearchFilter != null) {

			if (sourceType == 1) {
				globalSearchFilter.setSource(SourceType.RECORDED);
			} else if (sourceType == 2) {
				globalSearchFilter.setSource(SourceType.GROUP);
			} else if (sourceType == 3) {
				globalSearchFilter.setSource(SourceType.RECORDED
						| SourceType.GROUP);
			}

		}

		return globalSearchFilter;
	}*/

	public static String getUDNfromLocator(String locator) {

		String udnValue = null;

		if (locator != null) {
			int index = locator.indexOf("uuid");
			if (index != -1) {
				udnValue = locator
						.substring(index, locator.indexOf("~", index));
			}

		}
		TestLog.info("UDN Value " + udnValue);
		return udnValue;
	}

	public static String getDeviceFriendlyName(Hashtable dev_List,
			String udnValue) {

		String friendlyName = null;

		if ((dev_List != null) && (udnValue != null) && (dev_List.size() > 0)) {

			friendlyName = (String) dev_List.get(udnValue);

		}

		return friendlyName;
	}

	public static Hashtable getEventInfoList(Hashtable boxInfoList,
			String boxName) {

		Hashtable evt_Info_List = null;
		BoxInfo boxInfo = null;

		if ((boxInfoList != null) && (boxInfoList.size() > 0)
				&& (boxName != null)) {

			boxInfo = (BoxInfo) boxInfoList.get(boxName);
			TestLog.info(" Box name "+boxInfo.getBoxName()); 
			if (boxInfo != null) {
				evt_Info_List = boxInfo.getEventInfoList();
			}
			TestLog.info("evt_Info_List ??? "+evt_Info_List);
			

		}

		return evt_Info_List;
	}

	public static EventInfo getEventinfo(Hashtable eventInfoList,
			String eventName, int startTime) {

		EventInfo evt_Info = null;

		if ((eventInfoList != null) && (eventInfoList.size() > 0)
				&& (eventName != null) && (startTime > 0)) {

			evt_Info = (EventInfo) eventInfoList.get(new Long(
					new HashKeyGenerator().getHashKey(eventName, startTime)));

		}

		return evt_Info;
	}

	public static EventInfo getEventinfo(Hashtable boxInfoList, String boxName,
			String eventName, int startTime) {

		EventInfo evt_Info = null;

		if ((boxInfoList != null) && (boxInfoList.size() > 0)
				&& (boxName != null) && (eventName != null) && (startTime > 0)) {

			evt_Info = getEventinfo(getEventInfoList(boxInfoList, boxName),
					eventName, startTime);

		}

		return evt_Info;
	}

	public static EventInfo getEventinfo(Hashtable boxInfoList,
			Hashtable deviceList, Event event, boolean isEventLocal) {

		EventInfo evt_Info = null;

		if ((boxInfoList != null) && (boxInfoList.size() > 0)
				&& (event != null)) {

			String deviceFriendlyName = null;

			TestLog.info("isEventLocal " + isEventLocal);

			if (isEventLocal) {
				deviceFriendlyName = "LOCAL";
			} else {
				if ((deviceList != null) && (deviceList.size() > 0)) {
					deviceFriendlyName = getDeviceFriendlyName(deviceList,
							getUDNfromLocator(event.getEventLocator()
									.toString()));
					TestLog.info("deviceFriendlyName " + deviceFriendlyName);
				}

			}
			TestLog.info("event start time "+event.getEventStartTime());
			TestLog.info("event Name " + event.getEventName());
			evt_Info = getEventinfo(boxInfoList, deviceFriendlyName, event
					.getEventName(), event.getEventStartTime());
		}

		return evt_Info;
	}

	/**
	 * Method to display the test results for the global search result items.
	 * 
	 * @param gsResult
	 *            Global Search result Item
	 */
	public static void printGlobalSearchResult(final SearchResultItem resultItem) {

		XTVEventLocator xtvLoc = null;

		TestLog
				.info("MrdvrAggregateListingSuite :printGlobalSearchResult() block start");
		if (resultItem != null) {
			TestLog.info("Is Collapsed: " + resultItem.isCollapsed());
			TestLog.info("Result Attributes: " + resultItem.getAttributes());
			TestLog.info("Relevency Score: " + resultItem.getRelevancyScore());
			TestLog.info("Content: " + resultItem.getContent());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());
				TestLog.info("Content Origin : " + content.getOrigin());
				switch (content.getSource()) {
				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;

					printXTVEventinfo(xtvEvent);

					xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();

					if (xtvLoc != null) {
						if (content.getOrigin() == ContentOriginType.LOCAL) {
							TestLog.info("XTV Prog Id: "
									+ xtvLoc.getXTVEventId());
						} else {
							TestLog.info("XTV Event locator: " + xtvLoc);
						}
					} else {
						TestLog.info("NULL xtvLocator");
					}

					break;

				case ContentSourceType.TYPE_DOWNLOADED:
					PDLEvent pdlEvent = (PDLEvent) content;

					printPDLEventinfo(pdlEvent);

					xtvLoc = (XTVEventLocator) pdlEvent.getEventLocator();
					if (xtvLoc != null) {
						if (content.getOrigin() == ContentOriginType.LOCAL) {
							TestLog.info("PDL Prog Id: "
									+ xtvLoc.getXTVEventId());
						} else {
							TestLog.info("PDL Event locator: " + xtvLoc);
						}
					} else {
						TestLog.info("NULL xtvLocator");
					}

					break;

				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_GROUP:
					GroupContent groupContent = (GroupContent) content;

					printGroupContentinfo(groupContent);

					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}
			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}
		TestLog.info("printGlobalSearchResult() block end");
	}

	public static XTVEventLocator getXtvLocatorFromGlobalSearchResult(
			final SearchResultItem resultItem) {

		XTVEventLocator xtvLoc = null;

		TestLog
				.info("MrdvrAggregateListingSuite :printGlobalSearchResult() block start");
		if (resultItem != null) {
			TestLog.info("Is Collapsed: " + resultItem.isCollapsed());
			TestLog.info("Result Attributes: " + resultItem.getAttributes());
			TestLog.info("Relevency Score: " + resultItem.getRelevancyScore());
			TestLog.info("Content: " + resultItem.getContent());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());
				TestLog.info("Content Origin : " + content.getOrigin());
				switch (content.getSource()) {
				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;

					printXTVEventinfo(xtvEvent);

					xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();

					if (xtvLoc != null) {
						if (content.getOrigin() == ContentOriginType.LOCAL) {
							TestLog.info("XTV Prog Id: "
									+ xtvLoc.getXTVEventId());
						} else {
							TestLog.info("XTV Event locator: " + xtvLoc);
						}
					} else {
						TestLog.info("NULL xtvLocator");
					}

					break;

				case ContentSourceType.TYPE_DOWNLOADED:
					PDLEvent pdlEvent = (PDLEvent) content;

					printPDLEventinfo(pdlEvent);

					xtvLoc = (XTVEventLocator) pdlEvent.getEventLocator();
					if (xtvLoc != null) {
						if (content.getOrigin() == ContentOriginType.LOCAL) {
							TestLog.info("PDL Prog Id: "
									+ xtvLoc.getXTVEventId());
						} else {
							TestLog.info("PDL Event locator: " + xtvLoc);
						}
					} else {
						TestLog.info("NULL xtvLocator");
					}

					break;

				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_GROUP:

					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}
			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		TestLog.info("printGlobalSearchResult() block end");

		return xtvLoc;

	}

	public static boolean validationforBooked(Content content, int eventStatus) {
		boolean success = false;

		TestLog.info("Content Source " + content.getSource());
		TestLog.info("Content orgin " + content.getOrigin());

		if (content.getSource() == ContentSourceType.TYPE_RECORDED) {
			XTVEvent xtvEvent = (XTVEvent) content;

			printXTVEventinfo(xtvEvent);

			try {
				int resultBookingType = xtvEvent.getEventBookingType();
				TestLog.info(" validationforBooked(): resultBookingType "
						+ resultBookingType);

				if (resultBookingType == BookingType.REMIND) {
					TestLog
							.info("Booking type are matching and Remind status is : "
									+ xtvEvent.getEventRemindStatus());

					if (eventStatus == XTVEventStatus.BOOKED) {
						TestLog.info("1");

						switch (xtvEvent.getEventRemindStatus()) {
						case RemindStatus.REMIND:
							success = getResultStatus(xtvEvent
									.getEventRemindStatus() == RemindStatus.REMIND);
							break;
						case RemindStatus.REMINDED:
							success = getResultStatus(xtvEvent
									.getEventRemindStatus() == RemindStatus.REMINDED);
							break;

						default:
							success = false;
							break;
						}

					}

				} else if (resultBookingType == BookingType.SCHEDULER_RECORD) {
					TestLog
							.info("Booking type are matching and Record  status is : "
									+ xtvEvent.getEventRecordStatus());

					if (eventStatus == XTVEventStatus.BOOKED) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.SCHEDULED_TO_RECORD);

					}

				} else if (resultBookingType == BookingType.SERIES_RECORD) {
					TestLog
							.info("Booking type are matching and Record status is : "
									+ xtvEvent.getEventRecordStatus());

					if (eventStatus == XTVEventStatus.BOOKED) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.SCHEDULED_TO_RECORD);

					}

				} else {
					TestLog
							.info("booking type are not matching resultBookingType "
									+ resultBookingType
									+ " bookingType"
									+ eventStatus);
					success = false;

				}
				/*
				 * if (bookingType ==
				 * ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_PUSH) { if
				 * (resultBookingType == BookingType.XPUSH) { success = true; }
				 * }
				 */
			} catch (BookingException e) {
				TestLog.info("BookingException while booking type "
						+ e.getMessageId());
			}
		} else if (content.getSource() == ContentSourceType.TYPE_PDL) {

			PDLEvent pdlEvent = (PDLEvent) content;

			printPDLEventinfo(pdlEvent);

			try {
				success = getResultStatus(pdlEvent.getEventBookingType() == eventStatus);
			} catch (BookingException e) {
				TestLog.info("BookingException while booking type "
						+ e.getMessageId());
			}

		}
		TestLog.info("validationforBooked  status  " + success);
		return success;
	}

	public static boolean validationforRecorded(Content content, int eventStatus) {
		boolean success = false;

		XTVEvent xtvEvent = (XTVEvent) content;

		printXTVEventinfo(xtvEvent);

		try {

			if ((xtvEvent.getEventBookingType() == BookingType.MANUAL_RECORD)
					|| (xtvEvent.getEventBookingType() == BookingType.SCHEDULER_RECORD)
					|| (xtvEvent.getEventBookingType() == BookingType.SERIES_RECORD)) {
				TestLog.info("Booking type are matching ");

				switch (eventStatus) {
				case ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK:
				case ContentFilterConstants.EVENT_STATUS_STARTING_RECORDING_MASK:

					if (xtvEvent.getContentStatus() == ContentStatus.COMPLETE) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.FULLY_RECORDED);

					} else if (xtvEvent.getContentStatus() == ContentStatus.NO_CONTENT) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.RECORDING);

					} else if (xtvEvent.getContentStatus() == ContentStatus.PARTIAL) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.PARTIAL_RECORDED);

					}

					break;

				case ContentFilterConstants.EVENT_STATUS_RECORDING_IN_PROGRESS_MASK:
				case ContentFilterConstants.EVENT_STATUS_STOPPING_RECORDING_MASK:

					if (xtvEvent.getContentStatus() == ContentStatus.COMPLETE) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.RECORDING);

					} else if (xtvEvent.getContentStatus() == ContentStatus.PARTIAL) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.PARTIAL_RECORDING);

					}

					break;

				case ContentFilterConstants.EVENT_STATUS_RECORDED_MASK:

					if (xtvEvent.getContentStatus() == ContentStatus.COMPLETE) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.FULLY_RECORDED);

					} else if (xtvEvent.getContentStatus() == ContentStatus.PARTIAL) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.PARTIAL_RECORDED);

					}

					break;

				case ContentFilterConstants.EVENT_STATUS_SUSPENDED_RECORDING_MASK:

					if (xtvEvent.getContentStatus() == ContentStatus.NO_CONTENT) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.FAILED_TO_RECORD);

					} else if (xtvEvent.getContentStatus() == ContentStatus.PARTIAL) {

						success = getResultStatus(xtvEvent
								.getEventRecordStatus() == RecordStatus.PARTIAL_RECORDED);

					}

					break;

				case ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK:

					success = getResultStatus(xtvEvent.getEventRecordStatus() == RecordStatus.FAILED_TO_RECORD);

					break;
				case ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK:

					success = getResultStatus(xtvEvent.getEventRecordStatus() == RecordStatus.PARTIAL_RECORDED);

					break;

				default:

					success = false;

					break;
				}

			} else {
				TestLog.info("booking type are not matching resultBookingType "
						+ xtvEvent.getEventBookingType() + " bookingType");
				success = false;
			}

			/*
			 * if (bookingType ==
			 * ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_PUSH) { if
			 * (xtvEvent.getEventBookingType() == BookingType.XPUSH) { success =
			 * true; } }
			 */

		} catch (BookingException e) {
			TestLog.info("BookingException: " + e.getMessageId());
		}
		TestLog.info("validationforRecorded status   " + success);
		return success;
	}

	public static boolean validationforPdl(Content content, int eventStatus) {

		boolean success = false;

		PDLEvent pdlEvent = (PDLEvent) content;

		printPDLEventinfo(pdlEvent);

		try {

			if (pdlEvent.getEventBookingType() == BookingType.CONTENT_DOWNLOAD) {
				TestLog.info("Booking type are matching ");

				switch (eventStatus) {
				case ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK:

					success = getResultStatus(pdlEvent.getEventDownloadStatus() == DownloadStatus.TO_DOWNLOAD);

					break;

				case ContentFilterConstants.EVENT_STATUS_STARTING_DOWNLOAD_MASK:

					success = getResultStatus(pdlEvent.getEventDownloadStatus() == DownloadStatus.STARTING_DOWNLOAD);

					break;

				case ContentFilterConstants.EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK:

					success = getResultStatus(pdlEvent.getEventDownloadStatus() == DownloadStatus.DOWNLOADING);

					break;

				case ContentFilterConstants.EVENT_STATUS_STOPPING_DOWNLOAD_MASK:

					success = getResultStatus(pdlEvent.getEventDownloadStatus() == DownloadStatus.ENDING_DOWNLOAD);

					break;
				case ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK:

					success = getResultStatus(pdlEvent.getEventDownloadStatus() == DownloadStatus.ENDED);

					break;

				case ContentFilterConstants.EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK:

					success = getResultStatus(pdlEvent.getEventDownloadStatus() == DownloadStatus.SUSPENDED);

					break;

				case ContentFilterConstants.EVENT_STATUS_FAILED_DOWNLOAD_MASK:

					success = getResultStatus(pdlEvent.getEventDownloadStatus() == DownloadStatus.ILLEGAL);

					break;

				default:

					success = false;

					break;
				}

			} else {
				TestLog.info("booking type are not matching");
				success = false;
			}
		} catch (BookingException e) {
			TestLog.info("BookingException while booking type "
					+ e.getMessageId());

			success = false;

		}

		return success;

	}

	public static boolean validationforGroup(Content content) {
		boolean success = false;
		GroupContent groupContent = (GroupContent) content;

		printGroupContentinfo(groupContent);

		if ((groupContent.getType() == GroupContent.GROUP_TYPE_PRESENTATION)
				&& (groupContent.getType() == GroupContent.GROUP_TYPE_PUSH)
				&& (groupContent.getType() == GroupContent.GROUP_TYPE_SERIES)
				&& (groupContent.getType() == GroupContent.GROUP_TYPE_SHOW)) {

			if (groupContent.getSeriesId() > 0) {

				success = true;
			}

			TestLog.info("getSeriesId " + groupContent.getSeriesId());
			TestLog.info("getType " + groupContent.getType());

		} else {
			success = false;
		}

		return success;
	}

	public static boolean validationforViewedStatus(Content content) {
		boolean success = false;

		switch (content.getSource()) {
		case ContentSourceType.TYPE_RECORDED:

			// validationforRecorded(content,eventStatus ,bookingType);

			XTVEvent xtvEvent = (XTVEvent) content;
			printXTVEventinfo(xtvEvent);
			try {
				if (xtvEvent.getEventViewedStatus() == true) {

					success = true;
				}
			} catch (BookingException e) {

			}

			break;

		case ContentSourceType.TYPE_PDL:
			// validationforDownloaded(content,bookingType);
			PDLEvent pdlEvent = (PDLEvent) content;

			printPDLEventinfo(pdlEvent);
			try {
				if (pdlEvent.getEventViewedStatus() == true) {

					success = true;
				}
			} catch (BookingException e) {

			}

			break;

		case ContentSourceType.TYPE_VOD:
		case ContentSourceType.TYPE_RESTART_TV:
		case ContentSourceType.TYPE_GROUP:
			break;

		default:
			TestLog.info("Invalid content source type");
			break;
		}

		return success;
	}

	private static boolean getResultStatus(boolean condition) {
		boolean status = false;

		if (condition) {
			status = true;
		} else {
			status = false;
		}

		return status;
	}

	public static boolean validateContent(Content content, int eventStatus) {

		boolean succeess = false;

		switch (content.getSource()) {

		case ContentSourceType.TYPE_RECORDED:

			succeess = validationforRecorded(content, eventStatus);

			break;

		case ContentSourceType.TYPE_PDL:

			succeess = validationforPdl(content, eventStatus);

			break;

		case ContentSourceType.TYPE_GROUP:

			succeess = validationforGroup(content);

			break;

		default:
			succeess = false;
			break;
		}

		return succeess;
	}

	public static void printGlobalSearchResultList(
			final GlobalSearchResultList gsResultList) {
		SearchResultItem gsResult = null;
		int size = 0;
		if (gsResultList != null) {
			TestLog
					.info("MrdvrAggregateListingSuite :printGlobalSearchResultList :Result List size: "
							+ gsResultList.size());
			while (size < gsResultList.size()) {
				TestLog.info("Result No " + gsResultList.getCurrentIndex());
				gsResult = (SearchResultItem) gsResultList.elementAt(size);
				printGlobalSearchResult(gsResult);
				size++;
			}
		}
	}

	public static boolean validateResult(SearchResultItem resultItem,
			int viewedStatus) {

		boolean status = false;
		Event event = null;
		EventInfo eventInfo = null;

		if ((resultItem != null)
				&& ((viewedStatus == GlobalSearchFilter.ENABLE)
						| (viewedStatus == GlobalSearchFilter.DISABLE) | (viewedStatus == MrdvrAggregateListingSuite.INVALID))) {

			event = MrdvrAggregateListingSuite
					.getEventFromSearchResultItem(resultItem);

			if (event != null) {

				eventInfo = MrdvrAggregateListingSuite.getEventinfo(
						MrdvrAggregateListingSuite.boxInfoList,
						MrdvrAggregateListingSuite.deviceList, event,
						isLocalResult(resultItem));

				TestLog
						.info("[MrdvrAggregateListingSuite][validateResult()] EventInfo : "
								+ eventInfo);

				if (eventInfo != null) {

					switch (viewedStatus) {
					case GlobalSearchFilter.ENABLE:
						if ((eventInfo.isViewed() && (MrdvrAggregateListingSuite
								.getViewedStatusFromSearchResutItem(resultItem)))) {
							status = true;
						} else {
							status = false;
						}
						break;

					case GlobalSearchFilter.DISABLE:
						if ((!eventInfo.isViewed() && (!MrdvrAggregateListingSuite
								.getViewedStatusFromSearchResutItem(resultItem)))) {
							status = true;
						} else {
							status = false;
						}
						break;

					case MrdvrAggregateListingSuite.INVALID:
						status = true;
						break;

					default:
						break;
					}

				} else {
					status = false;
				}
			}

		}

		return status;

	}

	private static boolean isLocalResult(SearchResultItem resultItem) {
		boolean status = false;

		if (resultItem != null) {
			if (resultItem.getContent().getOrigin() == ContentOriginType.LOCAL) {
				status = true;
			}
		}

		return status;
	}

}
