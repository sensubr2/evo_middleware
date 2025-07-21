package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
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

public class PIP_064_TuneinMainRecordingRecordingOtherService extends TestCase implements StreamStateListener,ConflictListener{
	
	private StreamManager streamManager = null;
	
	private Service otherService = null;
	private Service service = null;
	
	private Event otherEvent = null;
	private Event event = null;
	
	
	private RecordHelper recordHelper = null;
	private RecordXtvEventListenerImpl recordXtvEventListenerImpl = new RecordXtvEventListenerImpl();
	private XTVEventLocator xtvEventLocator1 = null;
	private XTVEventLocator xtvEventLocator2 = null;
	
	private boolean isMainTuned = false;
	private boolean isRecordStarted = false;
	
	private int liveTuners  = 0;
	private int recordingTuners = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] Inside init()");

		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] Get RecordHelper");
		recordHelper = new RecordHelper();

		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] Delete all recorded events");
		PIPSuite.deleteAllRecordedEvents();
		
		try {
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		
		
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][execute()] Inside execute()");
		if(isRecordStarted){
			
			try {
				
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][execute()] Register RCMListener ");
				recordHelper.registerRCMListener(this);
				
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][execute()] Getting Service");
				otherService = PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
				
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][execute()] Getting Event");
				otherEvent = PIPSuite.getEventfromService(otherService);
				
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][execute()] Event name : "+otherEvent.getEventName());
				
				if(otherEvent != null){
					
					TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][execute()] Starting Record");
					recordHelper.addXTVBooking(otherEvent, BookingType.SCHEDULER_RECORD);	
					xtvEventLocator2 = recordHelper.currLoc;
									
				}
				
			} catch (InvalidParameterException e) {
				TestLog.info("[TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinMain][execute()] InvalidException : "+e.getMessage());
			} catch (BookingException e) {
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][execute()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
			} catch (ConflictException e) {
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][execute()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
			} 
		
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][execute()] Waiting Record");
			stall(PIPSuite.RECORD_STALL_TIME);
			
		}
		
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] Inside unInit()");
				
		try {
			
			if(streamManager != null){
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			if(recordHelper != null){
				
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] De Register RecordListener ");
				recordHelper.deRegisterRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
				
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] De Register RCMListener ");
				recordHelper.deRegisterRCMListener(this);
				
				/*if(isRecordStarted){
					TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] Get current recording xtvEvent");
					xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(mainEvent.getEventLocator());
					
					TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator(),	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord(xtvEvent);
				}*/
				
				if(isRecordStarted){
					
					TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator1,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] Delete current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator1));
				}
				
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		streamManager = null;
		otherService = null;
		service = null;
		otherEvent = null;
		event = null;
		recordHelper = null;
		recordXtvEventListenerImpl = null;
		xtvEventLocator1 = null;
		xtvEventLocator2 = null;
		
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][unInit()] Exit from unInit()");
	}
	
	
	class RecordXtvEventListenerImpl implements RecordListener,XTVEventListener{

		
		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Inside recordNotification() ");
			
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] RecordNotificationType : "+type);
			if (type == RecordNotificationType.RECORD_STARTED){
				
				if(!isRecordStarted  && isMainTuned){
					isRecordStarted = true;
										
				} else if(!isRecordStarted && isMainTuned ){
					isRecordStarted = true;
				}
				
				//TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] TestCase is Passing");
				//setResult(PASS);
				
		    } else {
				//setResult(FAIL);
			}
			
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Exit from recordNotification() ");
		}

		
		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {
			TestLog.info("[RecordXtvEventListenerImpl][xtvEventNotification()] xtvEventNotification Type : "+type);
			
		}
		
	}


	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Getting Event");
				service = PIPSuite.getService(PIPSuite.PIP_CHANNEL);
				
				
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Getting Event");
				event = PIPSuite.getEventfromService(service);
				
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Event name : "+event.getEventName());
				
				if(event != null){
					
					try {
						
						TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Registering Record Listeners ");
						recordHelper.registerRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
						
						TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Starting Record");
						recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
						xtvEventLocator1 = recordHelper.currLoc;
						
						TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Waiting Record");
						stall(PIPSuite.RECORD_STALL_TIME);
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] InvalidException : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (ConflictException e) {
						TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
					}	
									
				}
				
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_064_TuneinMainRecordingRecordingOtherService][streamStateChanged()] Exit from streamStateChanged()");
	}

	public boolean conflictNotification(int xtvConflictType,int conflictIdentifier, int conflictReason) {
		TestLog
				.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Inside conflictNotification()");
		Locator[] locators = null;
		DVBServiceLocator locator = null;
		EventList eventList = null;
		XTVEventLocator xtvLocator = null;

		TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Xtv Conflict Type : " + xtvConflictType);
		TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Conflict Identifier : " + conflictIdentifier);
		TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Conflict Reason : " + conflictReason);

		try {
			TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Opening session");
			int sessionHandle = ResourceConflictManager.getInstance().openConflictSession(conflictIdentifier);

			TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Getting conflict Event List");
			eventList = ResourceConflictManager.getInstance().getConflictEventList(conflictIdentifier, sessionHandle,QueryType.MONITORING_AFFECTING_SET);
			
			TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Event List Size is : "+eventList.size());
			for(int index = 0; index < eventList.size(); index++){
				
				TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Get XTVLocator ");
				xtvLocator = (XTVEventLocator) eventList.getEventLocatorAt(index);
				
				TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] XTVLocator id  : "+xtvLocator.getXTVEventId());
				
				if(xtvLocator.getXTVEventId() == 10000000){
					
					liveTuners++;
					
				} else {
					TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator1));
					TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator2));
				}
				
				
			}
			
			if(liveTuners > 0){
				TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Get Locators ");
				locators = ResourceConflictManager.getInstance().getConflictLiveLocators();

				for (int i = 0; i < locators.length; i++) {
					TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Get Locator ");
					locator = (DVBServiceLocator) locators[i];
					TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Locator  : "+ i + " : " + locator.getType());
					TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Locator  : "+ i + " : " +locator.getServiceId());
				}
			}
			
			if(recordingTuners > 0){
				
			}
			
			switch (xtvConflictType) {
			case ConflictType.TUNER_IMMEDIATE:

				if (conflictReason == ConflictReason.RECORD_STARTING) {
					TestLog
							.info("[PIP_064_TuneinMainRecordingRecordingOtherService] [conflictNotification()]"
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					setResult(PASS);
				} else {

					TestLog
							.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictReason);
					setResult(FAIL);
				}

				break;

			default:
				break;
			}

			/* Release ConflictIdentifier */
			// ResourceConflictManager.getInstance().releaseConflictIdentifier(conflictIdentifier);
			
			TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Closing session");
			 ResourceConflictManager.getInstance().closeConflictSession(conflictIdentifier, sessionHandle);
			
		} catch (ConflictException e) {
			TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] ConflictException : "+ e.getMessageId() + " : " + e.getMessage());
			// setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] InvalidLocatorException : "+ e.getMessageId() + " : " + e.getMessage());
		}

		TestLog
				.info(" [PIP_064_TuneinMainRecordingRecordingOtherService][conflictNotification()] Exit from conflictNotification()");
		return false;
	}
	
}