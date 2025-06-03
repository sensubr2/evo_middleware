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
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* **********************************************************************************************************
 *  																										*
 * 01.Get instace of StreamManager																			*
 * 02.Register StreamTuneStateListener using registerLister() in StreamManager								*
 * 03.Tune to Locator in MainWindow using tune() in StreamManager											*
 * 04.Block Current MainWindow Service using blockService() in PIPSuite										*
 * 05.Wait for 10 Secs																						*
 * 06.Wait for TuneState is INITIATED in StreamTuneStateListener											*
 * 07.Get instance PlaterContextManager  																	*
 * 08.Get playerContexts array using getContexts() in PlaterContextManager									*
 * 09.Get PIPPlayerContext,PIPContextId from playerContexts array					`						*
 * 10.Add PlayerContextListener  to PIPPlayerContext using addListener() in PIPPlayerContext				*
 * 11.Tune to Locator in PIPWindow using select() in PIPPlayerContext										*
 * 12.Wait for 6 Secs																						*																		
 * 13.Wait for TuneStatusEvent is INITIATED in PlayerContextListener										*
 * 14.De Register StreamTuneStateListener from SteramManager using deRegisterListener() in StreamManager	*
 * 15.Get PIPPlayerContext  with PIPContextId using getContext() in PlaterContextManager					*
 * 16.Stop playing using stop() in PIPPlayerContext 														*
 * 17.Remove Listener from Player Context																	*
 *																											*
 ************************************************************************************************************/
public class PIP_001_TuneMainPIP extends TestCase implements StreamStateListener, PlayerContextStatusListener{
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private boolean isMainTuned = false;
	private boolean isPIPTuned = false;
	
	private int pipContextId = -1;

	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_001_TuneMainPIP][init()] Inside init()");

		TestLog.info("[PIP_001_TuneMainPIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_001_TuneMainPIP][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_001_TuneMainPIP][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_001_TuneMainPIP][init()] Wait for Tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_001_TuneMainPIP][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_001_TuneMainPIP][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_001_TuneMainPIP][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_001_TuneMainPIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_001_TuneMainPIP][execute()] Inside execute()");
		
		try {
			
			TestLog.info("[PIP_001_TuneMainPIP][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);

			if(isMainTuned){
				
				TestLog.info("[PIP_001_TuneMainPIP][execute()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
						
			if(playerContext != null){
				if(isPIPTuned){
					
					TestLog.info("[PIP_001_TuneMainPIP][execute()] Remove Listener from Player Context");
					playerContext.removeListener(this);
					
					TestLog.info("[PIP_001_TuneMainPIP][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
				
			}
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_001_TuneMainPIP][execute()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_001_TuneMainPIP][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_001_TuneMainPIP][execute()] Remove Listener failed. IllegalArgumetException : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		}	
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		if(isMainTuned && isPIPTuned){
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
		TestLog.info("[PIP_001_TuneMainPIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_001_TuneMainPIP][unInit()] Inside unInit()");
		
						
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		
		TestLog.info("[PIP_001_TuneMainPIP][unInit()] Exit from unInit()");
	}
	
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_001_TuneMainPIP][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_001_TuneMainPIP][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		if(playerContextEvent.getType() == PlayerContextEventType.EVENT_TYPE_STREAM_STATE){
			TestLog.info("[PIP_001_TuneMainPIP][receivePlayerContextUpdate()] Got TuneStatusEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_001_TuneMainPIP][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					isPIPTuned = true;				
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					isPIPTuned = false;
				}
				
			} else {
				isPIPTuned = false;
			}
			
		}
		TestLog.info("[PIP_001_TuneMainPIP][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	public void streamStateChanged(int streamType, int newState) {
	
		 TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Inside streamStateChanged()");
		    
		 TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		    
		 if(streamType == StreamType.LIVE ) {
			 
			 if (newState == StreamStateListener.STREAM_STARTED) {
					isMainTuned = true;

					TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
						/*//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(this);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] PIP ContextId : "+pipContextId);
								break;
							} else {
								//mainContextId = playerContext.getContextID();
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Main ContextId : "+pipContextId);
							}
						}*/
						
						TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
						
						TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Get Player Context Failed");
						}
					}
					
				} else if (newState == StreamStateListener.STREAM_STOPPED){
					isMainTuned = false;
				}
			 
		 } else {
			 isMainTuned = false;
		 }
			
		 TestLog.info("[PIP_001_TuneMainPIP][streamStateChanged()] Exit from streamStateChanged()");
		
	}

}
