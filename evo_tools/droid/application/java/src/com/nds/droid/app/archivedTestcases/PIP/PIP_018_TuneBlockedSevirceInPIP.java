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
import com.nds.epg.playercontext.BlockedChannelStatusEvent;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.videoguard.CAMessage;

/**
 * tune to blocked service in main
 *
 */
public class PIP_018_TuneBlockedSevirceInPIP extends TestCase implements StreamStateListener,PlayerContextStatusListener {
	
	private StreamManager streamManager = null;
	PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private DVBService service = null;
	
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isPIPFirstTimeTuned = false;
	private boolean isServiceBlocked = false;
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][init()] Inside init()");
		
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][init()] Remove Blocked Services");
		PIPSuite.removeBlockedServices();
		
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][init()] Wait for 2 Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][init()] Tune to service failed. InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][init()] Tune to service failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][init()] Register Listener failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][execute()] Inside execute()");
		
		try {
			
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);

			if(isMainTuned){
				
				TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][execute()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
						
			if(playerContext != null){
				
				TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][execute()] Remove Listener from Player Context");
				playerContext.removeListener(this);
				
				if(isPIPTuned){
					TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
			}
			
			
		} catch (StreamException e1) {
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][execute()] StreamException : "+e1.getMessageId()+" : "+ e1.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][execute()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][execute()] Remove Listener failed. IllegalArgumetException : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][unInit()] Inside unInit()");
				
		
		  
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		service = null;
		
		  
		
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][unInit()] Exit from unInit()");
	}
	
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		StreamStateEvent streamStateEvent = null;
		
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		
		switch (playerContextEvent.getType()) {
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					
					if(!isPIPFirstTimeTuned){
						isPIPTuned = true;
						try {
							TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Stop PIP Player Context");
							playerContext.stop();
							stall(PIPSuite.STOP_STALL_TIME);
						} catch (PlayerContextException e) {
							
						}
						
						isPIPFirstTimeTuned = true;
					} else {
						isPIPTuned = true;
					}
					
					
				}else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED){
					isPIPTuned = false;
					
					if(isMainTuned){
						service = (DVBService) PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
						
						if(PIPSuite.blockService(service)){
							try {
								TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Tune to Locator in PIP Window");
								playerContext.select(service.getServiceLocator());
								
								TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Wait for tune in PIP");
								stall(PIPSuite.TUNE_STALL_TIME);
								
							} catch (PlayerContextException e) {
								if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
									TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Operation failed");
								}
							}
						}
					}
				}
				
			} else {
				isPIPTuned = false;
			}
							
			break;
			
		case PlayerContextEventType.EVENT_TYPE_BLOCKED_CHANNEL_STATUS:
			
			BlockedChannelStatusEvent blockedChannelStatusEvent = (BlockedChannelStatusEvent) playerContextEvent;
			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] BlockedChannelStatusEvent Type : "+blockedChannelStatusEvent.getType());

			CAMessage caMsg = blockedChannelStatusEvent.getCAMessage();

			TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] CA Message Number : " + caMsg.getNumber());

			if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED) {
				TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Got CA Status as Channel Blocked");
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
			
			break;
		default:
			break;
		} 
		
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Is Blocked Status : "+isServiceBlocked);
		
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}
	

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Inside streamStateChanged()");
	    
		 TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		    
		 	if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(newState == StreamState.STREAM_STATE_STARTED){
					isMainTuned = true;
					TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(this);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] PIP ContextId : "+pipContextId);
								break;
							} else {
								//mainContextId = playerContext.getContextID();
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Main ContextId : "+pipContextId);
							}
						}
						
						TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
						
						TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Get Player Context Failed");
						}
					}
										
					
				} else if(newState == StreamState.STREAM_STATE_STOPPED){
					
					TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Stream state stopped");
					isMainTuned = false;
				}
				
			} else {
				TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
				isMainTuned = false;
			}
			
		 TestLog.info("[PIP_018_TuneBlockedSevirceInPIP][streamStateChanged()] Exit from streamStateChanged()");
		
	}

}
