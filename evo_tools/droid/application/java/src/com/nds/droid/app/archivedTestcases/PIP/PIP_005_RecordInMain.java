/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name           			: NDS  EPG Engine DROID
 *  Task/Module Name   				:  
 *  File Name               		: ${file_name} 
 *  Author                  		: Chandrababu K
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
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

/* **********************************************************************************************************
 *  																										*
 * 01.Get instace of StreamManager																			*
 * 02.Register StreamTuneStateListener using registerLister() in StreamManager								*
 * 03.Tune to Locator in MainWindow using tune() in StreamManager											*
 * 04.Wait for 10 Secs																						*
 * 05.Wait for TuneState is INITIATED in StreamTuneStateListener											*
 * 06.Get instance PlaterContextManager  																	*
 * 07.Get playerContexts array using getContexts() in PlaterContextManager									*
 * 08.Get PIPPlayerContext,PIPContextId from playerContexts array					`						*
 * 09.Add PlayerContextListener  to PIPPlayerContext using addListener() in PIPPlayerContext				*
 * 10.Tune to Locator in PIPWindow using select() in PIPPlayerContext										*
 * 11.Wait for 6 Secs																						*
 * 12.Wait for TuneStatusEvent is INITIATED in PlayerContextListener										*
 * 13.Get current event using getCurrentDecoderEvent() in Stream											*
 * 14.Create RecordHelper Object																			*
 * 15.Register XTVEventListener,RecordListener using registerRecordListener() in RecordHelper				*
 * 16.Add current event to record using addXTVBooking() in RecordHelper										*
 * 17.Wait for 2 Secs																						*
 * 18.Wait for RecordNotificationType.RECORD_STARTED in RecordListener										*
 * 19.If record started, cancel recording using cancelXTVEvent() in XTVManager								*
 * 20.De Register StreamTuneStateListener from SteramManager using deRegisterListener() in StreamManager	*
 * 21.Get Recordedevent using getXTVEvent() in XTVManager													*
 * 22.Delete Recordedevent using deleteRecord() in RecordHelper												*
 * 23.De Register XTVEventListener,RecordListener using deRegisterRecordListener() in RecordHelper			*
 * 24.Get PIPPlayerContext  with PIPContextId using getContext() in PlaterContextManager					*
 * 25.Stop playing using stop() in PIPPlayerContext 														*
 * 26.Remove Listener from Player Context																	*
 *																											*
 ************************************************************************************************************/
public class PIP_005_RecordInMain extends TestCase implements StreamStateListener, PlayerContextStatusListener, RecordListener, XTVEventListener{
	
	private StreamManager streamManager = null;
	PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
		
	private Service service = null;
	
	private Event event = null;
	private RecordHelper recordHelper = null;
	private XTVEventLocator xtvEventLocator = null;
	
	private boolean isPIPTuned = false;
	private boolean isRecorded = false;
	private boolean isMainTuned = false;
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_005_RecordInMain][init()] Inside init()");

		TestLog.info("[PIP_005_RecordInMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		TestLog.info("[PIP_005_RecordInMain][init()] Get RecordHelper");
		recordHelper = new RecordHelper();
		
		try {
			TestLog.info("[PIP_005_RecordInMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_005_RecordInMain][init()] Tune in Main");
			service = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			streamManager.tune(service.getServiceLocator());
						
			TestLog.info("[PIP_005_RecordInMain][init()] Wait for 2 Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_005_RecordInMain][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_005_RecordInMain][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_005_RecordInMain][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_005_RecordInMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		
		
		TestLog.info("[PIP_005_RecordInMain][execute()] Inside execute()");

		try {
			
			if(streamManager != null){
				TestLog.info("[PIP_005_RecordInMain][execute()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_005_RecordInMain][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			TestLog.info("[PIP_005_RecordInMain][execute()] De Register RecordListener ");
			recordHelper.deRegisterRecordListener(this, this);
			
			if(recordHelper != null){
				
				if(isRecorded){
					
					if(xtvEventLocator != null){
						
						TestLog.info("[PIP_005_RecordInMain][execute()] Cancel Recording XTVEvent");
						XTVManager.getInstance().cancelXTVEvent(xtvEventLocator,	CancelOption.USER_RECORD_SUSPEND);
						
						TestLog.info("[PIP_005_RecordInMain][execute()] Delet current Recorded event ");
						recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator));
						
					}
					
				}
			}
			
			if(playerContextManager != null && playerContext != null){
				
				TestLog.info("[PIP_005_RecordInMain][execute()] Remove Listener from PlayerContext");
				playerContext.removeListener(this);
				
				TestLog.info("[PIP_005_RecordInMain][execute()] Stop PlayerContext");
				playerContext.stop();				
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_005_RecordInMain][execute()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_005_RecordInMain][execute()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_005_RecordInMain][execute()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_005_RecordInMain][execute()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_005_RecordInMain][execute()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_005_RecordInMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_005_RecordInMain][unInit()] Inside unInit()");
				
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		service = null;
		event = null;
		recordHelper = null;
		xtvEventLocator = null;
		
		TestLog.info("[PIP_005_RecordInMain][unInit()] Exit from unInit()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		StreamStateEvent streamStateEvent = null;
		
		TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					isPIPTuned = true;
					

					
					TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Getting Event");
					event = PIPSuite.getEventfromService(service);
					TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Event name : "+event.getEventName());
					
					if(event != null){
						
						try {
							
							TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Registering Record Listeners ");
							recordHelper.registerRecordListener(this, this);
															
							TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Starting Record");
							recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
							xtvEventLocator = recordHelper.currLoc;
							
							stall(PIPSuite.RECORD_STALL_TIME);
							
						} catch (InvalidParameterException e) {
							TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] InvalidException : "+e.getMessage());
						} catch (BookingException e) {
							TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (ConflictException e) {
							TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
						}	
										
					}
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
				}
				
			} else {
				TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}			
			break;
			
		default:
			break;
		} 
		
		TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Is PIP status : "+isPIPTuned);
		TestLog.info("[PIP_005_RecordInMain][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}


	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.info("[PIP_005_RecordInMain][recordNotification()] RecordNotificationType : "+type);
		if (type == RecordNotificationType.RECORD_STARTED){
			
			isRecorded = true;
			
			TestLog.info("[PIP_005_RecordInMain][recordNotification()] TestCase is Passing");
			setResult(PASS);
			
			/*TestLog.info("[PIP_005_RecordInMain][recordNotification()] Wait for Recording");
			stall(2*60*1000);*/
			
	    } else {
			setResult(FAIL);
		}
	}

	
	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog.info("[PIP_005_RecordInMain][xtvEventNotification()] XTVEventNotification Type : "+type);
		
	}
	
	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Get PlaterContext Manager");
				playerContextManager = PlayerContextManager.getInstance();
				
				TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Create playerContextManager");
				//create MainWindow Context
				try {
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
					
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
						
						playerContext = playerContexts[index];
						
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Add Listener with PIP PlayerContext");
							playerContext.addListener(this);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] PIP ContextId : "+pipContextId);
							break;
						} else {
							//mainContextId = playerContext.getContextID();
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Main ContextId : "+pipContextId);
						}
					}
					
					TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Tune to Locator in PIP Window");
					playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
					
					TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Wait for 2 Secs");
					stall(PIPSuite.TUNE_STALL_TIME);
					
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Get Player Context Failed");
					}
				}
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_005_RecordInMain][streamStateChanged()] Exit from streamStateChanged()");
	}

}
