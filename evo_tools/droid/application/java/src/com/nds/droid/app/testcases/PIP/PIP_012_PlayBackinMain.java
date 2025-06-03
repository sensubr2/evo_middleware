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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/**
 * 
 * PalyBack Recorded event in main window
 *
 */
public class PIP_012_PlayBackinMain extends TestCase implements StreamStateListener,PlayerContextStatusListener {
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
			
	private XTVEventFilter xtvEventFilter = null;
	private XTVEventList xtvEventList = null;
	private XTVEvent xtvEvent = null;
	
	private boolean isPIPTuned = false;
	private boolean isPlayBackStarted = false;
	
	private int mainContextId = -1;
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_012_PlayBackinMain][init()] Inside init()");
		streamManager = StreamManager.getInstance();

		TestLog.info("[PIP_012_PlayBackinMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		try {
			TestLog.info("[PIP_012_PlayBackinMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_012_PlayBackinMain][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_012_PlayBackinMain][init()] Wait for Tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_012_PlayBackinMain][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_012_PlayBackinMain][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_012_PlayBackinMain][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_012_PlayBackinMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_012_PlayBackinMain][execute()] Inside execute()");
		
		try{
			
			TestLog.info("[PIP_012_PlayBackinMain][execute()] De Register StreamStateListener ");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this); 
		
			
			if(isPlayBackStarted){
				TestLog.info("[PIP_012_PlayBackinMain][execute()] Stop main stream");
				streamManager.getStream().stop();
				
			}
			
			if(playerContext != null){
				
				TestLog.info("[PIP_012_PlayBackinMain][execute()] Remove Listener from Player Context");
				playerContext.removeListener(this);
				
				if(isPIPTuned){
					TestLog.info("[PIP_012_PlayBackinMain][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
				
			}
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_012_PlayBackinMain][execute()] InvalidParameterException:  "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_012_PlayBackinMain][execute()] StreamException:  "+e.getMessageId()+" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_012_PlayBackinMain][execute()] PlayerContextException:  "+e.getMessageId()+" : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_012_PlayBackinMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_012_PlayBackinMain][unInit()] Inside unInit()");
		
		
		
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		xtvEventFilter = null;
		xtvEventList = null;
		xtvEvent = null;
		
		
		  
		
		TestLog.info("[PIP_012_PlayBackinMain][unInit()] Exit from unInit()");
	}

	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if((streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED) && (streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE)){
				isPIPTuned = true;
				
				try {
					
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Creating XtvEventFilter");
					xtvEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
					
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Set filter with record type");
					xtvEventFilter.setXTVFilterType(XTVFilterType.RECORD);
					
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get xtvEventList");
					xtvEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(xtvEventFilter,XTVSortType.EVENT_START_TIME);
				
					
					TestLog.debug("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] xtvEventList size : " + xtvEventList.size());
					
					if (xtvEventList.size() > 0) {
						
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get xtvEvent");
						xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
						
						TestLog
								.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Name : "+xtvEvent.getName());
						TestLog
								.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Duration : "+xtvEvent.getEventDuration());
						
						// playback started
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Start playback");
						streamManager.playback((XTVEventLocator) xtvEvent.getEventLocator(), 0);
						
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Wait for playback");
						stall(PIPSuite.PLAYBACK_STALL_TIME);	
						
					}
					
				} catch (InvalidParameterException e) {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] InvalidParameterException:  "+e.getMessageId()+" : "+e.getMessage());
				} catch (BookingException e) {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] BookingException:  "+e.getMessageId()+" : "+e.getMessage());
				} catch (StreamException e) {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] StreamException:  "+e.getMessageId()+" : "+e.getMessage());
				} catch (Exception e) {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exception:  "+e.getMessage());
				}
				
			} else {
				isPIPTuned = false;
			}
			
			break;
			
		default:
			break;
		} 
		TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState );
		
		if(streamType == StreamType.LIVE){
			if(newState == StreamStateListener.STREAM_STARTED){
				//isTuned = true;
				playerContextManager = PlayerContextManager.getInstance();
				TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] Create playerContextManager");
				
				//create MainWindow Context
				try {
					TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] Create MainWindow Context");
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] Get Player Context Failed");
					}
				}
				
				//create PIP context
				for(int index = 0; index < playerContexts.length; index++){
					
					playerContext = playerContexts[index];
					
					if(!playerContext.isPrimary()){
						playerContext.addListener(this);
						pipContextId = playerContext.getContextID();
						TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] PIP ContextId : "+pipContextId);
						//break;
					} else if(playerContext.isPrimary()){
						mainContextId = playerContext.getContextID();
						TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] Main ContextId : "+mainContextId);
						//break;
					}
				}

				try {
					TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] Tune to Locator in PIP Window");
					playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
						TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] Operation failed");
					}
				}
							
				TestLog.info("[PIP_012_PlayBackinMain][streamStateChanged()] Waiting for tune in PIP");
				stall(PIPSuite.TUNE_STALL_TIME);
			} else {
				setResult(FAIL);
			}
			
		} else if(streamType == StreamType.PLAYBACK){
			if(newState == StreamStateListener.STREAM_STARTED){
				setResult(PASS);
				isPlayBackStarted = true;
				stall(0);
			} else {
				setResult(FAIL);
			}
		} else {
			setResult(FAIL);
		}
		
		TestLog
				.info("[PIP_012_PlayBackinMain][streamStateChanged()] Exit from streamStateChanged()");
		
	}

}