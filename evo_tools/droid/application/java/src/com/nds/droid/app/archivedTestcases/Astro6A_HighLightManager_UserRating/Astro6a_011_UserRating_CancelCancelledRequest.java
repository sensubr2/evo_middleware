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

public class Astro6a_011_UserRating_CancelCancelledRequest extends TestCase implements UserProfileRequestListener {
	
	UserManager usermanager = UserManager.getInstance();
	UserProfileProvider provider = usermanager.getUserProfileProvider();
	UserProfileRequest request;
    UserProfileResponse response;
    private int profilestatus;
    private TestCaseParam tcp = null;
    private int status;
	private boolean isPassed;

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
			
	     TestLog.debug("event locator type "+Astro6A_HighLightManager_UserRatingSuite.eventLocator.getType());
		 reqData.put(new Integer (UserProfilePropertyFilterTypes.LOCATOR),Astro6A_HighLightManager_UserRatingSuite.eventLocator);
		 reqData.put(new Integer(UserProfilePropertyFilterTypes.PROFILE_ID), new Integer(10));
		 reqData.put(new Integer(UserProfilePropertyFilterTypes.PANEL_ID), new Integer(100));

		}
		 // User rating value 
		 Integer userRatingValue = new Integer(ParameterExtractor.getIntParamValue(tcp,"value"));
		 
		// Create user property for set user rating
		 TestLog.debug("Property set for user");
		 
		 UserProfileProperty[] property = new UserProfileProperty[1];
		 
		 if(provider == null)
		 {
			 TestLog.debug("Provider is null");
			 return false;
		 }
		 if(property==null)
		 {
			 TestLog.debug("Property is null");
			 return false;
		 }
		 TestLog.debug("Properties assisgned");
		 
		 property[0]=provider.createUserProfileProperty(
		                UserProfilePropertyType.PROPERTY_TYPE_USER_RATING);
		 property[0].setInputData(reqData);
		 property[0].setValue(userRatingValue);
		 
		  
		//Create request 
		 TestLog.debug("request is being created");
		  request = provider.createUserProfileRequest(
	                UserProfileRequest.REQUEST_TYPE_SET, property);
		  TestLog.debug("request is "+request);
		 
		 TestLog.debug("registering request listener");
		 request.registerUserProfileRequestListener(this);
		 
		 
		return true;
	}
	public void notifyResponse(UserProfileResponseEvent responseEvent) {
		
		TestLog.debug("Inside notify response");
		
		
		try {
			response=provider.getUserProfileResponse(responseEvent.getRequest());
		} catch (UserProfileException e) {
			TestLog.debug("User profile exception");
		}
		
		
		TestLog.debug("response got");
		
		profilestatus=response.getStatus();
		
		TestLog.debug("Got Asynchronus callback "+profilestatus);
		
		
		 if(profilestatus==UserProfileResponseStatus.AWAITING_RESPONSE ||
				profilestatus==UserProfileResponseStatus.PARTIAL )
		{
		   
			isPassed=true;
		}
		else
		{
			TestLog.debug("Callback recieved : "+profilestatus);
		}
		
	}
	
	
	public void execute() {
		
		TestLog.debug("inside execute");

	try {
			status = request.send();
			TestLog.debug("request sent Status :"+status);
			request.cancel();
			TestLog.debug("Cancelling request");
			TestLog.debug("Cancelling request again");
			request.cancel();
		} catch (UserProfileException e) {
			TestLog.debug("User profile exception "+e.getMessageId());
			if(e.getMessageId()==UserProfileException.INVALID_OPERATION)
			{
				isPassed=true;
			}
		}
		 if(status== UserProfileRequest.STATUS_ASYNCHRONOUS )
		  {
			 TestLog.debug("Asynchronus callback wait for 60s");
			 stall(60000);
		  }
		 else if(status==UserProfileRequest.STATUS_SYNCHRONOUS)
		{
		
			 try {
				response=provider.getUserProfileResponse(request);
			} catch (UserProfileException e1) {
				TestLog.debug("User profile exception");
			}
		     profilestatus=response.getStatus();
		     TestLog.debug("Got Synchronus callback "+profilestatus);     
			 TestLog.debug("callback status : "+profilestatus);
	          
		        
		 
	         }
		 
	 else
	     {
			 TestLog.debug("Execution for Status :"+status+" will not happen"); 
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
		try {
			request.destroy();
		} catch (UserProfileException e) {
			TestLog.debug("userprofile exception");
		}
		
		usermanager=null;
		provider=null;
		request=null;
		response=null;
		//profilestatus=null;
		
		}

	
}