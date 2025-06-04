/* ***************************************************************************
 *  Copyright (c) 2002-2003  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Advance Browser (NetFront)
 *  Task/Module Name    :  application manager user script implementation
 *  File Name           :  appMgr.js
 *  Author              :  Nagesh ML
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   0.01  $$Author:   nageshml  $$Date:   Mar 09 2010 15:16:36  $
 *
 ******************************************************************************/

/**
 * Provides a set of interfaces for Application Management.
 * @name ApplicationManager
 * @class This is an implicit object that provides interfaces for application management. 
 *      <p><u>Sample Code:</u></p>
 *      <pre>
 *           function appRegisterAppManagerHandler()
 *           {
 *               // Registering for application state change notification
 *               ApplicationManager.onApplicationStateChange = applicationStateHandler;
 *               // Registering for inter communication between applications.
 *               ApplicationManager.onReceiveMessage = appReceiveMessageHandler;
 *           }
 *           
 *           function applicationStateHandler(state)
 *           {
 *               if(state == ApplicationManager.APPLICATION_STATE_ACTIVE_FOCUSSED)
 *               {
 *                   //application is active and has focus 
 *               }
 *               else if(ApplicationManager.APPLICATION_STATE_ACTIVE_UNFOCUSSED)
 *               {
 *                   //application is active but not in focus state.
 *               }
 *               .
 *               .
 *               .
 *           }
 *           
 *           function appReceiveMessageHandler(message)
 *           {
 *               if(message != null)
 *               {
 *                   //A valid message, intepret and take action ...
 *               }
 *           }
 *      </pre>
 */
	var ApplicationManager = (function(){

	    var appMgrIns = {};
	    
	    appMgrIns.theObject = document.getElementById('__$NDS$_ApplicationManager');
	    try {
	        if (appMgrIns.theObject == undefined) {
	            appMgrIns.theObject = document.createElement('object');
	            appMgrIns.theObject.setAttribute('type', 'Application/NDS-JS-Ext-AppManager');
	            appMgrIns.theObject.setAttribute('width', '0');
	            appMgrIns.theObject.setAttribute('height', '0');
	            appMgrIns.theObject.setAttribute('onApplicationStateChange', 'ApplicationManager.appStateChange();');
	            appMgrIns.theObject.setAttribute('onReceiveMessage', 'ApplicationManager.appReceiveMessage();');
	            appMgrIns.theObject.id = '__$NDS$_ApplicationManager';
	            document.body.appendChild(appMgrIns.theObject);
	        }
	    } 
	    catch (e)
		{
	        /*alert("Appmanager app creation error : " + e.message );*/
	    }
    
	    /**
	     * The constant to identify the Active Focussed state
	     * In this state the application receives all events, and is Visible
	     * and is in Focus now.
	     * @constant
	     * @memberOf ApplicationManager
	     * @name APPLICATION_STATE_ACTIVE_FOCUSSED
	     */
	    appMgrIns.APPLICATION_STATE_ACTIVE_FOCUSSED = null;
	    
	    /**
	     * The constant to identify the Active Unfocussed state.In this state
	     * the application receives all events, Visible and is Not in Focus now.
	     * @constant
	     * @memberOf ApplicationManager
	     * @name APPLICATION_STATE_ACTIVE_UNFOCUSSED
	     */
	    appMgrIns.APPLICATION_STATE_ACTIVE_UNFOCUSSED = null;
		
	    /**
	     * The constant to identify the Hidden state. In this state application
	     * is not visible.
	     * @constant
	     * @memberOf ApplicationManager
	     * @name APPLICATION_STATE_HIDDEN
	     */
	    appMgrIns.APPLICATION_STATE_HIDDEN = null;
		
	    /**
	     * The constant to identify the Stopped state.
	     * @constant
	     * @memberOf ApplicationManager
	     * @name APPLICATION_STATE_STOPPED
	     */
	    appMgrIns.APPLICATION_STATE_STOPPED = null;
	    
	    /**
	     * Specifies an event handler function to be executed when the status of
	     * the application changes. <br> 
	     * This function will be passed an application state.
	     * @event
	     * @memberOf ApplicationManager
	     * @name onApplicationStateChange
	     * @description
	     * <p>Usage:<br>
	     * function ApplicationStateChangeHandler(application_state) <br>
	     * { <br>
	     *  	// Code to handle application status change goes here <br>
	     * }</p>
	     */  
	    appMgrIns.onApplicationStateChange = null;
	    
	    appMgrIns.appStateChange = function(){
	        if (appMgrIns.onApplicationStateChange != null) {
		        var appManagerObj = getappManagerObj();
	            var appInstance = appManagerObj.getApplication();
	            appMgrIns.onApplicationStateChange(appInstance.getState());
	        }
	    }
		
	    /**
	     * Specifies an event handler function to be executed when an application receive
	     * a message. <br>
	     * This function will be passed an application message payload.
	     * @event
	     * @memberOf ApplicationManager
	     * @name onReceiveMessage
	     * @description
	     * <p>Usage:<br>
	     * function ApplicationHandleReceivedMessage(message)<br>
	     * { <br>
	     *  	// Code to handle received message goes here <br>
	     * }</p>
	     */    
	    appMgrIns.onReceiveMessage = null;
	    
	    appMgrIns.appReceiveMessage = function(){
	        if (appMgrIns.onReceiveMessage != null) {
				var appManagerObj = document.getElementById('__$NDS$_ApplicationManager');
	        	msg = appManagerObj.readApplicationMessageData();	
						
	            appMgrIns.onReceiveMessage(msg);
	        }
	    }
		
	    /**
	     * The method returns the Master Application instance (EPG)
	     * @function
	     * @name getMasterApp
	     * @memberOf ApplicationManager
	     * @see MasterApplication
	     */
	    appMgrIns.getMasterApp = function(){
	    /**
	     * MasterApplication is an <b>Abstract</b> class representing the master application in the system, which is normally the EPG.
	     * The application can get access to the Master application instance through the ApplicationManager::getMasterApp().
	     * The MasterApplication instance can be used for initiating a communication with master application.
	     * 
	     * @see ApplicationManager#getMasterApp
	     * @name MasterApplication
	     * @class This is an <b>Abstract</b> class that represents the Master application.
	     * 
	     *      <p><u>Sample Code:</u></p>
	     *      <pre>
	     *           var masterApp = undefined;
	     *           function appGetMasterApplicaion()
	     *           {
	     *               masterApp = ApplicationManager.getMasterApp();
	     *               if(masterApp != undefined)
	     *               {
	     *                   //sending message from master applicaion to other applicaion
	     *                   masterApp.sendMessage(" a message string");
	     *                   // getting the state of master applicaion
	     *                   state =  masterApp.getMasterAppState();
	     *               }
	     *           }
	     *           
	     *      </pre>
	     */
		 function MasterApplication(){
	        this.getAppState = function(){
	            try {
	                var appManagerObj = getappManagerObj();
	                var appInstance = appManagerObj.getApplication();
	                return appInstance.getState();     
	            } 
	            catch (e) {
	                /*alert("Error while getting the application state " + e.message);*/
	            }
	        }	
				
	    /**
	     * The method for sending a string based message to the master application.
	     * @function
	     * @memberOf MasterApplication
	     * @name sendMessage
	     * @param msg {String} -The message to be sent to Master application.
	     * @return {Boolean} - Status of the message delivery to the Message Queue.
	     *  <br>true on Success and false on failure or Permission Denied.  
	     */
	    this.sendMessage = function(msg){
	        try {
				var ret = false;
				if (msg != null ){
	                var appManagerObj = getappManagerObj();
	                var appInstance = appManagerObj.getMasterApplication();
	                msg = msg+"\0";
	                ret = appInstance.sendMessage(msg);
	                alert(msg);
				}
				return ret;
	        } 
	        catch (e) {
	            alert("Error while sending the application message" + e.message);
	        }
	    }	
				
	    /**
	     * Gets the current state of Master application.
	     * @function
	     * @memberOf MasterApplication
	     * @name getMasterAppState
	     * @return {Integer} The status of the application could be one of the following - 
	     *                   <ul>
	     *                      <li>ApplicationManager.APPLICATION_STATE_ACTIVE_FOCUSSED</li>
	     *                      <li>ApplicationManager.APPLICATION_STATE_ACTIVE_UNFOCUSSED</li>
	     *                      <li>ApplicationManager.APPLICATION_STATE_HIDDEN</li>
	     *                      <li>ApplicationManager.APPLICATION_STATE_STOPPED</li>
	     *                   </ul>             
	     */
	    this.getMasterAppState = function(){
	        try {
	            var appManagerObj = getappManagerObj();
	            var appInstance = appManagerObj.getMasterApplication();
	            return appInstance.getState();
	        } 
	        catch (e) {
	            alert("Error while getting the master application state " + e.message);
	        }
	    }		 
	 }
		 
        try {
            var masterAppInstance = new MasterApplication();            
            return masterAppInstance;
        } 
        catch (e) {
            alert("Error: " + e.message);
        }
		
    }
  //  var masterAppInstance = null;


	
    /**
     * The method returns the object representing the current application.
     * @function
     * @name getApplication
     * @memberOf ApplicationManager
     * @see Application
     */
    appMgrIns.getApplication = function(){
    
        /**
         * Provides a set of interfaces for Application state management.
         * @name Application
         * @constructor
         * @class This is an <b>Abstract</b> class that represents the running application.
         *
         *   <p><u>Sample Code:</u></p>
         *   <pre>         
         *       
         *       function appHideApplicaion()
         *       {
         *           var application = ApplicationManager.getApplication();
         *           var state = application.getAppState(); 
         *              
         *           if(state == ApplicationManager.APPLICATION_STATE_ACTIVE_FOCUSSED)
         *           {
         *              //hiding the application
         *              application.hideApp();
         *           }
         *       }
         *       
         *  </pre>
         */
        function Application(){
            /**
             * Gets the current state of the application.
             * @function
             * @memberOf Application
             * @name getAppState
             * @return {Integer} The status of the application could be one of the following - 
             *                   <ul>
             *                      <li>ApplicationManager.APPLICATION_STATE_ACTIVE_FOCUSSED</li>
             *                      <li>ApplicationManager.APPLICATION_STATE_ACTIVE_UNFOCUSSED</li>
             *                      <li>ApplicationManager.APPLICATION_STATE_HIDDEN</li>
             *                      <li>ApplicationManager.APPLICATION_STATE_STOPPED</li>
             *                   </ul>             
             */
            this.getAppState = function(){
                try {
                    var appManagerObj = getappManagerObj();
                    var appInstance = appManagerObj.getApplication();
                    return appInstance.getState();     
                } 
                catch (e) {
                    alert("Error while getting the application state " + e.message);
                }
            }
            
            /**
             * The method for requesting to hide the application.
             * @function
             * @memberOf Application
             * @name hideApp
             * @return {Boolean} Returns the success state of the call.
             *  <br>true on Success and false on failure or Permission Denied.  
             */
            this.hideApp = function(){
                try {
                    var ret = false;
                    var appManagerObj = getappManagerObj();
                    var appInstance = appManagerObj.getApplication();
                    ret = appInstance.hide();
                    return ret;
                } 
                catch (e) {
                    alert("Error: " + e.message);
                }
            }
            
            /**
             * The method for terminating the application.
             * @function
             * @memberOf Application
             * @name terminateApp
             * @return {void}
             */
            this.terminateApp = function(){
                try {
                    var appManagerObj = getappManagerObj();
                    var appInstance = appManagerObj.getApplication();
                    appInstance.terminate();
                } 
                catch (e) {
                    alert("Error while terminating the application " + e.message);
                }
            }
        }

        try {
            var AppInstance = new Application();            
            return AppInstance;
        } 
        catch (e) {
            /*alert("Error: " + e.message);*/
        }
    } /* End function getApp*/
   
   
    this.getappManagerObj = function(){
        return document.getElementById('__$NDS$_ApplicationManager');
    }
    
    this.getApplicationStateValues = function(){
        try {
            var appManagerObj = getappManagerObj();
			
            /*alert("inside getApplicationStateValues function: " );*/
			
            appMgrIns.APPLICATION_STATE_ACTIVE_FOCUSSED = appManagerObj.APPLICATION_STATE_ACTIVE_FOCUSSED;
            appMgrIns.APPLICATION_STATE_ACTIVE_UNFOCUSSED = appManagerObj.APPLICATION_STATE_ACTIVE_UNFOCUSSED;
            appMgrIns.APPLICATION_STATE_HIDDEN = appManagerObj.APPLICATION_STATE_HIDDEN;
            appMgrIns.APPLICATION_STATE_STOPPED = appManagerObj.APPLICATION_STATE_STOPPED;
            
        } 
        catch (e) {
            /*alert("Error in getApplicationStateValues function: " + e.message);*/
        }
    }
    this.getApplicationStateValues();
	
    return appMgrIns;
})();

