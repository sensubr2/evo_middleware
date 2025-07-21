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

public class Astro6a_009_UserRating_SetInvalidProperty extends TestCase implements UserProfileRequestListener {
	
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
		System.out.println(" inside init");
		
		
		tcp = param;
		//user property data
		Hashtable reqData = new Hashtable();
		if(Astro6A_HighLightManager_UserRatingSuite.eventLocator==null)
	 	{
			System.out.println("Event locator is null");
			return false;
		}
		else
		{
			
			System.out.println("event locator type "+Astro6A_HighLightManager_UserRatingSuite.eventLocator.getType());
		 reqData.put(new Integer (UserProfilePropertyFilterTypes.LOCATOR),Astro6A_HighLightManager_UserRatingSuite.eventLocator);
		 reqData.put(new Integer(UserProfilePropertyFilterTypes.PROFILE_ID), new Integer(1));
		 reqData.put(new Integer(UserProfilePropertyFilterTypes.PANEL_ID), new Integer(100));

		}
		 // User rating value 
		 Integer userRatingValue = new Integer(ParameterExtractor.getIntParamValue(tcp,"value"));
	
		// Create user property for set user rating
		 System.out.println("Property set for user");
		 if(provider==null)
		 {
			 System.out.println("provider is null");
			 return false;
		 }
		 
		 else{
		 UserProfileProperty[] property = new UserProfileProperty[1];
		 
		 
		 if(property==null)
		 {
			 System.out.println("property is null");
			 return false;
		 }
		 else {
	try{
		 property[0]=provider.createUserProfileProperty(
		                UserProfilePropertyType.PROPERTY_TYPE_USER_RATING);
		 property[0].setInputData(null);
		 property[0].setValue(userRatingValue);
	   }
	
	catch (IllegalArgumentException e) {
		System.out.println("Illegal argument exception :Test case passed request :"+request);
		 isPassed=true;
	}
	catch (Exception e) {
		System.out.println("Generic exception throen");
	}
	   }
		  
		//Create request 
	if(isPassed==false)
	{	
		 try{
		 System.out.println("request is being created");
		  request = provider.createUserProfileRequest(
	                UserProfileRequest.REQUEST_TYPE_SET, property);
		  System.out.println("request is "+request);
		  
		 System.out.println("registering request listener");
		 request.registerUserProfileRequestListener(this);
		 }
		 /* check where exception is caught when invalid property is set*/
		 catch (Exception e) {
			System.out.println("Generic exception caught for request "+request);
			
		}
		 
		 
		 try {
			status = request.send();
			System.out.println("request sent Status :"+status);
		} catch (UserProfileException e) {
			System.out.println("User profile exception");
		
		}
		 if(status== UserProfileRequest.STATUS_ASYNCHRONOUS )
		 {
			 System.out.println("Asynchronus callback wait for 60s");
			 stall(60000);
			
			 
		 }
	}	
		return true;
	}
	}	 
	public void notifyResponse(UserProfileResponseEvent responseEvent) {
		
		System.out.println("Inside notify response");
		
		try {
			response=provider.getUserProfileResponse(responseEvent.getRequest());
		} catch (UserProfileException e) {
			TestLog.debug("User profile exception");
		}
	 
		System.out.println("response got");
		
		profilestatus=response.getStatus();
		
		System.out.println("Got Asynchronus callback "+profilestatus);
		
		
		
	}
	
	
	public void execute() {
		 System.out.println("inside execute");
	if(isPassed==false)
	{
		 if(status==UserProfileRequest.STATUS_SYNCHRONOUS)
		{
		
			 try {
				response=provider.getUserProfileResponse(request);
			} catch (UserProfileException e) {
				TestLog.debug("User profile exception");
			}
		     profilestatus=response.getStatus();
		     System.out.println("Got Synchronus callback "+profilestatus);     
		     
		}
	}	 
		
	}

	

	
	public void unInit() {
		System.out.println("inside uninit");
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
		   try 
		   {
			request.destroy();
			
		    } catch (UserProfileException e) {
			System.out.println("userprofile exception");
		}
		request=null;
		}
		usermanager=null;
		provider=null;
		response=null;
		//profilestatus=null;
		
		}

	
}