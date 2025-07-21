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
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.QueryType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

public class PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain  extends TestCase implements StreamStateListener,ConflictListener{
	
	private StreamManager streamManager = null;
	
	private Service mainService = null;
	private Service service = null;
	private Service otherService = null;
	
	private Event mainEvent = null;
	private Event event = null;
	
	private RecordHelper recordHelper = null;
	private RecordXtvEventListenerImpl recordXtvEventListenerImpl = new RecordXtvEventListenerImpl();
	private XTVEventLocator xtvEventLocator1 = null;
	private XTVEventLocator xtvEventLocator2 = null;
	
	private boolean isMainTuned = false;
	private boolean isMainRecordingStarted = false;
	private boolean isRecordingStarted = false;
	
	private int liveTuners  = 0;
	private int recordingTuners = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] Inside init()");

		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] Get RecordHelper");
		recordHelper = new RecordHelper();

		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] Delete all recorded events");
		PIPSuite.deleteAllRecordedEvents();
		
		try {
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] Registering Record Listener ");
			recordHelper.registerRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
			
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] Tune in Main");
			mainService = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			streamManager.tune(mainService.getServiceLocator());
						
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		
		
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][execute()] Inside execute()");
		if(isRecordingStarted){
			
			try {
				
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][execute()] Register RCMListener ");
				recordHelper.registerRCMListener(this);
				
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][execute()] Getting Service");
				otherService = PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
				
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][execute()] Tune in main");
				streamManager.tune(otherService.getServiceLocator());
				
			}  catch (InvalidLocatorException e) {
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][execute()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
			}  catch (StreamException e) {
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][execute()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
			}  catch (InvalidParameterException e) {
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][execute()] InvalidException : "+e.getMessage());
			}	
			
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][execute()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
		
		}
		
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][unInit()] Inside unInit()");
				
				
		try {
			
			if(streamManager != null){
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][unInit()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			if(recordHelper != null){
				
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][unInit()] De Register RecordListener ");
				recordHelper.deRegisterRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
				
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][unInit()] De Register RCMListener ");
				recordHelper.deRegisterRCMListener(this);
				
				if(isMainRecordingStarted){
					TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator1,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator1));
				}
				
				if(isRecordingStarted){
					TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator2,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator2));
				}
				
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][unInit()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][unInit()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][unInit()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][unInit()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		streamManager = null;
		mainService = null;
		service = null;
		otherService = null;
		mainEvent = null;
		event = null;
		recordHelper = null;
		recordXtvEventListenerImpl = null;
		xtvEventLocator1 = null;
		xtvEventLocator2 = null;
		
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][unInit()] Exit from unInit()");
	}
	
	
	class RecordXtvEventListenerImpl implements RecordListener,XTVEventListener{

		
		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Inside recordNotification() ");
			
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] RecordNotificationType : "+type);
			if (type == RecordNotificationType.RECORD_STARTED){
				
				if(!isMainRecordingStarted  && isMainTuned){
					isMainRecordingStarted = true;
					
					TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][recordNotification()] Getting Service");
					service = PIPSuite.getService(PIPSuite.PIP_CHANNEL);
					
					TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][recordNotification()] Getting Event");
					event = PIPSuite.getEventfromService(service);
					TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][recordNotification()] Event name : "+event.getEventName());
					
					if(event != null){
						
						try {
							
							TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][recordNotification()] Starting Record");
							recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
							xtvEventLocator2 = recordHelper.currLoc;
							
							stall(PIPSuite.RECORD_STALL_TIME);
							
						} catch (InvalidParameterException e) {
							TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][recordNotification()] InvalidException : "+e.getMessage());
						} catch (BookingException e) {
							TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][recordNotification()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (ConflictException e) {
							TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][recordNotification()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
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
			if(type == XTVEventNotificationType.BOOKED && !isMainRecordingStarted){
				TestLog
						.info("[RecordXtvEventListenerImpl][xtvEventNotification()] Wait for Recording notification");
				stall(10*1000);
			}
			
		}
		
	}


	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] Getting Event");
				mainEvent = PIPSuite.getEventfromService(mainService);
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] Event name : "+mainEvent.getEventName());
				
				if(mainEvent != null){
					
					try {
						
						TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] Starting Record");
						recordHelper.addXTVBooking(mainEvent, BookingType.SCHEDULER_RECORD);
						xtvEventLocator1 = recordHelper.currLoc;
						
						stall(PIPSuite.RECORD_STALL_TIME);
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] InvalidException : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (ConflictException e) {
						TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
					}	
									
				}
				
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][streamStateChanged()] Exit from streamStateChanged()");
	}

	public boolean conflictNotification(int xtvConflictType, int conflictIdentifier, int conflictReason) {
		TestLog.debug(" [TuneinMainTuneRecordinginPIPTuneOtherServiceinPIP][conflictNotification()] Inside conflictNotification()");
		Locator[] locators = null;
		DVBServiceLocator locator = null;
		EventList eventList = null;
		XTVEventLocator xtvLocator = null;

		TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Xtv Conflict Type : " + xtvConflictType);
		TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Conflict Identifier : " + conflictIdentifier);
		TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Conflict Reason : " + conflictReason);

		try {
			TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Opening session");
			int sessionHandle = ResourceConflictManager.getInstance().openConflictSession(conflictIdentifier);

			TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Getting conflict Event List");
			eventList = ResourceConflictManager.getInstance().getConflictEventList(conflictIdentifier, sessionHandle,QueryType.MONITORING_AFFECTING_SET);
			
			TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Event List Size is : "+eventList.size());
			for(int index = 0; index < eventList.size(); index++){
				
				TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Get XTVLocator ");
				xtvLocator = (XTVEventLocator) eventList.getEventLocatorAt(index);
				
				TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] XTVLocator id  : "+xtvLocator.getXTVEventId());
				
				if(xtvLocator.getXTVEventId() == 10000000){
					
					liveTuners++;
					
				} else {
					TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator1));
					TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator2));
				}
				
				
			}
			
			if(liveTuners > 0){
				TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Get Locators ");
				locators = ResourceConflictManager.getInstance().getConflictLiveLocators();

				TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Live Locators Size : "+locators);
				
				for (int i = 0; i < locators.length; i++) {
					TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Get Locator ");
					locator = (DVBServiceLocator) locators[i];

					TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Locator  : "+ i + " : " + locator.getType());
					TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Locator  : "+ i + " : " +locator.getServiceId());
				}
			}
			
			if(recordingTuners > 0){
				
			}
			
			switch (xtvConflictType) {
			case ConflictType.TUNER_IMMEDIATE:

				if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
					TestLog
							.info("[PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain] [conflictNotification()]"
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					setResult(PASS);
				} else {

					TestLog
							.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictReason);
					setResult(FAIL);
				}

				break;

			default:
				break;
			}

			/* Release ConflictIdentifier */
			// ResourceConflictManager.getInstance().releaseConflictIdentifier(conflictIdentifier);
			
			TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Closing session");
			 ResourceConflictManager.getInstance().closeConflictSession(conflictIdentifier, sessionHandle);
			
		} catch (ConflictException e) {
			TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] ConflictException : "+ e.getMessageId() + " : " + e.getMessage());
			// setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] InvalidLocatorException : "+ e.getMessageId() + " : " + e.getMessage());
		}

		TestLog
				.info(" [PIP_060_TuneRecordinginMainRecordingTuneOtherServiceinMain][conflictNotification()] Exit from conflictNotification()");
		return false;
	}
	
}