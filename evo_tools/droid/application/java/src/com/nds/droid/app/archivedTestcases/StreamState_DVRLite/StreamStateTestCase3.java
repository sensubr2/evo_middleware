package com.nds.droid.app.testcases.streamState_DVRLite;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;

import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/* stop stream , start play back A  ,  start paly back B : we should get notification for PLAYBACK B stream started , NO AV loss  */
public class StreamStateTestCase3 extends TestCase implements
		StreamStateListener {

	private boolean streamTypeNone;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVManager xtvMgr;
	private XTVEventLocator firstPlayBackEvent;
	private StreamManager streamManager;
	Listner listner = null;
	private XTVEventLocator currentEvent;
	private int currentEventID;
	private XTVEventLocator secondPlayBackEvent;
	private int eventID;
	private boolean secondPBStarted;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("INIT STARTED");
		try {
			streamManager = StreamManager.getInstance();
			listner = new Listner();
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
			streamManager.getStream().stop();
			stall(10000);
		} catch (StreamException e) {
			TestLog.debug("StreamException in init " + e.getMessageId());
			streamTypeNone = true;
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException---- >"
							+ e.getMessageId());
		}
		TestLog.debug("INIT ENDED");

		return true;

	}

	public void execute() {
		TestLog.debug("EXECUTE STARTED ");

		if (streamTypeNone) {
			// start play back here and tune to live
			xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xtvMgr = XTVManager.getInstance();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			try {
				xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(
						xEventFilter, XTVSortType.EVENT_START_TIME);
				TestLog.debug("xtvEventList size-->" + xtvEventList.size());
				if ((xtvEventList == null) || (xtvEventList.size() <= 1)) {
					TestLog.debug("recorded event list size  is less then two");
					return;
				} else {
					firstPlayBackEvent = (XTVEventLocator) xtvEventList
							.getEventLocatorAt(0);
					secondPlayBackEvent = (XTVEventLocator) xtvEventList
							.getEventLocatorAt(1);
				}

				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.debug("regidtered streamstate listner ");

				// start play back A

				streamManager.playback(firstPlayBackEvent, 0);
				TestLog.debug("Playback A DONE");

				// start play back B

				streamManager.playback(secondPlayBackEvent, 0);
				eventID = secondPlayBackEvent.getXTVEventId();
				secondPBStarted = true;

				TestLog.debug("Playback B DONE");
				TestLog.debug("eventID " + eventID);
				stall(40000);

			} catch (InvalidParameterException e) {
				TestLog.debug(" InvalidParameterException---- >"
						+ e.getMessageId());
			} catch (BookingException e) {
				TestLog.debug(" BookingException --- >" + e.getMessageId());
			} catch (StreamException e) {
				TestLog.debug(" StreamException --->" + e.getMessageId());
			} catch (IllegalArgumentException e) {
				TestLog.debug(" InvalidParameterException --->"
						+ e.getMessage());
			} catch (FeatureNotSupportedException e) {
				TestLog.debug(" FeatureNotSupportedException --->"
						+ e.getExceptionId());
			}

		} else {
			TestLog.debug("Srtrem is not in stopped stae ");
		}

		TestLog.debug("EXECUTE END ");
	}

	public void unInit() {

		TestLog.debug("TestCase3 in UnInit");
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException : while deregistering stream ");
		}
		xEventFilter = null;
		xtvEventList = null;
		xtvMgr = null;
		firstPlayBackEvent = null;
		streamManager = null;
		listner = null;
		secondPlayBackEvent = null;
		TestLog.debug("TestCase3 in UnInit ends");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);

		if (secondPBStarted) {
			if (newState == StreamStateListener.STREAM_STARTED
					&& streamType == StreamType.PLAYBACK) {

				TestLog.debug("Stream state notification recieved");
				TestLog.debug("Tune to PLAYBACK  is sucess");
				try {
					currentEvent = (XTVEventLocator) StreamManager
							.getInstance().getStream().getCurrentDecoderEvent()
							.getEventLocator();
					currentEventID = currentEvent.getXTVEventId();

					TestLog.debug("currentEventID " + currentEventID);
					TestLog.debug("eventID " + eventID);
					if (currentEventID == eventID) {
						TestLog.debug("TestCase :PASS");
						setResult(PASS);
						stall(0);
					} else {
						TestLog.debug("TestCase :FAIL");
						setResult(FAIL);
					}

				} catch (StreamException e) {
					TestLog.debug("StreamException----->" + e.getMessageId());
				}

			} else {
				TestLog.debug("No STREAM_STARTED callBack :");
			}
		}
	}

	public class Listner implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {

			if (newState == StreamStateListener.STREAM_STOPPED) {
				TestLog.debug("Stream Stoped");
				streamTypeNone = true;
			}

		}

	}

}
