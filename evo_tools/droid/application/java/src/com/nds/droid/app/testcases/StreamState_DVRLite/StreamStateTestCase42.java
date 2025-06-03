package com.nds.droid.app.testcases.streamState_DVRLite;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamPositionListener;
import com.nds.epg.stream.StreamPositionOrigin;
import com.nds.epg.stream.StreamSpeedListener;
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

/* from  playback A  stream , Trick modes BOF  ,  Speed change should be successful and reflected on Banner   */
public class StreamStateTestCase42 extends TestCase implements
		StreamSpeedListener, StreamPositionListener {

	private boolean playBackStarted;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVManager xtvMgr;
	private XTVEventLocator playBackEvent;

	private StreamManager streamManager;
	Listner listner = null;
	private boolean status;
	private XTVEvent firstEvent;
	int REWIND = -2000;
	private boolean streamSpeedChanged;
	private boolean testcasePass;
	private boolean rewindDone;
	private boolean streamStopCalled;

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
			// stop all stream
			streamManager.getStream().stop();
			streamStopCalled = true;

			stall(25000);
			status = true;
		} catch (StreamException e) {
			TestLog.debug("StreamException in init " + e.getMessageId());
			if (e.getMessageId() == StreamException.GET_FAILED) {
				try {
					streamManager.playback(playBackEvent, 0);
					TestLog.debug("Playback A DONE");
					status = true;
					streamStopCalled = false;
					stall(25000);
				} catch (InvalidParameterException e1) {
					TestLog
							.debug("InvalidParameterException : while PB in init  "
									+ e.getMessageId());
				} catch (StreamException e1) {
					TestLog.debug("StreamException : while PB in init  "
							+ e.getMessageId());
				}
			}
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException---- >" + e.getMessageId());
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

				// Trick modes : rewind until reach BOF

				streamManager.registerListener(
						StreamListener.STREAM_SPEED_LISTENER, this);
				streamManager.registerListener(
						StreamListener.STREAM_POSITION_LISTENER, this);
				streamManager.getStream().setSpeed(REWIND);
				rewindDone = true;
				TestLog.debug("STREAM Trick modes DONE");
				stall(40000);

			} catch (StreamException e) {
				TestLog.debug(" StreamException --->" + e.getMessageId());
			} catch (IllegalArgumentException e) {
				TestLog
						.debug(" InvalidParameterException --->"
								+ e.getMessage());
			} catch (FeatureNotSupportedException e) {
				TestLog.debug(" FeatureNotSupportedException --->"
						+ e.getExceptionId());
			} catch (InvalidParameterException e) {
				TestLog
						.debug(" InvalidParameterException --->"
								+ e.getMessage());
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
			streamManager.deRegisterListener(
					StreamListener.STREAM_SPEED_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_POSITION_LISTENER, this);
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

			if (streamStopCalled) {
				if (newState == StreamStateListener.STREAM_STOPPED) {
					TestLog.debug("STREAM_STOPPED");
					streamStopCalled = false;
					// start play back A
					try {
						streamManager.playback(playBackEvent, 0);
						TestLog.debug("Playback A DONE");
					} catch (InvalidParameterException e) {
						TestLog.debug(" InvalidParameterException --->"
								+ e.getMessage());
					} catch (StreamException e) {
						TestLog
								.debug(" StreamException  : while starting playback A ->"
										+ e.getMessage());
					}

				}
			}
			if (newState == StreamStateListener.STREAM_STARTED
					&& streamType == StreamType.PLAYBACK) {
				TestLog.debug("PLAYBACK :STREAM_STARTED");
				playBackStarted = true;
			}

		}

	}

	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog.debug("Inside streamSpeedChanged  42 : streamType : "
				+ streamType + "and newSpeed : " + newSpeed);
		if (newSpeed == REWIND && streamType == StreamType.PLAYBACK) {
			TestLog.debug("PLAYBACK REVIND ");
			streamSpeedChanged = true;
		}

	}

	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		TestLog.debug("streamPositionChanged");
		TestLog.debug("Inside streamPositionChanged : positionOrigin : "
				+ positionOrigin + "and positionOffset : " + positionOffset);

		if (streamSpeedChanged) {
			if ((positionOrigin == StreamPositionOrigin.BEGINING)
					&& (positionOffset == 0)) {
				TestLog.debug("position Origin is FILE BEGINING ");
				testcasePass = true;

			}
			if (rewindDone) {
				if (testcasePass) {
					TestLog.debug("TestCase : PASS");
					setResult(PASS);
				} else {
					TestLog.debug("TestCase : FAIL");
					setResult(FAIL);
				}

			}

		}

	}
}
