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
//ignore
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
	        //alert("Appmanager app creation error : " + e.message );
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
	     * // Code to handle application status change goes here <br>
	     * }</p>
	     */  
	    appMgrIns.onApplicationStateChange = null;
	    
	    appMgrIns.appStateChange = function(){
	        if (appMgrIns.onApplicationStateChange != null) {
		        var appManagerObj = getappManagerObj();
	            var appInstance = appManagerObj.getApplication();
	            appMgrIns.onApplicationStateChange(appInstance.getState());
	        }
	    };
		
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
	     * // Code to handle received message goes here <br>
	     * }</p>
	     */    
	    appMgrIns.onReceiveMessage = null;
	    
	    appMgrIns.appReceiveMessage = function(){
	        if (appMgrIns.onReceiveMessage != null) {
				var appManagerObj = document.getElementById('__$NDS$_ApplicationManager');
                var msg = appManagerObj.readApplicationMessageData();			
	            appMgrIns.onReceiveMessage(msg);
	        }
	    };
		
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
	                //alert("Error while getting the application state " + e.message);
	            }
	        };
				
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
	                ret = appInstance.sendMessage(msg);
				}
				return ret;
	        } 
	        catch (e) {
	            //alert("Error while sending the application message" + e.message);
	        }
	    };
				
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
	            //alert("Error while getting the master application state " + e.message);
	        }
	    };		 
	 }
		 
        try {
            var masterAppInstance = new MasterApplication();            
            return masterAppInstance;
        } 
        catch (e) {
            //alert("Error: " + e.message);
        }
		
    };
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
                    //alert("Error while getting the application state " + e.message);
                }
            };
            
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
                    //alert("Error: " + e.message);
                }
            };
            
			/**
             * The method for setting the application bounds.
             * @function
             * @memberOf Application
             * @name setBounds
			 * @param {x,y,width,height} - params to set Application Bounds.
             * @return {Boolean} Returns the success state of the call.
             *  <br>true on Success. 
			 *	    false on failure		 
             */
			this.setActiveBounds = function(x, y, width, height){
                try {
					var ret;
					var appManagerObj = getappManagerObj();
                    var appInstance = appManagerObj.getApplication();
					ret = appInstance.setActiveBounds(x, y, width, height);
					return ret;
               } 
                catch (e) {
                    alert("Error: " + e.message);
                }
            };
			
			/**
             * The method for getting the Active application bounds.
             * @function
             * @memberOf Application
             * @name getActiveBounds
             * @return {JSON String} Returns the JSON string Obj.
             *  		 
             */
            this.getActiveBounds = function(){
                try {
					var appManagerObj = getappManagerObj();
                    var appInstance = appManagerObj.getApplication();
                    return appInstance.getActiveBounds();
					} 
                catch (e) {
                    alert("getActiveBounds Error: " + e.message);
                }
            };
			/**
             * The method for getting the Input application bounds.
             * @function
             * @memberOf Application
             * @name getInputBounds
             * @return {JSON String} Returns the JSON string Obj.
             *  		 
             */
            this.getInputBounds = function(){
                try {
					var appManagerObj = getappManagerObj();
                    var appInstance = appManagerObj.getApplication();
                    return appInstance.getInputBounds();
					} 
                catch (e) {
                    alert("getInputBounds Error: " + e.message);
                }
            };
			/**
             * The method for getting the Output application bounds.
             * @function
             * @memberOf Application
             * @name getOutputBounds
             * @return {JSON String} Returns the JSON string Obj.
             *  		 
             */
            this.getOutputBounds = function(){
                try {
					var appManagerObj = getappManagerObj();
                    var appInstance = appManagerObj.getApplication();
                    return appInstance.getOutputBounds();
					} 
                catch (e) {
                    alert("getOutputBounds Error: " + e.message);
                }
            };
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
                    //alert("Error while terminating the application " + e.message);
                }
            };
        }

        try {
            var AppInstance = new Application();            
            return AppInstance;
        } 
        catch (e) {
            //alert("Error: " + e.message);
        }
    }; /* End function getApp*/

    /**
     * This method sends an offline message. The message can be read using readOfflineMessage().  
     * The message will be in RAM till the STB powers off. Application can target the messages to a 
     * specific application with provider id and application id. Application can also send global messages 
     * by using "*" as the receiver provider id and receiver application id. In which case, any application 
     * can read this message and delete it. Sending a message with same message id will replace the 
     * existing message.  Maximum number of messages that can reside in RAM at a time and maximum
     * memory that is used for offline messages is project configurable. If the number of message 
     * exceeds the limit, older messages will be deleted to accommodate the new messages.
     * @function
     * @name sendOfflineMessage
     * @memberOf ApplicationManager
     * @param receiverProviderId {String} -The providerId of the receiver.
     * @param receiverAppId {String} -The AppId of the receiver.
     * @param messageId {String} -The Id of the offline message.
     * @param message {String} -The content of the offline message.
     * @return {Integer} - Status of the sending of message .
     *  <br>0 on Success and -1 on failure.
     */
    appMgrIns.sendOfflineMessage = function(receiverProviderId, receiverAppId, messageId, message) {
        var appManagerObj = getappManagerObj();
        return appManagerObj.sendOfflineMessage(receiverProviderId, receiverAppId, messageId, message);        	
    };

    /**
     * This method reads the offline message. The message will be read as per the messageId. 
     * Application will be able to read the message which are targeted  to them and all global 
     * messages (addressed by "*"). It cannot read other application messages. It is the applications 
     * responsibility to delete the messages after reading, else it will remain of the list until deleted 
     * or replaced by new messages . 
     * @function
     * @name readOfflineMessage
     * @memberOf ApplicationManager
     * @param messageId {String} -The Id of the offline message.
     * @return {String} -The content of the offline message.
     */
    appMgrIns.readOfflineMessage = function(messageId) {
        var appManagerObj = getappManagerObj();
        return appManagerObj.readOfflineMessage(messageId);        	
    };

    /**
     * This method deletes the offline message with messageId. 
     * @function
     * @name deleteOfflineMessage
     * @memberOf ApplicationManager
     * @param messageId {String} -The Id of the offline message.
     * @return {Integer} - Status of the deletion of message .
     *  <br>0 on Success and -1 on failure.
     */
    appMgrIns.deleteOfflineMessage = function(messageId) {
        var appManagerObj = getappManagerObj();
        return appManagerObj.deleteOfflineMessage(messageId);        	
    };
    
   this.getappManagerObj = function(){
       return document.getElementById('__$NDS$_ApplicationManager');
   };
    
    this.getApplicationStateValues = function(){
        try {
            var appManagerObj = getappManagerObj();
            appMgrIns.APPLICATION_STATE_ACTIVE_FOCUSSED = appManagerObj.APPLICATION_STATE_ACTIVE_FOCUSSED;
            appMgrIns.APPLICATION_STATE_ACTIVE_UNFOCUSSED = appManagerObj.APPLICATION_STATE_ACTIVE_UNFOCUSSED;
            appMgrIns.APPLICATION_STATE_HIDDEN = appManagerObj.APPLICATION_STATE_HIDDEN;
            appMgrIns.APPLICATION_STATE_STOPPED = appManagerObj.APPLICATION_STATE_STOPPED;
            
        } 
        catch (e) {
            //alert("Error in getApplicationStateValues function: " + e.message);
        }
    };
    this.getApplicationStateValues();
	
    return appMgrIns;
})();
//eignore
