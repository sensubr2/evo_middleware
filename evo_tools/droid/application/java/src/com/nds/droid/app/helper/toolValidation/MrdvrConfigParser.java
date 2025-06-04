package com.nds.droid.app.helper.toolValidation;

import java.io.DataInputStream;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStreamReader;
import java.util.Enumeration;
import java.util.Hashtable;
import java.util.StringTokenizer;
import java.util.Vector;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.FileNotAcquiredException;
import com.nds.droid.framework.util.TestLog;

public class MrdvrConfigParser implements FileListener {
	
	private final int FILE_TYPE_INVALID = 0;
	private final int FILE_TYPE_MRDVR_CONFIG  = 1;
	private final int FILE_TYPE_CLIENT_CONFIG = 2;
	
	BoxInfo boxInfo = null;
    EventInfo eventInfo = null;
    
	
    boolean isReadingEventInfoStarted = false;
    boolean isReadingBoxInfoStarted = false;
    
	String boxName = null;
	private Hashtable boxInfoList = null; 
	private Hashtable eventInfoList = null;
	CoreFile configFile = null;
	private Vector serverList = null;
	private int serverListIndex = 0 ;
	private int filetype = FILE_TYPE_INVALID;
	private boolean isReadingFromServerConfig = false;
	
	private boolean isResutsReady = false;
		
	public MrdvrConfigParser(String configFilePath){
				
		/*try {
			configFile = new CoreFile(configFilePath, this,FileListener.FILE_ACQUIRED|FileListener.FILE_NOT_ACQUIRED);
			configFile.open();
		} catch (IOException e) {
			TestLog.info("[MrdvrConfigParser][MrdvrConfigParser()] IOException:  "+e.getMessage());
		}*/
		
	}
	
	public MrdvrConfigParser(){
						
	}
	
	public void readFile(String path){
		
		if(path != null){
			TestLog.info("[MrdvrConfigParser][readFile()]  File is opening : "+path);
			try {
				configFile = new CoreFile(path, this,FileListener.FILE_ACQUIRED|FileListener.FILE_NOT_ACQUIRED);
				configFile.open();
				filetype = FILE_TYPE_MRDVR_CONFIG;
			} catch (IOException e) {
				TestLog.info("[MrdvrConfigParser][MrdvrConfigParser()] IOException:  "+e.getMessage());
			}
			
		}
				
	}


	public void fileStateChanged(CoreFile theFile, int theState) {

		TestLog.info("[MrdvrConfigParser][fileStateChanged()] Inside fileStateChanged()");
		
		configFile = theFile;
		
		//TestLog.info("[MrdvrConfigParser][fileStateChanged()] File type : "+filetype);
		
		TestLog.info("[MrdvrConfigParser][fileStateChanged()] State : "+theState);
		
		try{
			
			if (theState == FileListener.FILE_ACQUIRED) {
								
				switch (filetype) {
				
				case FILE_TYPE_MRDVR_CONFIG:
					
					boxInfoList = new Hashtable();
					serverList = new Vector();
					
					readDataFromFile(theFile.getFileInputStream(),FILE_TYPE_MRDVR_CONFIG);
								   
					 if(serverListIndex < serverList.size()){
						 if(configFile != null){
							
							configFile.close();
							 
						 }
						
						 String path = (String)serverList.elementAt(serverListIndex);
			    	
						 if(path != null){
							 boxName = getBoxNameFromFile(path);
							 
							 TestLog.info("[MrdvrConfigParser][fileStateChanged()]  File is opening : "+path);
							 configFile = new CoreFile(path, this,FileListener.FILE_ACQUIRED|FileListener.FILE_NOT_ACQUIRED);
							 configFile.open();
							 filetype = FILE_TYPE_CLIENT_CONFIG;
							 serverListIndex++;	 
							 
						 }
					 } else {
						 serverList = null;
						 if(configFile != null){
							 
							 configFile.close();
							 
						 }
					 }
					
					break;

				case FILE_TYPE_CLIENT_CONFIG:
					
					TestLog.info("[MrdvrConfigParser][fileStateChanged()] Reading from Client");
					readDataFromFile(theFile.getFileInputStream(),FILE_TYPE_CLIENT_CONFIG);
					
					//TestLog.info("[MrdvrConfigParser][readDataFromFile()] ser Index : "+serverListIndex+" isReadingFromServerConfig : " +isReadingFromServerConfig+ "Size : "+serverList.size());
					
					if(isReadingFromServerConfig && (serverListIndex < serverList.size())){
						 if(configFile != null){
							 configFile.close();
						 }
						 
						 String path = (String)serverList.elementAt(serverListIndex);
			    	
						 if(path != null){
							 boxName = getBoxNameFromFile(path);
							 TestLog.info("[MrdvrConfigParser][fileStateChanged()]  File is opening : "+path);
							 configFile = new CoreFile(path, this,FileListener.FILE_ACQUIRED|FileListener.FILE_NOT_ACQUIRED);
							 configFile.open();
							 filetype = FILE_TYPE_CLIENT_CONFIG;
							 serverListIndex++;
						 }
					 } else {
						 isResutsReady = true;
					 }
					
					break;
					
				default:
					break;
				}	
				
			}
			
		} catch (IOException e) {
			TestLog.info("[MrdvrConfigParser][fileStateChanged()] IOException : "+e.getMessage());
		} catch (FileNotAcquiredException e) {
			TestLog.info("[MrdvrConfigParser][fileStateChanged()] FileNotAcquiredException : "+e.getMessage());
		}
		
		
				
	}
	
	
	public boolean isResultsReady(){
		return isResutsReady;
	}
	
	public  Hashtable getBoxInfoList(){
		//TestLog.info("[MrdvrConfigParser][getBoxInfoList()] Size :"+boxInfoList.size());
		return boxInfoList;
	}
	
	private void readDataFromFile(FileInputStream  fileInputStream, int fileType ){
		
		HashKeyGenerator hashKeyGenerator = new HashKeyGenerator();
		
		if((fileInputStream != null) && (fileType != FILE_TYPE_INVALID)){
			EventProperties eventProperties = new EventProperties();
			try {
				
			    String info;
			    boolean isReadingMRDVRConfig = false;
			    DataInputStream in = new DataInputStream(fileInputStream);
			    FileReading fr = new FileReading(new InputStreamReader(in));
			    
			    
			    
			    while ((info = fr.readLine()) != null) {
			    	    
			    	//TestLog.info(info);
				    			    	
			    	switch (fileType) {
					
					case FILE_TYPE_MRDVR_CONFIG:
						isReadingMRDVRConfig = true;
						
						if(eventProperties.contains(info, "CFG")){
							serverList.addElement(info);
						}
						
						break;
						
					case FILE_TYPE_CLIENT_CONFIG:
						
						isReadingFromServerConfig = true;
						TestLog.info("[MrdvrConfigParser][readDataFromFile()] Client File Content : "+info);
						
						if(eventProperties.contains(info,"->Box Entries Start")){
							TestLog.info("[MrdvrConfigParser][readDataFromFile()] Box Entries Start : "+info);
					    	boxInfo = new BoxInfo();
					    	boxInfo.setBoxName(boxName);
					    	eventInfoList = new Hashtable();
					    	isReadingBoxInfoStarted = true;
					    	continue;
					    	
					    } else if(eventProperties.contains(info,"Box Entries Ended<-") && boxInfo != null){
					    	
					    	TestLog.info("[MrdvrConfigParser][readDataFromFile()] Box Entries Ended : "+info);
				    		boxInfo = fillBoxInfo(boxInfo, null, eventInfoList);
				    		TestLog.info("[MrdvrConfigParser][readDataFromFile()] EventInfoList size : "+eventInfoList.size());
					    	boxInfoList.put(boxInfo.getBoxName(), boxInfo);
					    	isReadingBoxInfoStarted = false;
					    	continue;
					    	
					    	/*if(boxInfo.getTotalEntriesCount() == eventInfoList.size()){
					    		TestLog.info("[MrdvrConfigParser][readDataFromFile()] Box Entries Ended : "+info);
					    		boxInfo = fillBoxInfo(boxInfo, null, eventInfoList);
					    		//TestLog.info("[MrdvrConfigParser][readDataFromFile()] EventInfoList size : "+eventInfoList.size());
						    	boxInfoList.put(boxInfo.getBoxName(), boxInfo);
						    	isReadingBoxInfoStarted = false;
						    	continue;
					    	} else {
					    		//TestLog.info("[MrdvrConfigParser][readDataFromFile()] Event Info count is not matching");
					    		boxInfoList = null;
						    	eventInfoList = null;
						    	configFile.close();
					    		break;
					    	}*/
					    	
					    	
					    	
					    } else if(info.equals("->Event Info Start")){
					    	
					    	TestLog.info("[MrdvrConfigParser][readDataFromFile()] Event Info Start : "+info);
					    	eventInfo = new EventInfo();
					    	isReadingEventInfoStarted = true;
					    	continue;
					    	
					    } else if(info.equals("Event Info Ended<-") && eventInfo != null){
					    	TestLog.info("[MrdvrConfigParser][readDataFromFile()] Event Info Ended : "+info);
					    	long hashKey = hashKeyGenerator.getHashKey(eventInfo.getEventName(),eventInfo.getStartTime());
					    	eventInfoList.put(new Long(hashKey), eventInfo);
					    	isReadingEventInfoStarted = false;
					    	continue;
					    } else if((isReadingBoxInfoStarted && (info.equals("->Box Entries Start"))) || (!isReadingBoxInfoStarted && info.equals("Box Entries Ended<-")) || (isReadingEventInfoStarted && (info.equals("->Event Info Start")))|| (!isReadingEventInfoStarted && (info.equals("Event Info Ended<-"))) ){
					    	TestLog.info("[MrdvrConfigParser][readDataFromFile()] Invalid Entries in config file.");
					    	boxInfoList = null;
					    	eventInfoList = null;
					    	//configFile.close();
					    	break;
					    	
					    } else {
					    	//TestLog.info(info);
					    }
					    
				    	
				    	if(isReadingBoxInfoStarted && boxInfo != null){
				    		BoxInfo tempBoxInfo = fillBoxInfo(boxInfo, info, null);
				    		
				    		if(tempBoxInfo != null){
				    			
				    			boxInfo = tempBoxInfo; 
						    	continue;
				    			
				    		}
				    		
				    	}
				    	
					    if(isReadingEventInfoStarted && (eventInfo != null)){
					    	
					    	EventInfo tempEventInfo = fillEventInfo(eventInfo,info);
					    	
					    	if(tempEventInfo != null){
					    		
					    		eventInfo = tempEventInfo;
							    continue;
					    		
					    	}
					    	
					    }
						
						break;

					default:
						isReadingMRDVRConfig = false;
						break;
					}
								    	
			     
			    }
			    
			    if(isReadingMRDVRConfig){
			    	isReadingMRDVRConfig = false;
			    	if(configFile != null){
			    		configFile.close();
			    	}
			    	TestLog.info("[MrdvrConfigParser][readDataFromFile()] ServerList : "+serverList +" Size : "+serverList.size()+"Server List Index : "+serverListIndex);
			    	String path = (String)serverList.elementAt(serverListIndex);
			    	
			    	if(path != null){
			    		boxName = getBoxNameFromFile(path);
						
			    		TestLog
								.info("[MrdvrConfigParser][readDataFromFile()] File is opening : "+path);
			    		configFile = new CoreFile(path, this,FileListener.FILE_ACQUIRED|FileListener.FILE_NOT_ACQUIRED);
						configFile.open();
						filetype = FILE_TYPE_CLIENT_CONFIG;
						
					}
			    	
			    	
			    }
			   
			    
			   TestLog.info("[MrdvrConfigParser][readDataFromFile()] Size : "+eventInfoList.size());

			    
			} catch (IOException e) {
				
				TestLog.info("[MrdvrConfigParser][readDataFromFile()] IOException :"+e.getMessage());
				
			}
			
		}
		
		
	}
			
	private BoxInfo fillBoxInfo(BoxInfo boxInfo, String info, Hashtable eventInfoList){
		
		String property = null;
		String value = null;
		
		if(boxInfo != null){
			
			if(info != null){
				
				StringTokenizer st = new StringTokenizer(info, "==");
			     
			    while(st.hasMoreElements()){
			    	 
			    	property = st.nextToken();
			    	value = st.nextToken();
			    	
			    	if(property.equals("TOTAL RECORDED EVENTS")){
			    		boxInfo.setTotalEntriesCount(Integer.parseInt(value));
			    	} else if(property.equals("Box Name")){
			    		boxInfo.setBoxName(value);
			    	} else {
			    		boxInfo = null;
			    	}
			    	
			    }
				
			} else if(eventInfoList != null){
				boxInfo.setEventInfoList(eventInfoList);
				TestLog.info("PARSER SUNIL "+eventInfoList);
			}
			
			
		}
		
		return boxInfo;
	}
	

	
	private EventInfo fillEventInfo(EventInfo eventInfo,String info){
		
		//EventProperties eventProperties = new EventProperties();
		
		String property = null;
		String value = null; 
		
		if((info != null)  && (eventInfo != null)){
			
			StringTokenizer st = new StringTokenizer(info, "==");
			//TestLog.info("[MrdvrConfigParser][readDataFromFile()] Event  : "+info); 
		    while(st.hasMoreElements()){
		    	 
		    	property = st.nextToken();
		    	value = st.nextToken();
		    	
		    	if(property != null){
		      		 
					int eventProperty = EventProperties.getPropertyValue(property.toUpperCase());

				      switch (eventProperty) {
				      
				          case EventProperties.EVENT_NAME:
				        	  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found1");
				        	  eventInfo.setEventName(value);
				        	  break;
				          
				          case EventProperties.CHANNEL_NAME:
				        	  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found2");
				        	  eventInfo.setChannelName(value);
				        	  break;
				        
				          case EventProperties.DURATION_REAL:
				        	  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found3");
				        	  eventInfo.setRecordDuration(convertStringtoInt(value));
				        	  break;
				        	  
				          case EventProperties.SCHEDULED_START_TIME:
				        	  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found4");
				        	  eventInfo.setStartTime(convertStringtoInt(value));
				        	  break;
				        	  
				          case EventProperties.LOGICAL_CHANNEL:
				        	  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found5");
				        	  eventInfo.setLogicalChannel(convertStringtoInt(value));
				        	  break;
				        	  
				          case EventProperties.VIEWED_STATUS://Viewed
				        	  if(value.equals("Y")){
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found6");
				        		  eventInfo.setViewed(true); 
				        	  } else {
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found6");
				        		  eventInfo.setViewed(false);
				        	  }
				        	  break;
				        	  
				          case EventProperties.SERIES_ID://Series Event
				        	  
				        	  eventInfo.setSeriesID(convertStringtoInt(value));
				        	  
				        	  if(convertStringtoInt(value) > 0){
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found7");
				        		  eventInfo.setSeries(true);
				        	  } else {
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found7");
				        		  eventInfo.setSeries(false);
				        	  }
				        	  break;
				          
				          case EventProperties.EVENT_STATUS:
				        	  value = value.trim();
				        	  ////TestLog.info("[MrdvrConfigParser][fillEventInfo()] Value for Event Status : "+value);
				        	  if(value.equals("STAT_RECORD")){
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found8");
				        		  eventInfo.setRecordStatus(EventInfo.RECORD_STATUS_SCHEDULED_TO_RECORD); 
				        	  } else if(value.equals("STAT_RECORDING")){
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found8");
				        		  eventInfo.setRecordStatus(EventInfo.RECORD_STATUS_RECORDING); 
				        	  } else if(value.equals("STAT_PARTIAL_RECORDED")){
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found8");
				        		  eventInfo.setRecordStatus(EventInfo.RECORD_STATUS_PARTIAL_RECORDED); 
				        	  } else if(value.equals("STAT_FAILED_RECORDING")){
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found8");
				        		  eventInfo.setRecordStatus(EventInfo.RECORD_STATUS_FAILED_TO_RECORD); 
				        	  } else if(value.equals("STAT_RECORDED")){
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found8");
				        		  eventInfo.setRecordStatus(EventInfo.RECORD_STATUS_FULLY_RECORDED); 
				        	  } else if(value.equals("STAT_PARTIAL_RECORDING")){
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found8");
				        		  eventInfo.setRecordStatus(EventInfo.RECORD_STATUS_PARTIAL_RECORDING); 
				        	  } 
				        	  break;
				        
				          case EventProperties.STREAM_DEFINITION_TYPE:
				        	  if(value.equals("TYPE_VIDEO_SD")){
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found9");
				        		  eventInfo.setStreamResolutionType(EventInfo.RESOLUTION_TYPE_SD); 
				        	  } else if(value.equals("TYPE_VIDEO_HD")){
				        		  //TestLog.info("[MrdvrConfigParser][fileStateChanged()] match found9");
				        		  eventInfo.setStreamResolutionType(EventInfo.RESOLUTION_TYPE_HD); 
				        	  }
				        	  break;
				        	  
				           default:
				        	   //eventInfo = null;
				        	   break;

				      }
			    	 
		   	 	}
		    	
		    	 
		    }
			
		}		
		
		return eventInfo;
		
	}
	
	public BoxInfo getBoxInfo(Hashtable boxInfoList, String boxName){
		BoxInfo boxInfo = null;
		if((boxInfoList != null) && (boxName != null)){
			boxInfo = (BoxInfo)boxInfoList.get(boxName);
		}
		
		return boxInfo;
	}
	
	public Hashtable getEventInfoList(Hashtable boxInfoList, String boxName){
		Hashtable resultList = null;
				
		if((boxInfoList != null) && (boxName != null)){
			BoxInfo boxInfo = getBoxInfo(boxInfoList, boxName);
			resultList = boxInfo.getEventInfoList();
		}
				
		return resultList;
	}
	
		
	public EventInfo getEventInfo(Hashtable eventInfoList, String eventName, int starttime){
		EventInfo info = null;
		
		HashKeyGenerator hashKeyGenerator = new HashKeyGenerator();
		
		if((eventInfoList != null) && (eventName != null) && (starttime > 0)){
			
			long hashKey = hashKeyGenerator.getHashKey(eventName, starttime);
			
			info = (EventInfo) eventInfoList.get(new Long(hashKey));
			
		}
				
		return info;
	}
	
	public EventInfo getEventInfo(Hashtable boxInfoList, String boxName, String eventName, int starttime){
		EventInfo info = null;
				
		if((boxInfoList != null) && (boxName != null) && (eventName != null) && (starttime > 0) ){
			
			Hashtable eventInfoList = getEventInfoList(boxInfoList, boxName);
			info = getEventInfo(eventInfoList, eventName, starttime);
			
		}
				
		return info;
	}
	
	public Hashtable getPartialRecordedList(Hashtable hashtable){
		return getRecordedStatusList(hashtable,false);
	}
	
	public Hashtable getFullyRecordedList(Hashtable hashtable){
		return getRecordedStatusList(hashtable,true);
	}
	
	private Hashtable getRecordedStatusList(Hashtable hashtable, boolean recordedStatus){
		
		Hashtable recordedList = new Hashtable();
		BoxInfo boxInfo = null;
		
		if(hashtable != null){
			
			Enumeration boxesNames = hashtable.keys();
			
			while(boxesNames.hasMoreElements()){
				
				BoxInfo temp_BoxInfo = (BoxInfo)hashtable.get(boxesNames.nextElement());
				Hashtable temp_RecordedeList = getRecordedStatusList(temp_BoxInfo.getEventInfoList(), recordedStatus);
				if( temp_RecordedeList != null ){
					boxInfo = new BoxInfo();
					boxInfo.setBoxName(temp_BoxInfo.getBoxName());
					boxInfo.setTotalEntriesCount(temp_RecordedeList.size());
					boxInfo.setEventInfoList(temp_RecordedeList);
					
					recordedList.put(boxInfo.getBoxName(), boxInfo);
				}
				
			}
			
		}
		
		return recordedList;
		
	}
	
	public Hashtable getViewedList(Hashtable hashtable){
		return getViewedStatusList(hashtable,false);
	}
	
	public Hashtable getUnViewedList(Hashtable hashtable){
		return getViewedStatusList(hashtable,true);
	}
	
	private Hashtable getViewedStatusList(Hashtable hashtable, boolean viewedStatus){
		
		Hashtable viewedList = new Hashtable();
		BoxInfo boxInfo = null;
		
		if(hashtable != null){
			
			Enumeration boxesNames = hashtable.keys();
			
			while(boxesNames.hasMoreElements()){
				
				BoxInfo temp_BoxInfo = (BoxInfo)hashtable.get(boxesNames.nextElement());
				Hashtable temp_ViewedeList = getViewedStatusList(temp_BoxInfo.getEventInfoList(), viewedStatus);
				if( temp_ViewedeList != null ){
					boxInfo = new BoxInfo();
					boxInfo.setBoxName(temp_BoxInfo.getBoxName());
					boxInfo.setTotalEntriesCount(temp_ViewedeList.size());
					boxInfo.setEventInfoList(temp_ViewedeList);
					
					viewedList.put(boxInfo.getBoxName(), boxInfo);
				}
				
			}
			
		}
		
		return viewedList;
		
	}
	
	
	public Hashtable getRecordedList(Hashtable hashtable){
		return getSeriesStatusList(hashtable,false);
	}
	
	public Hashtable getSeriesList(Hashtable hashtable){
		return getSeriesStatusList(hashtable,true);
	}
	
	private Hashtable getSeriesStatusList(Hashtable hashtable, boolean seriesStatus){
		
		Hashtable seriesList = new Hashtable();
		BoxInfo boxInfo = null;
		
		if(hashtable != null){
			
			Enumeration boxesNames = hashtable.keys();
			
			while(boxesNames.hasMoreElements()){
				
				BoxInfo temp_BoxInfo = (BoxInfo)hashtable.get(boxesNames.nextElement());
				Hashtable temp_SreiesList = getSeriesStatusList(temp_BoxInfo.getEventInfoList(), seriesStatus);
				if( temp_SreiesList != null ){
					boxInfo = new BoxInfo();
					boxInfo.setBoxName(temp_BoxInfo.getBoxName());
					boxInfo.setTotalEntriesCount(temp_SreiesList.size());
					boxInfo.setEventInfoList(temp_SreiesList);
					
					seriesList.put(boxInfo.getBoxName(), boxInfo);
				}
				
			}
			
		}
		
		return seriesList;
		
	}
	
	
	public Vector getPartialRecordedList(Vector infoList){
		return getRecordedStatusList(infoList,false);
	}
	
	public Vector getFullyRecordedList(Vector infoList){
		return getRecordedStatusList(infoList,true);
	}
	
	private Vector getRecordedStatusList(Vector infoList, boolean recordedStatus){
		Vector recordedList = new Vector();
		EventInfo eventInfo = null;
		
		if(infoList != null){
			
			for(int index = 0; index < infoList.size(); index++){
				
				eventInfo = (EventInfo)infoList.elementAt(index);
				
				/*if(eventInfo.isFullyRecorded() == recordedStatus){
					recordedList.addElement(eventInfo);
				}*/				
				
			}
			
		} else {
			recordedList = null;
		}
		
		return recordedList;
	}
	
	public Vector getViewedList(Vector infoList){
		return getViewedStatusList(infoList,false);
	}
	
	public Vector getUnViewedList(Vector infoList){
		return getViewedStatusList(infoList,true);
	}
	
	private Vector getViewedStatusList(Vector infoList, boolean viewedStatus){
		Vector viewedList = new Vector();
		EventInfo eventInfo = null;
		
		if(infoList != null){
			
			for(int index = 0; index < infoList.size(); index++){
				
				eventInfo = (EventInfo)infoList.elementAt(index);
				
				/*if(eventInfo.isViewed() == viewedStatus){
					viewedList.addElement(eventInfo);
				}*/				
				
			}
					
		} else {
			viewedList = null;
		}
		
		return viewedList;
	}
	
	public Vector getSeriesList(Vector infoList){
		return getSeriesStatusList(infoList,true);
	}
	
	public Vector getRecordedList(Vector infoList){
		return getSeriesStatusList(infoList,false);
	}
	
	private Vector getSeriesStatusList(Vector infoList, boolean series){
		Vector seriesList = new Vector();
		EventInfo eventInfo = null;
		
		if(infoList != null){
			
			for(int index = 0; index < infoList.size(); index++){
				
				eventInfo = (EventInfo)infoList.elementAt(index);
				
				/*if(eventInfo.isSeriesEvent() == series){
					seriesList.addElement(eventInfo);
				}*/				
				
			}
					
		} else {
			seriesList = null;
		}
		
		return seriesList;
	}
	
	public Hashtable getViewedFullyRecordedList(Hashtable hashtable){
		return getRecordedandViewedStatusList(hashtable,true,true);
	}
	
	public Hashtable getUnViewedFullyRecordedList(Hashtable hashtable){
		return getRecordedandViewedStatusList(hashtable,true,false);
	}
	
	public Hashtable getViewedPartialRecordedList(Hashtable hashtable){
		return getRecordedandViewedStatusList(hashtable,false,true);
	}
	
	public Hashtable getUnViewedPartialRecordedList(Hashtable hashtable){
		return getRecordedandViewedStatusList(hashtable,false,false);
	}
	
	private Hashtable getRecordedandViewedStatusList(Hashtable hashtable, boolean recordedStatus, boolean viewedStatus){
		Hashtable list = new Hashtable();
		BoxInfo boxInfo = null;
		
		if(hashtable != null){
			
			Enumeration boxesNames = hashtable.keys();
			
			while(boxesNames.hasMoreElements()){
				
				BoxInfo temp_BoxInfo = (BoxInfo)hashtable.get(boxesNames.nextElement());
				Hashtable temp_List = getRecordedandViewedStatusList(temp_BoxInfo.getEventInfoList(), recordedStatus ,viewedStatus);
				if( temp_List != null ){
					boxInfo = new BoxInfo();
					boxInfo.setBoxName(temp_BoxInfo.getBoxName());
					boxInfo.setTotalEntriesCount(temp_List.size());
					boxInfo.setEventInfoList(temp_List);
					
					list.put(boxInfo.getBoxName(), boxInfo);
				}
				
			}
			
		}
		
		return list;
	}
	
	public Hashtable getViewedSeriesList(Hashtable hashtable){
		return getSeriesandViewedStatusList(hashtable,true,true);
	}
	
	public Hashtable getUnViewedSeriesList(Hashtable hashtable){
		return getSeriesandViewedStatusList(hashtable,true,false);
	}
	
	public Hashtable getViewedRecordedList(Hashtable hashtable){
		return getSeriesandViewedStatusList(hashtable,false,true);
	}
	
	public Hashtable getUnViewedRecordedList(Hashtable hashtable){
		return getSeriesandViewedStatusList(hashtable,false,false);
	}
	
	private Hashtable getSeriesandViewedStatusList(Hashtable hashtable, boolean seriesStatus, boolean viewedStatus){
		
		Hashtable list = new Hashtable();
		BoxInfo boxInfo = null;
		
		if(hashtable != null){
			
			Enumeration boxesNames = hashtable.keys();
			
			while(boxesNames.hasMoreElements()){
				
				BoxInfo temp_BoxInfo = (BoxInfo)hashtable.get(boxesNames.nextElement());
				Hashtable temp_List = getSeriesandViewedStatusList(temp_BoxInfo.getEventInfoList(), seriesStatus ,viewedStatus);
				if( temp_List != null ){
					boxInfo = new BoxInfo();
					boxInfo.setBoxName(temp_BoxInfo.getBoxName());
					boxInfo.setTotalEntriesCount(temp_List.size());
					boxInfo.setEventInfoList(temp_List);
					
					list.put(boxInfo.getBoxName(), boxInfo);
				}
				
			}
			
		}
		
		return list;
		
	}
	
	public Hashtable getFullyRecordedSeriesList(Hashtable hashtable){
		return getRecordedandSeriesStatusList(hashtable,true,true);
	}
	
	public Hashtable getFullyRecordedWithOutSeriesList(Hashtable hashtable){
		return getRecordedandSeriesStatusList(hashtable,true,false);
	}
	
	public Hashtable getPartialRecordedSreiesList(Hashtable hashtable){
		return getRecordedandSeriesStatusList(hashtable,false,true);
	}
	
	public Hashtable getPartialRecordedWithOutSeriesList(Hashtable hashtable){
		return getRecordedandSeriesStatusList(hashtable,false,false);
	}
	
	private Hashtable getRecordedandSeriesStatusList(Hashtable hashtable, boolean recordedStatus, boolean seriesStatus){
		
		Hashtable list = new Hashtable();
		BoxInfo boxInfo = null;
		
		if(hashtable != null){
			
			Enumeration boxesNames = hashtable.keys();
			
			while(boxesNames.hasMoreElements()){
				
				BoxInfo temp_BoxInfo = (BoxInfo)hashtable.get(boxesNames.nextElement());
				Hashtable temp_List = getRecordedandSeriesStatusList(temp_BoxInfo.getEventInfoList(), recordedStatus, seriesStatus );
				if( temp_List != null ){
					boxInfo = new BoxInfo();
					boxInfo.setBoxName(temp_BoxInfo.getBoxName());
					boxInfo.setTotalEntriesCount(temp_List.size());
					boxInfo.setEventInfoList(temp_List);
					
					list.put(boxInfo.getBoxName(), boxInfo);
				}
				
			}
			
		}
		
		return list;
		
	}
	
	public Vector getViewedFullyRecordedList(Vector infoList){
		return getRecordedandViewedStatusList(infoList,true,true);
	}
	
	public Vector getUnViewedFullyRecordedList(Vector infoList){
		return getRecordedandViewedStatusList(infoList,true,false);
	}
	
	public Vector getViewedPartialRecordedList(Vector infoList){
		return getRecordedandViewedStatusList(infoList,false,true);
	}
	
	public Vector getUnViewedPartialRecordedList(Vector infoList){
		return getRecordedandViewedStatusList(infoList,false,false);
	}
	
	private Vector getRecordedandViewedStatusList(Vector infoList, boolean recordedStatus, boolean viewedStatus){
		Vector list = new Vector();
		EventInfo eventInfo = null;
		
		if(infoList != null){
			
			for(int index = 0; index < infoList.size(); index++){
				
				eventInfo = (EventInfo)infoList.elementAt(index);
				
				/*if((eventInfo.isFullyRecorded() == recordedStatus) && (eventInfo.isViewed() == viewedStatus)){
					list.addElement(eventInfo);
				}*/				
				
			}
					
		} else {
			list = null;
		}
		
		return list;
	}
	
	public Vector getViewedSeriesList(Vector infoList){
		return getSeriesandViewedStatusList(infoList,true,true);
	}
	
	public Vector getUnViewedSeriesList(Vector infoList){
		return getSeriesandViewedStatusList(infoList,true,false);
	}
	
	public Vector getViewedRecordedList(Vector infoList){
		return getSeriesandViewedStatusList(infoList,false,true);
	}
	
	public Vector getUnViewedRecordedList(Vector infoList){
		return getSeriesandViewedStatusList(infoList,false,false);
	}
	
	private Vector getSeriesandViewedStatusList(Vector infoList, boolean seriesStatus, boolean viewedStatus){
		Vector list = new Vector();
		EventInfo eventInfo = null;
		
		if(infoList != null){
			
			for(int index = 0; index < infoList.size(); index++){
				
				eventInfo = (EventInfo)infoList.elementAt(index);
				
				/*if((eventInfo.isFullyRecorded() == seriesStatus) && (eventInfo.isViewed() == viewedStatus)){
					list.addElement(eventInfo);
				}*/				
				
			}
					
		} else {
			list = null;
		}
		
		return list;
	}
	
	public Vector getFullyRecordedSeriesList(Vector infoList){
		return getRecordedandSeriesStatusList(infoList,true,true);
	}
	
	public Vector getFullyRecordedWithOutSeriesList(Vector infoList){
		return getRecordedandSeriesStatusList(infoList,true,false);
	}
	
	public Vector getPartialRecordedSreiesList(Vector infoList){
		return getRecordedandSeriesStatusList(infoList,false,true);
	}
	
	public Vector getPartialRecordedWithOutSeriesList(Vector infoList){
		return getRecordedandSeriesStatusList(infoList,false,false);
	}
	
	private Vector getRecordedandSeriesStatusList(Vector infoList, boolean recordedStatus, boolean seriesStatus){
		Vector list = new Vector();
		EventInfo eventInfo = null;
		
		if(infoList != null){
			
			for(int index = 0; index < infoList.size(); index++){
				
				eventInfo = (EventInfo)infoList.elementAt(index);
				
				/*if((eventInfo.isFullyRecorded() == recordedStatus) && (eventInfo.isSeriesEvent() == seriesStatus)){
					list.addElement(eventInfo);
				}*/				
				
			}
					
		} else {
			list = null;
		}
		
		return list;
	}
	
	private int convertStringtoInt(String value){
		int ret = -1;
		if(value != null){
			ret = Integer.parseInt(value);
		}
		
		return ret;
	}
	
	private long convertStringtoLong(String value){
		long ret = -1;
		if(value != null){
			ret = Long.parseLong(value);
		}
		
		return ret;
	}
	
	public String getBoxNameFromFile(String fileName){
		String ret = null;
		EventProperties eventProperties = new EventProperties();
		String temp = fileName.toUpperCase();
		if(fileName != null){
			if(eventProperties.contains(temp,"CONFIG")){
				ret = fileName.substring(fileName.indexOf("/")+1, fileName.indexOf(".CFG"));
			} else {
				ret = fileName.substring(0, fileName.indexOf(".CFG"));
			}
		}
		
		return ret;
	}
	
	public void printList(Hashtable boxInfoList){
		
		if(boxInfoList != null){
			TestLog.info("List Size : "+boxInfoList.size());
			Enumeration boxKeys = boxInfoList.keys();
			
			while(boxKeys.hasMoreElements()){
				BoxInfo boxInfo = (BoxInfo)boxInfoList.get(boxKeys.nextElement());
				
				if(boxInfo != null){
					TestLog.info("Box Name : "+boxInfo.getBoxName());
					TestLog.info("Total Results Count  : "+boxInfo.getTotalEntriesCount());
					Hashtable eventInfoList = boxInfo.getEventInfoList();
					TestLog.info(""+boxInfo.getTotalEntriesCount());
					Enumeration eventKeys = eventInfoList.keys();
					while(eventKeys.hasMoreElements()){
						EventInfo eventInfo = (EventInfo)eventInfoList.get(eventKeys.nextElement());
						TestLog.info("Event Name : "+eventInfo.getEventName());
						TestLog.info("Channel Name  : "+eventInfo.getChannelName());
						TestLog.info("Recorded Duration : "+eventInfo.getRecordDuration());
						TestLog.info("Start Time : "+eventInfo.getStartTime());
					}
				}
				
			}
			
		}
		
		
	}
	
	public String getBoxName(Hashtable deviceList, String udn){
		String boxName = null;
		
		if((deviceList != null) && (udn != null)){
			boxName = (String)deviceList.get(udn);
		}
		
		return boxName;
	}
	
	/*private void readDataFromFile(FileInputStream  fileInputStream ){
	
	BoxInfo boxInfo = null;
    EventInfo eventInfo = null;
    EventProperties eventProperties = new EventProperties();
    HashKeyGenerator hashKeyGenerator = new HashKeyGenerator();
	
	String info;
    boolean isReadingEventInfoStarted = false;
    boolean isReadingBoxInfoStarted = false;
    
    boxInfoList = new Hashtable();
    
    if(fileInputStream != null){
		
		try {
			
		    TestLog.info("Hurray i got it");
		  		    
		    DataInputStream in = new DataInputStream(fileInputStream);
		    FileReading fr = new FileReading(new InputStreamReader(in));
		    			    
		    
		    while ((info = fr.readLine()) != null) {
		    	    
		    	TestLog.info(info);
			    
		    	
		    	if(eventProperties.contains(info,"->Box Entries Start")){
		    		TestLog.info("[MrdvrConfigParser][readDataFromFile()] Hey i m reading Server");
			    	boxInfo = new BoxInfo();
			    	eventInfoList = new Hashtable();
			    	isReadingBoxInfoStarted = true;
			    	continue;
			    	
			    } else if(eventProperties.contains(info,"Box Entries Ended<-") && boxInfo != null){
			    	
			    	if(boxInfo.getTotalEntriesCount() == eventInfoList.size()){
			    		boxInfo = fillBoxInfo(boxInfo, null, eventInfoList);
			    		TestLog.info("[MrdvrConfigParser][readDataFromFile()] EventInfoList size : "+eventInfoList.size());
				    	boxInfoList.put(boxInfo.getBoxName(), boxInfo);
				    	isReadingBoxInfoStarted = false;
				    	continue;
			    	} else {
			    		TestLog.info("[MrdvrConfigParser][readDataFromFile()] Event Info count is not matching");
			    		boxInfoList = null;
				    	eventInfoList = null;
				    	configFile.close();
			    		break;
			    	}
			    	
			    	
			    	
			    } else if(info.equals("->Event Info Start")){
			    	TestLog.info("[MrdvrConfigParser][readDataFromFile()] Hey i m reading event");
			    	eventInfo = new EventInfo();
			    	isReadingEventInfoStarted = true;
			    	continue;
			    	
			    } else if(info.equals("Event Info Ended<-") && eventInfo != null){
			    	long hashKey = hashKeyGenerator.getHashKey(eventInfo.getEventName(),eventInfo.getStartTime());
			    	eventInfoList.put(new Long(hashKey), eventInfo);
			    	isReadingEventInfoStarted = false;
			    	continue;
			    } else if((isReadingBoxInfoStarted && (info.equals("->Box Entries Start"))) || (!isReadingBoxInfoStarted && info.equals("Box Entries Ended<-")) || (isReadingEventInfoStarted && (info.equals("->Event Info Start")))|| (!isReadingEventInfoStarted && (info.equals("Event Info Ended<-"))) ){
			    	TestLog.info("[MrdvrConfigParser][readDataFromFile()] Invalid Entries in config file.");
			    	boxInfoList = null;
			    	eventInfoList = null;
			    	configFile.close();
			    	break;
			    	
			    }
			    
		    	
		    	if(isReadingBoxInfoStarted && boxInfo != null){
		    		BoxInfo tempBoxInfo = fillBoxInfo(boxInfo, info, null);
		    		
		    		if(tempBoxInfo != null){
		    			
		    			boxInfo = tempBoxInfo; 
				    	continue;
		    			
		    		}
		    		
		    	}
		    	
			    if(isReadingEventInfoStarted && (eventInfo != null)){
			    	
			    	EventInfo tempEventInfo = fillEventInfo(eventInfo,info);
			    	
			    	if(tempEventInfo != null){
			    		
			    		eventInfo = tempEventInfo;
					    continue;
			    		
			    	}
			    	
			    }
		     
		    }
		    TestLog.info("[MrdvrConfigParser][readDataFromFile()] Size : "+eventInfoList.size());
		
		    configFile.close();
		  //in.close();
		    
		} catch (IOException e) {
			
			TestLog
					.info("[MrdvrConfigParser][readDataFromFile()] IOException :"+e.getMessage());
			
		}
		
	}		
	
}*/
}
