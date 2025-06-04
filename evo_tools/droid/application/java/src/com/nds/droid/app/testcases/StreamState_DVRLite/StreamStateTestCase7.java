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

/* stop stream , start play back , we should get notification for LIVE stream Started , NO AV loss  */
public class StreamStateTestCase7 extends TestCase implements
		StreamStateListener {

	private boolean streamTypeNone;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVManager xtvMgr;
	private XTVEventLocator firstEvent;
	private StreamManager streamManager;
	Listner listner = null;
	private boolean playBackStarted;
	private boolean playBackCalled;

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
			if (StreamException.GET_FAILED == e.getMessageId()) {
				TestLog.debug("Exception will raise if all stream are stopped");
				streamTypeNone = true;
			}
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
				if ((xtvEventList == null) || (xtvEventList.size() <= 0)) {
					TestLog.debug("recorded event list size is zero");
					return;
				} else {
					firstEvent = (XTVEventLocator) xtvEventList
							.getEventLocatorAt(0);
				}
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				// start play back
				streamManager.playback(firstEvent, 0);
				playBackCalled = true;
				stall(20000);

			} catch (InvalidParameterException e) {
				TestLog.debug(" InvalidParameterException---- >"
						+ e.getMessageId());
			} catch (BookingException e) {
				TestLog.debug(" BookingException --- >" + e.getMessageId());
			} catch (StreamException e) {
				TestLog.debug(" StreamException --->" + e.getMessageId());
			} catch (IllegalArgumentException e) {
				TestLog.debug(" InvalidParameterException --->");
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

		TestLog.debug("TestCase in UnInit");
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" exception while deRegistering stream : InvalidParameterException ");
		}

		xEventFilter = null;
		xtvEventList = null;
		xtvMgr = null;
		firstEvent = null;
		streamManager = null;
		listner = null;
		TestLog.debug("TestCase in UnInit ends");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);
		if (playBackCalled) {
			if (newState == StreamStateListener.STREAM_STARTED
					&& streamType == StreamType.PLAYBACK) {

				TestLog.debug("Stream state notification recieved");
				TestLog.debug("PLAYBACK : STREAM_STARTED");
				playBackStarted = true;

			} else {
				TestLog.debug("No STREAM_STARTED callBack :");
			}

			if (playBackStarted) {
				TestLog.debug("Testcase PASS");
				setResult(PASS);
			} else {
				TestLog.debug("Testcase FAIL");
				setResult(FAIL);
			}
		}
	}

	public class Listner implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {

			if (newState == StreamStateListener.STREAM_STOPPED) {
				TestLog.debug("Strem Stoped in listner");
				streamTypeNone = true;
			}

		}

	}

}
