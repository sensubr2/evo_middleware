/****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  com.nds.epg.system
*  File Name           :  UserMonitoringListener.java
*  Author              :  ravichandranr
*  Originated          :
*  Description         :  Interface to deal with UserMonitoring module
*
******************************************************************************/

package com.nds.epg.system;

/** 
*<p>The UserMonitoringListener is responsible for managing the User Monitoring 
*related notification<p>This interface must be installed using 
*<CODE>SystemMannager</CODE></p>
*<p>The following sample code shows that how to use the UserMonitoringlistener </p>
*<pre>
* import com.nds.core.*;
* import com.nds.epg.system.UserMonitoringListener;
* import com.nds.core.FeatureNotSupportedException;
* 
* public class ExampleUserMonitoringhandle extends CoreApp implements UserMonitoringListener
* {
* 	
*   public void start()
* 	{
* 	 	SystemManager::getInstance().registerUserMonitoringlistener(this);
* 		 
*	}
*	
*   public void stop()
*	{
*		SystemManager::getInstance().deRegisterUserMonitoringlistener(this);
*		
*	}
*	public void userMonitoringStatusChanged(byte status)
*	{
*		switch(status)
*		{
*			case UserMonitoringListener.USER_MONITORING_TIMER_EXPIRED:
*				System.out.print("Notify: UserMonitoring timer expired");
*				break;
*			case UserMonitoringListener.USER_MONITORING_EMM_RECEIVED:
*				System.out.print("Notify: EMM has arrived");
*				break;       
*		}
*	}  
* }
* </pre>
* <p> Listener for UserMonitoring related asynchronous notifications </p> 
*/ 

public interface UserMonitoringListener
{
	/** User Monitoring timer has expired  
	 * <p>Constant value of USER_MONITORING_TIMER_EXPIRED=
	 * {@value #USER_MONITORING_TIMER_EXPIRED}.<p> 
	 */
	public static final byte USER_MONITORING_TIMER_EXPIRED = 1;
	/** New EMM has arrived      
	 * <p>Constant value of USER_MONITORING_EMM_RECEIVED=
	 * {@value #USER_MONITORING_EMM_RECEIVED}.<p> 
	 */
	public static final byte USER_MONITORING_EMM_RECEIVED  = 2;
	
	/** This method is invoked to notify that the User Monitoring 
	 * status has changed .<p>User Monitoring status can be changed any 
	 * one of the condition as follows
	 * <p> a)If the User Monitoring timer has expired
	 * <p> b)If new EMM arrived to reset the User Monitoring state 
	 * <p>
	 * @param status - refers any one of the value as follows
	 * <p>USER_MONITORING_TIMER_EXPIRED-The UserMonitoring timer expired 
	 * <p>USER_MONITORING_EMM_RECEIVED-New EMM arrived
	**/ 
	public void userMonitoringStatusChanged(byte status);
}



