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

public class PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain extends TestCase implements StreamStateListener,ConflictListener{
	
	private StreamManager streamManager = null;
	
	private Service mainService = null;
	private Service pipService = null;
	private Service otherService = null;
	
	private Event mainEvent = null;
	private Event pipEvent = null;
	private Event otherEvent = null;
	
	private RecordHelper recordHelper = null;
	private RecordXtvEventListenerImpl recordXtvEventListenerImpl = new RecordXtvEventListenerImpl();
	private XTVEventLocator xtvEventLocator1 = null;
	private XTVEventLocator xtvEventLocator2 = null;
	private XTVEventLocator xtvEventLocator3 = null;
	
	private boolean isMainTuned = false;
	private boolean isMainRecordingStarted = false;
	private boolean isRecordingStarted = false;
	
	private int liveTuners  = 0;
	private int recordingTuners = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] Inside init()");

		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] Get RecordHelper");
		recordHelper = new RecordHelper();

		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] Delete all recorded events");
		PIPSuite.deleteAllRecordedEvents();
		
		try {
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] Tune in Main");
			mainService = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			streamManager.tune(mainService.getServiceLocator());
						
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		
		
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] Inside execute()");
		if(isRecordingStarted){
			
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] Getting Service");
			otherService = PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
			
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] Getting Event");
			otherEvent = PIPSuite.getEventfromService(otherService);
			
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] Event name : "+otherEvent.getEventName());
			
			if(otherEvent != null){
				
				try {
					
					TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] Registering ResourceConflictManagement Listener ");
					recordHelper.registerRCMListener(this);
					
					
					TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] Starting Record");
					xtvEventLocator3 = PIPSuite.addXTVBooking(otherEvent, BookingType.SCHEDULER_RECORD,true);
					
					
					
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] InvalidException : "+e.getMessage());
				} catch (BookingException e) {
					TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
				} catch (ConflictException e) {
					TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
				}	
				
				TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] Waiting for recording ");
				stall(PIPSuite.RECORD_STALL_TIME);
				
			} 	
							
		
			
		}
		
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] Inside unInit()");
				
		try {
			
			if(streamManager != null){
				TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			if(recordHelper != null){
				
				TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] De Register RecordListener ");
				recordHelper.deRegisterRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
				
				TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] De Register RCMListener ");
				recordHelper.deRegisterRCMListener(this);
				
				if(isMainRecordingStarted){
					TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator1,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator1));
				}
				
				if(isRecordingStarted){
					TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator2,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] Delete current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator2));
				}
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		streamManager = null;
		mainService = null;
		pipService = null;
		otherService = null;
		mainEvent = null;
		pipEvent = null;
		otherEvent = null;
		recordHelper = null;
		recordXtvEventListenerImpl = null;
		xtvEventLocator1 = null;
		xtvEventLocator2 = null;
		xtvEventLocator3 = null;
		
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][unInit()] Exit from unInit()");
	}
	
	
	class RecordXtvEventListenerImpl implements RecordListener,XTVEventListener{

		
		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Inside recordNotification() ");
			
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] RecordNotificationType : "+type);
			if (type == RecordNotificationType.RECORD_STARTED){
				
				if(!isMainRecordingStarted  && isMainTuned){
					isMainRecordingStarted = true;
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Getting Service");
					pipService = PIPSuite.getService(PIPSuite.PIP_CHANNEL);
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Getting Event");
					pipEvent = PIPSuite.getEventfromService(pipService);
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Event name : "+pipEvent.getEventName());
					
					if(pipEvent != null){
						
						try {
							
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Starting Record");
							recordHelper.addXTVBooking(pipEvent, BookingType.SCHEDULER_RECORD);
							xtvEventLocator2 = recordHelper.currLoc;
							
							stall(PIPSuite.RECORD_STALL_TIME);
							
						} catch (InvalidParameterException e) {
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] InvalidException : "+e.getMessage());
						} catch (BookingException e) {
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (ConflictException e) {
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
						}	
										
					}
					
				} else if(isMainRecordingStarted && isMainTuned ){
					isRecordingStarted = true;
					
					stall(PIPSuite.STOP_STALL_TIME);
				}
					
				
		    } else if (type == RecordNotificationType.RECORD_STOPED){
		    	TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Recording Stopped");
			}
			
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Exit from recordNotification() ");
		}

		
		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {
			TestLog.info("[RecordXtvEventListenerImpl][xtvEventNotification()] xtvEventNotification Type : "+type);
			
		}
		
	}


	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] Getting Event");
				mainEvent = PIPSuite.getEventfromService(mainService);
				TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] Event name : "+mainEvent.getEventName());
				
				if(mainEvent != null){
					
					try {
						
						TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] Registering Record Listener ");
						recordHelper.registerRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
						
						TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] Starting Record");
						recordHelper.addXTVBooking(mainEvent, BookingType.SCHEDULER_RECORD);
						xtvEventLocator1 = recordHelper.currLoc;
						
						stall(PIPSuite.RECORD_STALL_TIME);
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] InvalidException : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (ConflictException e) {
						TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
					}	
									
				}
				
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][streamStateChanged()] Exit from streamStateChanged()");
	}

	public boolean conflictNotification(int xtvConflictType,int conflictIdentifier, int conflictReason) {
		TestLog
				.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Inside conflictNotification()");
		Locator[] locators = null;
		DVBServiceLocator locator = null;
		EventList eventList = null;
		XTVEventLocator xtvLocator = null;

		TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Xtv Conflict Type : " + xtvConflictType);
		TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Conflict Identifier : " + conflictIdentifier);
		TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Conflict Reason : " + conflictReason);

		try {
			TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Opening session");
			int sessionHandle = ResourceConflictManager.getInstance().openConflictSession(conflictIdentifier);

			TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Getting conflict Event List");
			eventList = ResourceConflictManager.getInstance().getConflictEventList(conflictIdentifier, sessionHandle,QueryType.MONITORING_AFFECTING_SET);
			
			TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Event List Size is : "+eventList.size());
			for(int index = 0; index < eventList.size(); index++){
				
				TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Get XTVLocator ");
				xtvLocator = (XTVEventLocator) eventList.getEventLocatorAt(index);
				
				TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] XTVLocator id  : "+xtvLocator.getXTVEventId());
				
				if(xtvLocator.getXTVEventId() == 10000000){
					
					liveTuners++;
					
				} else {
					TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator1));
					TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator2));
					TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator3));
				}
				
				
			}
			
			if(liveTuners > 0){
				TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Get Locators ");
				locators = ResourceConflictManager.getInstance().getConflictLiveLocators();

				for (int i = 0; i < locators.length; i++) {
					TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Get Locator ");
					locator = (DVBServiceLocator) locators[i];
					TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Locator  : "+ i + " : " + locator.getType());
					TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Locator  : "+ i + " : " +locator.getServiceId());
				}
			}
			
			if(recordingTuners > 0){
				
			}
			
			switch (xtvConflictType) {
			case ConflictType.TUNER_IMMEDIATE:

				if (conflictReason == ConflictReason.RECORD_STARTING ){
					TestLog
					.info("[PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain] [conflictNotification()]" + " Test case is executed in boundry condition Hence change in conflict reason");
					
					setResult(PASS);
					
				} else {

					TestLog
							.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictReason);
					setResult(FAIL);
				}

				break;

			default:
				break;
			}

			/* Release ConflictIdentifier */
			// ResourceConflictManager.getInstance().releaseConflictIdentifier(conflictIdentifier);
			
			TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Closing session");
			 ResourceConflictManager.getInstance().closeConflictSession(conflictIdentifier, sessionHandle);
			
		} catch (ConflictException e) {
			TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] ConflictException : "+ e.getMessageId() + " : " + e.getMessage());
			// setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] InvalidLocatorException : "+ e.getMessageId() + " : " + e.getMessage());
		}

		TestLog
				.info(" [PIP_070_TuneRecordinginMainRecordingRecordingOtherServiceinMain][conflictNotification()] Exit from conflictNotification()");
		return false;
	}
	
}