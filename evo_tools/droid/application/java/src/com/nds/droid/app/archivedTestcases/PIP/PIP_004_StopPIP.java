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
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;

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
 * 13.Get PIPPlayerContext  with PIPContextId using getContext() in PlaterContextManager					*
 * 14.Stop playing using stop() in PIPPlayerContext															*
 * 15.Wait for 5 Secs																						*
 * 16.Wait for StreamStateEvent state is STREAM_STATE_STOPPED in PlayerContextListener						*
 * 17.De Register StreamStateListener from SteramManager using deRegisterListener() in StreamManager		*
 * 18.Get PIPPlayerContext  with PIPContextId using getContext() in PlaterContextManager					*
 * 19.Remove Listener from Player Context																	*
 *																											*
 ************************************************************************************************************/

public class PIP_004_StopPIP extends TestCase implements StreamStateListener, PlayerContextStatusListener{

	private StreamManager streamManager = null;
	PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
		
	private boolean isPIPTuned = false;
	private boolean isPIPStopped = false;
	private boolean isMainTuned = false;
	
	//private int mainContextId = -1;
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_004_StopPIP][init()] Inside init()");
		
		TestLog.info("[PIP_004_StopPIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_004_StopPIP][init()] Register Listener with Stream State Listener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_004_StopPIP][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_004_StopPIP][init()] Waiting for tune");
			stall(PIPSuite.TUNE_STALL_TIME);
					
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_004_StopPIP][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_004_StopPIP][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_004_StopPIP][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_004_StopPIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_004_StopPIP][execute()] Inside execute()");
		
		try {
			
			TestLog.info("[PIP_004_StopPIP][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);

			if(isMainTuned){
				
				TestLog.info("[PIP_004_StopPIP][execute()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
						
			if(playerContext != null){
				
				TestLog.info("[PIP_004_StopPIP][execute()] Remove Listener from Player Context");
				playerContext.removeListener(this);
				
				if(isPIPTuned && !isPIPStopped){
					TestLog.info("[PIP_004_StopPIP][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
			}
			
			
		} catch (StreamException e1) {
			TestLog.info("[PIP_004_StopPIP][execute()] StreamException : "+e1.getMessageId()+" : "+ e1.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_004_StopPIP][execute()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_004_StopPIP][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_004_StopPIP][execute()] Remove Listener failed. IllegalArgumetException : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_004_StopPIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_004_StopPIP][unInit()] Inside unInit()");
		
			
		TestLog.info("[PIP_004_StopPIP][unInit()] Is Main Tuned Status : "+isMainTuned +" Is Pip Tuned Status : "+isPIPTuned +" Is PIP Stopped Status : "+isPIPStopped);
		
		if(isMainTuned && isPIPStopped){
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		
		TestLog.info("[PIP_004_StopPIP][unInit()] Exit from unInit()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		StreamStateEvent streamStateEvent = null;
		
		TestLog.info("[PIP_004_StopPIP][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		TestLog.info("[PIP_004_StopPIP][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		
		switch (playerContextEvent.getType()) {
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_004_StopPIP][receivePlayerContextUpdate()] Event Status : "+streamStateEvent.getState());
			
			if( streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE ){
									
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					
					isPIPTuned = true;	
					
					try {
						TestLog.info("[PIP_004_StopPIP][receivePlayerContextUpdate()] Stopping PIP Stream");
						playerContext.stop();
						stall(PIPSuite.STOP_STALL_TIME);
					} catch (PlayerContextException e) {
						TestLog.info("[PIP_004_StopPIP][receivePlayerContextUpdate()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
							
					}
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					
					if(isPIPTuned){
						isPIPStopped = true;
					} else {
						TestLog.info("[PIP_004_StopPIP][receivePlayerContextUpdate()] Stream state stopped");
						isPIPTuned = false;
					}
				}
				
			} else {
				TestLog.info("[PIP_004_StopPIP][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}
							
			break;
			
		default:
			break;
		} 
		TestLog.info("[PIP_004_StopPIP][receivePlayerContextUpdate()] IS PIP  : "+isPIPTuned);
		TestLog.info("[PIP_004_StopPIP][receivePlayerContextUpdate()] PIP Status : "+isPIPStopped);
		TestLog.info("[PIP_004_StopPIP][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}


	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_004_StopPIP][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_004_StopPIP][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				TestLog.info("[PIP_004_StopPIP][execute()] Get PlaterContext Manager");
				playerContextManager = PlayerContextManager.getInstance();
				
				TestLog.info("[PIP_004_StopPIP][execute()] Create playerContextManager");
				//create MainWindow Context
				try {
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_004_StopPIP][execute()] Get PlayerContexts. Size : "+playerContexts.length);
					
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
						
						playerContext = playerContexts[index];
						
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_004_StopPIP][execute()] Add Listener with PIP PlayerContext");
							playerContext.addListener(this);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_004_StopPIP][execute()] PIP ContextId : "+pipContextId);
							break;
						} else {
							//mainContextId = playerContext.getContextID();
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_004_StopPIP][execute()] Main ContextId : "+pipContextId);
						}
					}
					
					TestLog.info("[PIP_004_StopPIP][execute()] Tune to Locator in PIP Window");
					playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
					
					TestLog.info("[PIP_004_StopPIP][execute()] Wait for 2 Secs");
					stall(PIPSuite.TUNE_STALL_TIME);
					
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_004_StopPIP][execute()] Get Player Context Failed");
					}
				}
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_004_StopPIP][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
			}
			
		} else {
			TestLog.info("[PIP_004_StopPIP][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_004_StopPIP][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_004_StopPIP][streamStateChanged()] Exit from streamStateChanged()");
	}

}

