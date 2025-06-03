package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.QueryType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

public class PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService extends
		TestCase implements StreamStateListener, ConflictListener {

	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;

	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;

	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();

	private Service mainService = null;

	private Service otherService = null;
		
	private Event otherEvent = null;
	
	
	private Event event = null;
	private RecordHelper recordHelper = null;
	private RecordXtvEventListenerImpl recordXtvEventListenerImpl = new RecordXtvEventListenerImpl();
	
	private XTVEventLocator xtvEventLocator1 = null;
	private XTVEventLocator xtvEventLocator2 = null;

	private boolean isPIPTuned = false;
	private boolean isRecorded = false;
	private boolean isMainTuned = false;

	private int pipContextId = -1;
	private int liveTuners  = 0;
	private int recordingTuners = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] Inside init()");

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] Get RecordHelper");
		recordHelper = new RecordHelper();

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] Delete all recorded events");
		PIPSuite.deleteAllRecordedEvents();

		try {
			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] Get Service");
			mainService = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);

			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] Tune in Main");
			streamManager.tune(mainService.getServiceLocator());

			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);

		} catch (InvalidLocatorException e) {
			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] InvalidLocatorException "
							+ e.getMessageId() + " : " + e.getMessage());
		} catch (StreamException e) {
			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] StreamException "
							+ e.getMessageId() + " : " + e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] InvalidParameterException "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][init()] Exit from init()");
		return true;
	}

	public void execute() {

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][execute()] Inside execute()");
		if (isPIPTuned) {

			TestLog.info("[PIP_060_TuneinMainTuneRecordinginPIPRecordinginOtherService][execute()] Getting Service");
			otherService = PIPSuite.getService(2);
			
			TestLog.info("[PIP_060_TuneinMainTuneRecordinginPIPRecordinginOtherService][execute()] Getting Event");
			otherEvent = PIPSuite.getEventfromService(otherService);
			
			TestLog.info("[PIP_060_TuneinMainTuneRecordinginPIPRecordinginOtherService][execute()] Event name : "+otherEvent.getEventName());
			
			if(otherEvent != null){
				
				try {
					
					TestLog.info("[PIP_060_TuneinMainTuneRecordinginPIPRecordinginOtherService][execute()] Registering ResourceConflictManagement Listener ");
					recordHelper.registerRCMListener(this);
					
					
					TestLog.info("[PIP_060_TuneinMainTuneRecordinginPIPRecordinginOtherService][execute()] Starting Record");
					recordHelper.addXTVBooking(otherEvent, BookingType.SCHEDULER_RECORD);
					xtvEventLocator2 = recordHelper.currLoc;
					
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_060_TuneinMainTuneRecordinginPIPRecordinginOtherService][execute()] InvalidException : "+e.getMessage());
				} catch (BookingException e) {
					TestLog.info("[PIP_060_TuneinMainTuneRecordinginPIPRecordinginOtherService][execute()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
				} catch (ConflictException e) {
					TestLog.info("[PIP_060_TuneinMainTuneRecordinginPIPRecordinginOtherService][execute()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
				}	
								
			}
			
			TestLog.info("[PIP_060_TuneinMainTuneRecordinginPIPRecordinginOtherService][execute()] Waiting  for Record");
			stall(PIPSuite.RECORD_STALL_TIME);

		}

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][execute()] Wait for tune in main");
		stall(PIPSuite.TUNE_STALL_TIME);

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][execute()] Exit from execute()");
	}

	public void unInit() {

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] Inside unInit()");

		try {

			if (streamManager != null) {
				TestLog
						.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] De Register Listener ");
				streamManager.deRegisterListener(
						StreamListener.STREAM_STATE_LISTENER, this);
			}

			if (isMainTuned) {
				TestLog
						.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] Stop stream");
				streamManager.getStream().stop();
			}

			if (playerContextManager != null && playerContext != null) {

				TestLog
						.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] Remove Listener from PlayerContext");
				playerContext.removeListener(listener);

				TestLog
						.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] Stop PlayerContext");
				playerContext.stop();

			}

			if (recordHelper != null) {

				TestLog.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] De Register RecordListener ");
				recordHelper.deRegisterRecordListener(
						recordXtvEventListenerImpl, recordXtvEventListenerImpl);

				TestLog.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] De Register RCMListener ");
				recordHelper.deRegisterRCMListener(this);

				if (isRecorded) {

					TestLog.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator1,CancelOption.USER_RECORD_SUSPEND);

					TestLog
							.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord((XTVEvent)XTVManager.getInstance().getXTVEvent(xtvEventLocator1));

				}
			}

		} catch (InvalidParameterException e) {
			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] InvalidParameterException : "
							+ e.getMessageId() + " : " + e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] InvalidLocatorException : "
							+ e.getMessage());
		} catch (BookingException e) {
			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] BookingException : "
							+ e.getMessageId() + " : " + e.getMessage());
		} catch (StreamException e) {
			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] StreamException : "
							+ e.getMessageId() + " : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] PlayerContextException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		listener = null;
		mainService = null;
		otherService = null;
		otherEvent = null;
		event = null;
		recordHelper = null;
		recordXtvEventListenerImpl = null;
		xtvEventLocator1 = null;
		xtvEventLocator2 = null;

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][unInit()] Exit from unInit()");
	}

	class PlayerContextStatusListenerImpl implements
			PlayerContextStatusListener {

		public void receivePlayerContextUpdate(
				PlayerContextEvent playerContextEvent) {

			StreamStateEvent streamStateEvent = null;

			TestLog
					.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");

			TestLog
					.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Type : "
							+ playerContextEvent.getType());

			switch (playerContextEvent.getType()) {

			case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:

				TestLog
						.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStaeEvent");
				streamStateEvent = (StreamStateEvent) playerContextEvent;
				TestLog
						.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event State : "
								+ streamStateEvent.getState()
								+ " Type : "
								+ streamStateEvent.getStreamType());

				if (streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE) {

					if (streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED) {
						isPIPTuned = true;
					} else if (streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
						TestLog
								.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stream state stopped");
						isPIPTuned = false;
					}

				} else {
					TestLog
							.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "
									+ streamStateEvent.getStreamType());
					isPIPTuned = false;
				}
				break;

			default:
				break;
			}

			TestLog
					.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Is PIP status : "
							+ isPIPTuned);
			TestLog
					.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
		}

	}

	class RecordXtvEventListenerImpl implements RecordListener,
			XTVEventListener {

		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			TestLog
					.info("[RecordXtvEventListenerImpl][recordNotification()] Inside recordNotification()");

			TestLog
					.info("[RecordXtvEventListenerImpl][recordNotification()] RecordNotificationType : "
							+ type);
			if (type == RecordNotificationType.RECORD_STARTED) {

				isRecorded = true;

				if (!isPIPTuned) {
					TestLog
							.info("[RecordXtvEventListenerImpl][recordNotification()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();

					TestLog
							.info("[RecordXtvEventListenerImpl][recordNotification()] Create playerContextManager");
					// create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog
								.info("[RecordXtvEventListenerImpl][recordNotification()] Get PlayerContexts. Size : "
										+ playerContexts.length);

						// create PIP context
						for (int index = 0; index < playerContexts.length; index++) {

							playerContext = playerContexts[index];

							if (!playerContext.isPrimary()) {
								TestLog
										.info("[RecordXtvEventListenerImpl][recordNotification()] Add Listener with PIP PlayerContext");
								playerContext.addListener(listener);
								pipContextId = playerContext.getContextID();
								TestLog
										.info("[RecordXtvEventListenerImpl][recordNotification()] PIP ContextId : "
												+ pipContextId);
								break;
							} else {
								// mainContextId = playerContext.getContextID();
								pipContextId = playerContext.getContextID();
								TestLog
										.info("[RecordXtvEventListenerImpl][recordNotification()] Main ContextId : "
												+ pipContextId);
							}
						}

						TestLog
								.info("[RecordXtvEventListenerImpl][recordNotification()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite
								.getServiceLocator(PIPSuite.PIP_CHANNEL));

						TestLog
								.info("[RecordXtvEventListenerImpl][recordNotification()] Wait for tune in pip");
						stall(PIPSuite.TUNE_STALL_TIME);

					} catch (PlayerContextException e) {
						if (e.getMessageId() == PlayerContextException.GET_FAILED) {
							TestLog
									.info("[RecordXtvEventListenerImpl][recordNotification()] Get Player Context Failed");
						}
					}
				}

				// TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] TestCase is Passing");
				// setResult(PASS);

			} else {
				// setResult(FAIL);
			}

			TestLog
					.info("[RecordXtvEventListenerImpl][recordNotification()] Exit from recordNotification()");
		}

		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {
			TestLog
					.info("[RecordXtvEventListenerImpl][xtvEventNotification()] xtvEventNotification Type : "
							+ type);

		}

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] Inside streamStateChanged()");

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] StreamType : "
						+ streamType + "  NewState : " + newState);
		if (streamType == StreamStateEvent.STREAM_TYPE_LIVE) {

			if (newState == StreamState.STREAM_STATE_STARTED) {
				isMainTuned = true;

				TestLog
						.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] Getting Event");
				event = PIPSuite.getEventfromService(mainService);
				TestLog.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] Event name : " + event.getEventName());

				if (event != null) {

					try {
						
						TestLog.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] Registering Record Listener and ResourceConflictManagement Listener ");
						recordHelper.registerRecordListener(recordXtvEventListenerImpl,	recordXtvEventListenerImpl);

						TestLog.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] Starting Record");
						recordHelper.addXTVBooking(event,BookingType.SCHEDULER_RECORD);
						xtvEventLocator1 = recordHelper.currLoc;
						
						stall(PIPSuite.RECORD_STALL_TIME);

					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] InvalidException : "+ e.getMessage());
						
					} catch (BookingException e) {
						TestLog.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] BookingException : "+ e.getMessageId()+ " : "+ e.getMessage());
					} catch (ConflictException e) {
						TestLog.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] ConflictException : "+ e.getMessageId()+ " : "+ e.getMessage());
					}

				}

			} else if (newState == StreamState.STREAM_STATE_STOPPED) {

				TestLog
						.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] Stream state stopped");
				isMainTuned = false;

			}

		} else {
			TestLog
					.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] Invalid Stream type. Stream Type : "
							+ streamType);
			isMainTuned = false;
		}

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] Is Main Status : "
						+ isMainTuned);

		TestLog
				.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][streamStateChanged()] Exit from streamStateChanged()");
	}

	public boolean conflictNotification(int xtvConflictType,int conflictIdentifier, int conflictReason) {
		TestLog
				.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Inside conflictNotification()");
		Locator[] locators = null;
		DVBServiceLocator locator = null;
		EventList eventList = null;
		XTVEventLocator xtvLocator = null;

		TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Xtv Conflict Type : " + xtvConflictType);
		TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Conflict Identifier : " + conflictIdentifier);
		TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Conflict Reason : " + conflictReason);

		try {
			TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Opening session");
			int sessionHandle = ResourceConflictManager.getInstance().openConflictSession(conflictIdentifier);

			TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Getting conflict Event List");
			eventList = ResourceConflictManager.getInstance().getConflictEventList(conflictIdentifier, sessionHandle,QueryType.MONITORING_AFFECTING_SET);
			
			TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Event List Size is : "+eventList.size());
			for(int index = 0; index < eventList.size(); index++){
				
				TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Get XTVLocator ");
				xtvLocator = (XTVEventLocator) eventList.getEventLocatorAt(index);
				
				TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] XTVLocator id  : "+xtvLocator.getXTVEventId());
				
				if(xtvLocator.getXTVEventId() == 10000000){
					
					liveTuners++;
					
				} else {
					TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator1));
					TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator2));
				}
				
				
			}
			
			if(liveTuners > 0){
				TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Get Locators ");
				locators = ResourceConflictManager.getInstance().getConflictLiveLocators();

				for (int i = 0; i < locators.length; i++) {
					TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Get Locator ");
					locator = (DVBServiceLocator) locators[i];
					TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Locator  : "+ i + " : " + locator.getType());
					TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Locator  : "+ i + " : " +locator.getServiceId());
				}
			}
			
			if(recordingTuners > 0){
				
			}
			
			switch (xtvConflictType) {
			case ConflictType.TUNER_IMMEDIATE:

				if (conflictReason == ConflictReason.RECORD_STARTING) {
					TestLog
							.info("[PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService] [conflictNotification()]"
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					setResult(PASS);
				} else {

					TestLog
							.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictReason);
					setResult(FAIL);
				}

				break;

			default:
				break;
			}

			/* Release ConflictIdentifier */
			// ResourceConflictManager.getInstance().releaseConflictIdentifier(conflictIdentifier);
			
			TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Closing session");
			 ResourceConflictManager.getInstance().closeConflictSession(conflictIdentifier, sessionHandle);
			
		} catch (ConflictException e) {
			TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] ConflictException : "+ e.getMessageId() + " : " + e.getMessage());
			// setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] InvalidLocatorException : "+ e.getMessageId() + " : " + e.getMessage());
		}

		TestLog
				.info(" [PIP_066_TuneRecordinginMainLiveinPIPRecordingOtherService][conflictNotification()] Exit from conflictNotification()");
		return false;
	}
	
}