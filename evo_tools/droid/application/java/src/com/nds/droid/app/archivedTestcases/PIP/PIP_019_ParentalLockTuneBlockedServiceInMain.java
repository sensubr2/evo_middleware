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
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * Tune to Blocked Service in Main and give Parent Lock
 *
 */
public class PIP_019_ParentalLockTuneBlockedServiceInMain extends TestCase implements StreamStateListener,CAStatusListener,PlayerContextStatusListener {

	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private VideoGuardManager videoGuardManager = null;
	private DVBService service = null;
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isFirsttimeMainTuned = false;
	private boolean overrideRestriction = false;
	private boolean isCAPasswordEntered = false;
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Inside init()");
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Get VideoGuardManager");
		videoGuardManager = VideoGuardManager.getInstance();
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Remove Blocked Services");
		PIPSuite.removeBlockedServices();
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Tune in Main");
			service = (DVBService) PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			streamManager.tune(service.getServiceLocator());
						
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Wait for 2 Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Tune to service failed. InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Tune to service failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Register Listener failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] Inside execute()");
		
		try {
			
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			if(isMainTuned){
				TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] Remove all Blocked Services");
			PIPSuite.removeBlockedServices();
			
			if(playerContext != null){
				
				TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] Remove Listener from Player Context");
				playerContext.removeListener(this);
				
				TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] Stop PIP Player Context");
				playerContext.stop();
										
			}
				
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] Remove Listener failed. IllegalArgumetException : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		}	
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][unInit()] Inside unInit()");
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		videoGuardManager = null;
		service = null;
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][unInit()] Exit from unInit()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		
		StreamStateEvent streamStateEvent = null;
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					
					isPIPTuned = true;
					
					try {
						
						TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] Register CAStatus Listener");
						videoGuardManager.registerCAStatusListener(this);
						
						service = (DVBService) PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
						
						if(PIPSuite.blockService(service)){
							TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] Tune to blocked service");
							streamManager.tune(service.getServiceLocator(),true);
							
						}				
						
					} catch (InvalidLocatorException e) {
						TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] StreamException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
					}
					 
					stall(PIPSuite.TUNE_STALL_TIME);
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
				}
				
			} else {
				TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}
			
			break;
			
		default:
			break;
		} 
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] Is PIP Tuned status : "+isPIPTuned);
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	
	public void caStatusChange(CAStatus caStatus, int purchaseStatus,
			EventLocator eventLocator, int notificationType) {

		TestLog
				.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] Inside caStatusChange()");
		
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] Got caStatusChange Callback : " + notificationType);

		boolean passwordVerify = false;
		
		TestLog
				.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] Get CAMessage");
		CAMessage caMsg = caStatus.getCAMessage();

		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] CA Message Number : " + caMsg.getNumber());

		switch (caMsg.getNumber()) {
		case CAMessage.CHANNEL_BLOCKED:
			
			if(!isCAPasswordEntered){
				isCAPasswordEntered = true;
				TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] Got CA Status as Channel Blocked");
				//setResult(PASS);
				try {
					//password = PIPSuite.PASSWORD;

					byte[] password = new byte[4];
					
					password[0] = 0;
					password[1] = 0;
					password[2] = 0;
					password[3] = 0;
					
					passwordVerify = videoGuardManager.verifyPassword(password);

					TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] PasswordVerify = " + passwordVerify);

					if (passwordVerify) {

						overrideRestriction = videoGuardManager.overrideUserRestrictions(UserRestrictions.BLOCKED_SERVICE_MASK);
						
						TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] OverrideRestriction = "+ overrideRestriction);
					} else {
						TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] Invalid Password : Testcase failed");
						setResult(FAIL);
					}

				} catch (Exception e) {

					TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] ERR: General Exception: "+ e.getMessage());
					setResult(FAIL);
				}
				
			}
			
			
			break;
			
		case CAMessage.CLEAR:
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] Got CA Status as Clear , OverRideRestriction : "+overrideRestriction);
			
			if (overrideRestriction) {
				TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] CAMessage as CLEAR");
				setResult(PASS);
				stall(PIPSuite.STALL_CLEAR);
								
				try {
					TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] De Register CAStatusListener");
					videoGuardManager.deRegisterCAStatusListener(this);
				} catch (InvalidParameterException e) {
					TestLog
							.info("[PIP_017_TuneBlockedSevirceInMain][caStatusChange()] InvalidParameterException : "+e.getMessageId());
				}
			} else {
				setResult(FAIL);
			}
			break;
			
		default:
			break;
		}
		
		TestLog
				.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][caStatusChange()] Exit from caStatusChange()");

		
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Inside streamStateChanged()");
	    
		 TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		    
		 if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
				
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				if(!isFirsttimeMainTuned ){
					
					isFirsttimeMainTuned = true;
					
					TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
						
					TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
							
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
								
						playerContext = playerContexts[index];
								
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(this);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] PIP ContextId : "+pipContextId);
								break;
							} else {
									//mainContextId = playerContext.getContextID();
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Main ContextId : "+pipContextId);
							}
						}
							
						TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
							
						TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
							
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Get Player Context Failed");
						}
					}
					
				}
										
					
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
					
				TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
			}
				
		} else {
			TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
			
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Is Main Status : "+isMainTuned);
			
		TestLog.info("[PIP_019_ParentalLockTuneBlockedServiceInMain][streamStateChanged()] Exit from streamStateChanged()");
		
	}

}


