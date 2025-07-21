package com.nds.droid.app.testcases.MrdvrPlayBackStreamState;
/*****************************************************************************

 *  Copyright (c) 2009  : NDS Ltd.

 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            : MHC_DROID        
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrPlayBack   	  
	Author  				: AJITH JOSEPH              
 *   
 *****************************************************************************
 */
import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* Live To MrdvrPlayBack To Live */
public class MrdvrPlayBackTestCase7 extends TestCase{


	private StreamManager streamManager;
	
	private ServiceSelector serviceSelector;
	private ServiceList serviceList;
	private Service service;
	private ServiceLocator serviceLocator;
	private Listener listener;
	private boolean playBackStreamStarted;
	
	private boolean firstTuneSucess;
	private boolean secondTuneIsSucess;

	private boolean status;


	public boolean init(String sequenceId, TestCaseParam param) {
		
		TestLog.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : init() : start");
		
		streamManager = StreamManager.getInstance();

		serviceSelector = new ServiceSelector();

		listener = new Listener();
		
		int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;
		
		try {
			serviceList = serviceSelector.createServiceList(serviceFilter);
			TestLog
					.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : init() : service list size "
							+ serviceList.size());
			if (serviceList.size() > 0) {
				service = (Service) serviceList.elementAt(0);

				serviceLocator = service.getServiceLocator();

				streamManager = StreamManager.getInstance();
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, listener);

				TestLog.info(" registered STREAM_STATE_LISTENER ");

				streamManager.tune(serviceLocator, true);
				stall(20 * 1000);
				status = true;
				TestLog.info(" tune to service ");
			} else {
				TestLog.info("no service are aviable ");
			}

		} catch (FeatureNotSupportedException e) {
			TestLog.info("FeatureNotSupportedException while tuning to service "+e.getExceptionId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException while tuning to service ");
			e.printStackTrace();
		} catch (InvalidServiceFilterException e) {
			TestLog.info("InvalidServiceFilterException while tuning to service "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.info("InvalidLocatorException while tuning to service "+e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("StreamException while tuning to service "+e.getMessageId());
			e.printStackTrace();
		}

	
		TestLog.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : init() : end");		
		return status;
	}

	public void execute() {

		TestLog
				.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : execute() : start");

		TestLog
				.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : execute() :  playback streamStarted "
						+ playBackStreamStarted
						+ "firstTuneSucess "
						+ firstTuneSucess
						+ "secondTuneIsSucess "
						+ secondTuneIsSucess);
		if (secondTuneIsSucess) {
			TestLog
					.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : execute() : test case pass");
			setResult(PASS);
		} else {
			TestLog
					.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : execute() : test case fail");
			setResult(FAIL);
		}

		try {
			streamManager.getStream().stop();
			stall(5*1000);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listener);
		} catch (InvalidParameterException e) {
			TestLog
				.info("InvalidParameterException while de-registering listener");
		} catch (StreamException e) {
			TestLog.
				info("StreamException : while stopping playback STREAM_STARTED callBack : ");
		} 
		TestLog.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : execute() : end");
	}
	
	public void unInit() {
		TestLog
				.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : unInit() : start");

		try {
			streamManager.getStream().stop();
			stall(5*1000);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listener);
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException : unInit() : while de regisrting listener ");
			e.printStackTrace();
		}catch (StreamException e) {
				TestLog.info("StreamException : while stopping playback STREAM_STARTED callBack : ");
		} 

	
		 streamManager=null;
		 
		 serviceList=null;
		 
		 serviceLocator=null;
		 
		 
		
		TestLog.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : unInit() : end");


	
	}

	public class Listener implements StreamStateListener {

	public void streamStateChanged(int streamType, int newState) {
			TestLog.info("Inside TestCase1 Listener");

			if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE) && firstTuneSucess==false) {

				TestLog
						.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : block :streamStateChanged() started");

				firstTuneSucess=true;
				if (MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator != null) {
					try {
						streamManager.playback(
								MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator, 0);
						TestLog.info("Play back started ");

						stall(15 * 1000);

					} catch (InvalidParameterException e) {
						TestLog
								.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack InvalidParameterException while play back ");
						e.printStackTrace();
					} catch (StreamException e) {
						TestLog
								.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack StreamException while play back "
										+ e.getMessageId());
						e.printStackTrace();
					}
				} else {
					TestLog
							.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : block :streamStateChanged() no result from GSA");

				}
			}else if ((newState == StreamStateListener.STREAM_STARTED)
						&& !playBackStreamStarted && StreamType.PLAYBACK == streamType) {

					playBackStreamStarted = true;
					
					
					if(serviceList.size()>1)
					{
						TestLog.info("STREAM_STARTED callBack :play back started  ");	
						service = (Service) serviceList.elementAt(1);

						serviceLocator = service.getServiceLocator();

						streamManager = StreamManager.getInstance();
						try {
							

							streamManager.tune(serviceLocator, true);
							stall(10 * 1000);
							status = true;
							TestLog.info(" tune to service  second service");

						} catch (FeatureNotSupportedException e) {
							TestLog.info("FeatureNotSupportedException while tuning to 2 service "+e.getExceptionId());
							e.printStackTrace();
						} catch (InvalidLocatorException e) {
							TestLog.info("InvalidLocatorException while tuning to 2 service "+e.getMessageId());
							e.printStackTrace();
						} catch (StreamException e) {
							TestLog.info("StreamException while tuning to 2 service "+e.getMessageId());
							e.printStackTrace();
						}

											}
				

			}
			if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)
					&& firstTuneSucess == true) {

				secondTuneIsSucess = true;

				TestLog
						.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : block :streamStateChanged() secondTuneIsSucess "
								+ secondTuneIsSucess);

			}		
			
				TestLog
						.info("Mrdvr_000_PlayBackLiveToMrdvrPlayBack : block :streamStateChanged() end");

			}
		
	}
}
