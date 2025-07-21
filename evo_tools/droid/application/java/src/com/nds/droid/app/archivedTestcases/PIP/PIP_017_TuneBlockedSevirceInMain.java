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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;


/**
 * tune to blocked service in main
 *
 */
public class PIP_017_TuneBlockedSevirceInMain extends TestCase implements StreamStateListener,CAStatusListener,PlayerContextStatusListener {

	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private VideoGuardManager videoGuardManager = null;
	private DVBService service = null;
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isFirsttimeMainTuned = false;
	private boolean isGotBlockedMessage = false;
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Inside init()");
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Get VideoGuardManager");
		videoGuardManager = VideoGuardManager.getInstance();
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Remove Blocked Services");
		PIPSuite.removeBlockedServices();
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Tune in Main");
			service = (DVBService) PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			streamManager.tune(service.getServiceLocator());
						
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Wait for 2 Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Tune to service failed. InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Tune to service failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Register Listener failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] Inside execute()");
		
		try {
			
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			if(isMainTuned){
				TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] Remove all Blocked Services");
			PIPSuite.removeBlockedServices();
			
			if(playerContext != null){
				
				TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] Remove Listener from Player Context");
				playerContext.removeListener(this);
				
				TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] Stop PIP Player Context");
				playerContext.stop();
										
			}
				
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] Remove Listener failed. IllegalArgumetException : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		}	
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][unInit()] Inside unInit()");
				
		  
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		videoGuardManager = null;
		service = null;
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][unInit()] Exit from unInit()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		
		StreamStateEvent streamStateEvent = null;
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					
					isPIPTuned = true;
					
					try {
						
						TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] Register CAStatus Listener");
						videoGuardManager.registerCAStatusListener(this);
						
						service = (DVBService) PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
						
						if(PIPSuite.blockService(service)){
							TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] Tune to blocked service");
							streamManager.tune(service.getServiceLocator(),true);
							
						}				
						
					} catch (InvalidLocatorException e) {
						TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] StreamException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
					}
					 
					stall(PIPSuite.TUNE_STALL_TIME);
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
				}
				
			} else {
				TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}
			
			break;
			
		default:
			break;
		} 
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] Is PIP Tuned status : "+isPIPTuned);
		
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	
	public void caStatusChange(CAStatus caStatus, int purchaseStatus,
			EventLocator eventLocator, int notificationType) {
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][caStatusChange()] Inside caStatusChange()");
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][caStatusChange()] Got caStatusChange Callback" + notificationType);

		//TestLog.info("[PIP_017_TuneBlockedSevirceInMain][caStatusChange()] Current Channel Number : "+ service.getServiceChannelNumber());

		CAMessage caMsg = caStatus.getCAMessage();

		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][caStatusChange()] CA Message Number : " + caMsg.getNumber());
		
		if(!isGotBlockedMessage){
			
			if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED) {
				TestLog.info("[PIP_017_TuneBlockedSevirceInMain][caStatusChange()] Got CA Status as Channel Blocked");
				isGotBlockedMessage = true;
				setResult(PASS);
				
				TestLog.info("[PIP_017_TuneBlockedSevirceInMain][caStatusChange()] De Register CAStatusListener");
				try {
					videoGuardManager.deRegisterCAStatusListener(this);
				} catch (InvalidParameterException e) {
					TestLog
							.info("[PIP_017_TuneBlockedSevirceInMain][caStatusChange()] InvalidParameterException : "+e.getMessageId());
				}
				
			} else {
				setResult(FAIL);
			}
			
		}
		stall(PIPSuite.STALL_CLEAR);
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][caStatusChange()] Exit from caStatusChange()");
		
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Inside streamStateChanged()");
	    
		 TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		    
		 if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
				
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				if(!isFirsttimeMainTuned ){
					
					isFirsttimeMainTuned = true;
					
					TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
						
					TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
							
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
								
						playerContext = playerContexts[index];
								
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(this);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] PIP ContextId : "+pipContextId);
								break;
							} else {
									//mainContextId = playerContext.getContextID();
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Main ContextId : "+pipContextId);
							}
						}
							
						TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
							
						TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
							
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Get Player Context Failed");
						}
					}
					
				}
										
					
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
					
				TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
			}
				
		} else {
			TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
			
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Is Main Status : "+isMainTuned);
			
		TestLog.info("[PIP_017_TuneBlockedSevirceInMain][streamStateChanged()] Exit from streamStateChanged()");
		
	}

}