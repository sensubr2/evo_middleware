package com.nds.droid.app.testcases.Astro6A_HighLightManager_UserRating;


import java.util.Hashtable;

import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.upm.*;
import com.nds.epg.globalsearch.*;

/* Test case to check successful Synchronous and Asynchronous callback for user rating for VOD content when multiple requests are made*/
public class Astro6a_004_UserRating_SetDiffMultipleRequests extends TestCase implements UserProfileRequestListener {
	
	UserManager usermanager = UserManager.getInstance(); 
	UserProfileProvider provider = usermanager.getUserProfileProvider();
	UserProfileRequest request;
	UserProfileResponse response;
    UserProfilePropertyDescription[] userProfilePropertyDescription;
    private int profilestatus;
    private int profilestatus1;
    private int profilestatus2;
    private TestCaseParam tcp = null;
    private int status;
    private boolean isPassed;
	private boolean isPassed1;
	private boolean isPassed2;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(" inside init");
		
		tcp = param;
		//user property data
		Hashtable reqData = new Hashtable();
		
		if(Astro6A_HighLightManager_UserRatingSuite.eventLocator==null)
		{
			TestLog.debug("Event locator is null");
			return false;
		}
		else
		{
			
	     reqData.put(new Integer (UserProfilePropertyFilterTypes.LOCATOR), Astro6A_HighLightManager_UserRatingSuite.eventLocator);
		 reqData.put(new Integer(UserProfilePropertyFilterTypes.PROFILE_ID), new Integer(1));
		 reqData.put(new Integer(UserProfilePropertyFilterTypes.PANEL_ID), new Integer(100));
		} 
		 Hashtable reqDataFirst = new Hashtable();
			
		 reqDataFirst.put(new Integer (UserProfilePropertyFilterTypes.LOCATOR), Astro6A_HighLightManager_UserRatingSuite.eventLocator);
		 reqDataFirst.put(new Integer(UserProfilePropertyFilterTypes.PROFILE_ID), new Integer(2));
		 reqDataFirst.put(new Integer(UserProfilePropertyFilterTypes.PANEL_ID), new Integer(110));
		 
		 Hashtable reqData2 = new Hashtable();
			
		 reqData2.put(new Integer (UserProfilePropertyFilterTypes.LOCATOR), Astro6A_HighLightManager_UserRatingSuite.eventLocator);
		 reqData2.put(new Integer(UserProfilePropertyFilterTypes.PROFILE_ID), new Integer(3));
		 reqData2.put(new Integer(UserProfilePropertyFilterTypes.PANEL_ID), new Integer(120));
		
		// User rating value 
		 Integer userRatingValue = new Integer(ParameterExtractor.getIntParamValue(tcp,"value"));
		 
		// Create user property for set user rating
		 TestLog.debug("Property set for user");
		 UserProfileProperty[] property = new UserProfileProperty[3];
		 property[0]=provider.createUserProfileProperty(
		                UserProfilePropertyType.PROPERTY_TYPE_USER_RATING);
		 property[0].setInputData(reqData);
		 property[0].setValue(userRatingValue);
		 
		
		 property[1]=provider.createUserProfileProperty(
		                UserProfilePropertyType.PROPERTY_TYPE_USER_RATING);
		 property[1].setInputData(reqDataFirst);
		 property[1].setValue(userRatingValue);
		 
		
		 property[2]=provider.createUserProfileProperty(
		                UserProfilePropertyType.PROPERTY_TYPE_USER_RATING);
		 property[2].setInputData(reqData2);
		 property[2].setValue(userRatingValue);

		//Create request 
		  request = provider.createUserProfileRequest(
	                UserProfileRequest.REQUEST_TYPE_SET, property);		 
		   
	
		  
		 request.registerUserProfileRequestListener(this);
		
		 
		 
		
		return true;
	}
	public void notifyResponse(UserProfileResponseEvent responseEvent) {
		
		TestLog.debug("inside notify response");
		if(responseEvent.getRequest()==request)
		{		
		try {
			response=provider.getUserProfileResponse(responseEvent.getRequest());
		} catch (UserProfileException e) {
			TestLog.debug("User profile exception");
		}
	
		userProfilePropertyDescription = response.getUserProfilePropertyDescription();
		
		
		profilestatus=userProfilePropertyDescription[0].getStatus();
		TestLog.debug("Got Asynchronus callback "+profilestatus);
		
		if(profilestatus==UserProfileResponseStatus.SUCCESS)
		{
			isPassed=true;
		}
		else if(profilestatus==UserProfileResponseStatus.AWAITING_RESPONSE ||
				profilestatus==UserProfileResponseStatus.PARTIAL )
		{
		   
			stall(60000);
		}
		else
		{
			TestLog.debug("Callback recieved : "+profilestatus);
		}
	   }
		
	
		profilestatus1=userProfilePropertyDescription[1].getStatus();
		
		TestLog.debug("Got Asynchronus callback "+profilestatus1);
		
		if(profilestatus1==UserProfileResponseStatus.SUCCESS)
		{
			isPassed1=true;
		}
		else if(profilestatus1==UserProfileResponseStatus.AWAITING_RESPONSE ||
				profilestatus1==UserProfileResponseStatus.PARTIAL )
		{
		   
			stall(60000);
		}
		else
		{
			TestLog.debug("Callback recieved : "+profilestatus1);
		}
	   	
		profilestatus2=userProfilePropertyDescription[2].getStatus();
		
		TestLog.debug("Got Asynchronus callback "+profilestatus2);
		
		if(profilestatus2==UserProfileResponseStatus.SUCCESS)
		{
			isPassed2=true;
		}
		else if(profilestatus2==UserProfileResponseStatus.AWAITING_RESPONSE ||
				profilestatus2==UserProfileResponseStatus.PARTIAL )
		{
		   
			stall(60000);
		}
		else
		{
			TestLog.debug("Callback recieved : "+profilestatus2);
		}
	   	
	}
	
	
	public void execute() {
		 TestLog.debug("inside execute");
		 try {
				status = request.send();
				TestLog.debug("request sent");
				
				stall(10000);
			} catch (UserProfileException e) {
				TestLog.debug("User profile exception for multiple requests "+e.getMessageId());
			     
			}
			 if(status == UserProfileRequest.STATUS_ASYNCHRONOUS )
			 {
				 TestLog.debug("Asynchronus callback wait for 60s");
				 stall(60000);
				
				 
			 }

			 if(status==UserProfileRequest.STATUS_SYNCHRONOUS)
				{
				
					 try {
						response=provider.getUserProfileResponse(request);
					} catch (UserProfileException e) {
						TestLog.debug("User profile exception");
					}
		             profilestatus=userProfilePropertyDescription[0].getStatus();
					
				     TestLog.debug("Got Synchronus callback "+profilestatus);     
				     if(profilestatus==UserProfileResponseStatus.SUCCESS)
				     {
					         
				    	 isPassed=true;
					
				      }
				     else if(profilestatus==UserProfileResponseStatus.AWAITING_RESPONSE ||
								profilestatus==UserProfileResponseStatus.PARTIAL )
						{
				    	 if(response==null)
				    	 {
				    		 stall(60000);
				    	 }
				    	 try {
							response=provider.getUserProfileResponse(request);
						} catch (UserProfileException e) {
							TestLog.debug("User profile exception");
						}
					     profilestatus=userProfilePropertyDescription[0].getStatus();
					     TestLog.debug("Got Synchronus callback "+profilestatus);     
					     if(profilestatus==UserProfileResponseStatus.SUCCESS)
					     {
						         
					    	 isPassed=true;
						
					      }
				    	 
						}
				  
				     else
				        {
					
				     	TestLog.debug("callback status : "+profilestatus);
			          
				        }
				 
			   
				 profilestatus1=userProfilePropertyDescription[1].getStatus();
			     TestLog.debug("Got Synchronus callback "+profilestatus1);     
				     if(profilestatus1==UserProfileResponseStatus.SUCCESS)
				     {
					         
				    	 isPassed1=true;
					
				      }
				     else if(profilestatus1==UserProfileResponseStatus.AWAITING_RESPONSE ||
								profilestatus1==UserProfileResponseStatus.PARTIAL )
						{
				    	
				    	 
					     profilestatus1=userProfilePropertyDescription[1].getStatus();
					     TestLog.debug("Got Synchronus callback "+profilestatus1);     
					     if(profilestatus1==UserProfileResponseStatus.SUCCESS)
					     {
						         
					    	 isPassed1=true;
						
					      }
				    	 
						}
				  
				     else
				        {
					
				     	TestLog.debug("callback status : "+profilestatus1);
			          
				        }
				 
			   
		
            
			 profilestatus2=userProfilePropertyDescription[2].getStatus();
		     TestLog.debug("Got Synchronus callback "+profilestatus2);     
		     if(profilestatus2==UserProfileResponseStatus.SUCCESS)
		     {
			         
		    	 isPassed2=true;
			
		      }
		     else if(profilestatus2==UserProfileResponseStatus.AWAITING_RESPONSE ||
						profilestatus2==UserProfileResponseStatus.PARTIAL )
				{
		    	 
		    	
			     profilestatus2=userProfilePropertyDescription[2].getStatus();
			     TestLog.debug("Got Synchronus callback "+profilestatus2);     
			     if(profilestatus2==UserProfileResponseStatus.SUCCESS)
			     {
				         
			    	 isPassed2=true;
				
			      }
		    	 
				}
		  
		     else
		        {
			
		     	TestLog.debug("callback status : "+profilestatus2);
	          
		        }
		 
	   
			}
		
	}

	

	
	public void unInit() {
		TestLog.debug("inside uninit");
		if(isPassed==true && isPassed1==true && isPassed2==true)
		{
			setResult(PASS);
		}
		else
		{
			setResult(FAIL);
		}
		try {
			request.destroy();
			
			
			
		} catch (UserProfileException e) {
			TestLog.debug("userprofile exception");
		}
		usermanager=null;
		provider=null;
		request=null;
		response=null;
		
		
		
		}

	
}