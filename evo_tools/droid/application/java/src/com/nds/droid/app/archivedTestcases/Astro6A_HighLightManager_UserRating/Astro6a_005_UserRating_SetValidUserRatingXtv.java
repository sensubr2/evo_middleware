package com.nds.droid.app.testcases.Astro6A_HighLightManager_UserRating;

/* Test case to check successful Synchronous and Asynchronous callback for user rating for recorded content */
import java.util.Hashtable;

import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.user.UserManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.user.upm.*;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.*;

public class Astro6a_005_UserRating_SetValidUserRatingXtv extends TestCase implements UserProfileRequestListener {
	
	UserManager usermanager = UserManager.getInstance();
	UserProfileProvider provider = usermanager.getUserProfileProvider();
	UserProfileRequest request;
    UserProfileResponse response;
    //UserProfileResponseStatus profilestatus;
    private int profilestatus;
	private int status;
	private boolean isPassed;
	private RecordHelper recordHelper;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(" inside init");
		
		recordHelper = new RecordHelper();
		TestLog.debug("Deleted all recordings");
		try {
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e1) {
			TestLog.debug("InvalidParameterException");
			
		} catch (BookingException e1) {
			TestLog.debug("BookingException");
		}
		
		XTVEventLocator xtvEventLocator = recordHelper
		.getRecordedEventLocator();
		TestLog.debug("Got recorded eventlocator : " + xtvEventLocator);
		//user property data
		Hashtable reqData = new Hashtable();
		
		if(Astro6A_HighLightManager_UserRatingSuite.eventLocator==null)
		{
			TestLog.debug("Event locator is null");
			return false;
		}
		
		else {
			
		
		 reqData.put(new Integer (UserProfilePropertyFilterTypes.LOCATOR), Astro6A_HighLightManager_UserRatingSuite.eventLocator);
		 reqData.put(new Integer(UserProfilePropertyFilterTypes.PROFILE_ID), new Integer(1));
		 reqData.put(new Integer(UserProfilePropertyFilterTypes.PANEL_ID), new Integer(100));
		}
		// User rating value 
		 Integer userRatingValue = new Integer(5);
		 
		// Create user property for set user rating
		 TestLog.debug("Property set for user");
		 UserProfileProperty[] property = new UserProfileProperty[1];
		 property[0]=provider.createUserProfileProperty(
		                UserProfilePropertyType.PROPERTY_TYPE_USER_RATING);
		 property[0].setInputData(reqData);
		 property[0].setValue(userRatingValue);

		//Create request 
		  request = provider.createUserProfileRequest(
	                UserProfileRequest.REQUEST_TYPE_SET, property);		 
		 
		 request.registerUserProfileRequestListener(this);
		
		
		return true;
	}
	public void notifyResponse(UserProfileResponseEvent responseEvent) {
		
		try {
			response=provider.getUserProfileResponse(responseEvent.getRequest());
		} catch (UserProfileException e) {
			TestLog.debug("User profile exception");
		}
	
		profilestatus=response.getStatus();
		
		TestLog.debug("Got Asynchronus callback "+profilestatus);
		
		if(profilestatus==UserProfileResponseStatus.SUCCESS)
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
			TestLog.debug("request sent");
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
		     if(profilestatus==UserProfileResponseStatus.SUCCESS)
		     {
			         
		    	 isPassed=true;
			
		      }
		
		     else
		   
		     {
			
		     	TestLog.debug("callback status : "+profilestatus);
	     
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