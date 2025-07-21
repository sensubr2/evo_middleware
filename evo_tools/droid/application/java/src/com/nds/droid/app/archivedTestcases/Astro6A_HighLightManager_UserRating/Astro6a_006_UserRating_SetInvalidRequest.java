package com.nds.droid.app.testcases.Astro6A_HighLightManager_UserRating;

/* Test case to check successful Synchronous and Asynchronous callback for user rating for VOD content */
import java.util.Hashtable;

import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.upm.*;
import com.nds.epg.globalsearch.*;

public class Astro6a_006_UserRating_SetInvalidRequest extends TestCase implements UserProfileRequestListener {
	
	UserManager usermanager = UserManager.getInstance();
	UserProfileProvider provider = usermanager.getUserProfileProvider();
	UserProfileRequest request;
    UserProfileResponse response;
    //UserProfileResponseStatus profilestatus;
    private int profilestatus;
    private TestCaseParam tcp = null;
    private int status;
	private boolean isPassed;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(" inside init");
		
		//String s= new String("locType-8 originType-2 contentIdentifier-VAC:programid://240962~programid://240962~"); 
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
			
			TestLog.debug("event locator type "+Astro6A_HighLightManager_UserRatingSuite.eventLocator.getType());
		 reqData.put(new Integer (UserProfilePropertyFilterTypes.LOCATOR),Astro6A_HighLightManager_UserRatingSuite.eventLocator);
		 reqData.put(new Integer(UserProfilePropertyFilterTypes.PROFILE_ID), new Integer(1));
		 reqData.put(new Integer(UserProfilePropertyFilterTypes.PANEL_ID), new Integer(100));

		}
		 // User rating value 
		 Integer userRatingValue = new Integer(ParameterExtractor.getIntParamValue(tcp,"value"));
		 
		// Create user property for set user rating
		 TestLog.debug("Property set for user");
		 if(provider==null)
		 {
			 TestLog.debug("provider is null");
			 return false;
		 }
		 
		 else{
		 UserProfileProperty[] property = new UserProfileProperty[1];
		 
		 
		 if(property==null)
		 {
			 TestLog.debug("property is null");
			 return false;
		 }
		 else {
		 property[0]=provider.createUserProfileProperty(
		                UserProfilePropertyType.PROPERTY_TYPE_USER_RATING);
		 property[0].setInputData(reqData);
		 property[0].setValue(userRatingValue);
		 }
		  
		//Create request 
		 try{
		 TestLog.debug("request is being created");
		  request = provider.createUserProfileRequest(
	                UserProfileRequest.REQUEST_TYPE_SET, null);
		  TestLog.debug("request is "+request);
		  
		 TestLog.debug("registering request listener");
		 request.registerUserProfileRequestListener(this);
		 }
		 catch (IllegalArgumentException e){   
			TestLog.debug("Illegal argument exception :Test case passed request :"+request);
			 isPassed=true;
		 }
		 catch (Exception e) {
			TestLog.debug("Generic exception caught for request "+request);
		 }
		 
		 
		
		
		return true;
	}
	}	 
	public void notifyResponse(UserProfileResponseEvent responseEvent) {
		
	if(isPassed==false){	
		TestLog.debug("Inside notify response");
		
		try {
			response=provider.getUserProfileResponse(responseEvent.getRequest());
		} catch (UserProfileException e) {
			TestLog.debug("User profile exception");
		}
	 
		TestLog.debug("response got");
		
		profilestatus=response.getStatus();
		
		TestLog.debug("Got Asynchronus callback "+profilestatus);
		
	}
		
	}
	
	
	public void execute() {
		 TestLog.debug("inside execute");
		if(isPassed==false){ 
		 try {
				status = request.send();
				TestLog.debug("request sent Status :"+status);
			} catch (UserProfileException e) {
				TestLog.debug("User profile exception");
			
			}
			 if(status== UserProfileRequest.STATUS_ASYNCHRONOUS )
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
		     profilestatus=response.getStatus();
		     TestLog.debug("Got Synchronus callback "+profilestatus);     
		    
		}
		}
		
	}

	

	
	public void unInit() {
		TestLog.debug("inside uninit");
		if(isPassed==true)
		{
			setResult(PASS);
		}
		else
		{
			setResult(FAIL);
		}
		if(request!=null)
		{	
		   try {
			    request.destroy();
		       } catch (UserProfileException e) {
			    TestLog.debug("userprofile exception");
		      }
		       request=null;
		}       
		usermanager=null;
		provider=null;
		response=null;
		//profilestatus=null;
		
		}

	
}