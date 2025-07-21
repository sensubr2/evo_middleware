package com.nds.droid.app.testcases.streamState_DVRLite;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.testcases.streamState_DVRLite.StreamStateTestCase35.Listner;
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
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/* from  playback A  stream ,  Stop all stream  ,   notification for stream should get  */
public class StreamStateTestCase39 extends TestCase {

	private boolean playBackStarted;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVManager xtvMgr;
	private XTVEventLocator playBackEvent;

	private StreamManager streamManager;
	Listner listner = null;
	private boolean status;
	private XTVEvent firstEvent;
	private boolean streamTypeNone;
	private boolean streamStoppCalled;
	private boolean firstStreamStoppCalled;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("INIT STARTED");
		streamManager = StreamManager.getInstance();
		listner = new Listner();
		xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xtvMgr = XTVManager.getInstance();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
		try {
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter,
					XTVSortType.EVENT_START_TIME);
			TestLog.debug("xtvEventList size-->" + xtvEventList.size());
			if ((xtvEventList == null) || (xtvEventList.size() < 2)) {
				TestLog.debug("recorded event list size is less than two");
				return false;
			} else {
				firstEvent = (XTVEvent) xtvEventList.elementAt(0);
				playBackEvent = (XTVEventLocator) firstEvent.getEventLocator();
			}

			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
			TestLog.debug("regigtered streamstate listner ");

			// go to stand by i.e. stream stop
			streamManager.getStream().stop();
			TestLog.debug("STREAM STOP DONE");
			firstStreamStoppCalled = true;
			stall(20000);

			status = true;
		} catch (StreamException e) {
			TestLog.debug("StreamException in init " + e.getMessageId());
			if (e.getMessageId() == StreamException.GET_FAILED) {
				// start play back A
				try {
					streamManager.playback(playBackEvent, 0);
					TestLog.debug("Playback A DONE");
					stall(15000);
					status = true;
				} catch (InvalidParameterException e1) {
					TestLog.debug("InvalidParameterException   "
							+ e.getMessageId());
				} catch (StreamException e1) {
					TestLog.debug("StreamException  : while PB "
							+ e.getMessageId());
				}
			}
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException---- >"
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug("BookingException in init " + e.getMessageId());
		}
		TestLog.debug("INIT ENDED");

		return status;

	}

	public void execute() {
		TestLog.debug("EXECUTE STARTED ");

		if (playBackStarted) {
			try {
				TestLog.debug("EXECUTE STARTED ");
				// go to stand by i.e. stream stop
				streamManager.getStream().stop();
				TestLog.debug("STREAM STOP DONE");
				streamStoppCalled = true;
				stall(20000);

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
			TestLog.debug("play back not started  ");
		}

		TestLog.debug("EXECUTE ENDS ");
	}

	public void unInit() {

		TestLog.debug("TestCase in UnInit");
		try {

			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException : while deregistering stream ");
		}
		xEventFilter = null;
		xtvEventList = null;
		xtvMgr = null;
		playBackEvent = null;
		streamManager = null;
		listner = null;
		TestLog.debug("TestCase in UnInit ends");

	}

	public class Listner implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.debug("Callback for streamstateChanged");
			TestLog.debug("StreamType : " + streamType + "and NewState : "
					+ newState);
			if (newState == StreamStateListener.STREAM_STARTED
					&& streamType == StreamType.PLAYBACK) {
				TestLog.debug("PLAYBACK :STREAM_STARTED");

				playBackStarted = true;
			}

			if (firstStreamStoppCalled) {
				if (newState == StreamStateListener.STREAM_STOPPED) {
					TestLog.debug("STREAM_STOPPED");
					try {
						streamManager.playback(playBackEvent, 0);
						TestLog.debug("Playback A DONE");
					} catch (InvalidParameterException e1) {
						TestLog.debug("InvalidParameterException   "
								+ e1.getMessageId());
					} catch (StreamException e1) {
						TestLog.debug("StreamException  : while PB "
								+ e1.getMessageId());
					}

				}
			}

			if (streamStoppCalled) {
				if (newState == StreamStateListener.STREAM_STOPPED) {
					TestLog.debug("STREAM_STOPPED");
					streamTypeNone = true;
				}

				if (streamTypeNone) {
					TestLog.debug("STREAM_STOPPED : TESTCASE PASS");
					setResult(PASS);
					stall(0);
				} else {
					TestLog.debug("STREAM_NOT_STOPPED : TESTCASE FAIL");
					setResult(FAIL);
				}
			}
		}

	}

}
