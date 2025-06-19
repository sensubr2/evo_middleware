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
*  File Name           :  SIMonitoringListener.java
*  Author              :  ravichandranr
*  Originated          :
*  Description         :  Interface to deal with SIMonitoring module
*
******************************************************************************/

package com.nds.epg.system;

/** 
*<p>SIMonitoringListener is responsible for managing the SI Monitoring 
*related notification<p>This interface must be installed by  
*<CODE>SystemMannager</CODE></p>
*<p>The following sample code shows that how to use the SIMonitoringlistener </p>
*<pre>
* import com.nds.core.*;
* import com.nds.epg.system.SIMonitoringListener;
* import com.nds.core.FeatureNotSupportedException;
* 
* public class ExampleSIMonitoringhandle extends CoreApp implements SIMonitoringListener
* {
* 	
*   public void start()
* 	{
* 	 	SystemManager::getInstance().registerSIMonitoringlistener(this);
* 		 
*	}	
*   public void stop()
*	{
*		SystemManager::getInstance().deRegisterSIMonitoringlistener(this);
*		
*	}
*	public void SIMonitoringStatusChanged(byte status)
*	{
*		if (status == SIMonitoringListener.SI_MONITORING_TIMER_EXPIRED )
*		{
*			System.out.print("Notify: SIMonitoring timer expired");
*		}
*	}  
* }
* </pre>
* <p> Listener of SIMonitoring is an asynchronous notifications </p> 
*/ 

public interface SIMonitoringListener
{
	/** SI Monitoring timer has expired  
	 * <p>Constant value of SI_MONITORING_TIMER_EXPIRED=
	 * {@value #SI_MONITORING_TIMER_EXPIRED}.<p> 
	 */
	public static final byte SI_MONITORING_TIMER_EXPIRED = 1;
	
	/** This method is invoked to notify whenever the SI Monitoring 
	 * status has been changed .<p>SI Monitoring status can be changed
	 * If SIMonitoring timer has expired. 
	 * <p>
	 * @param status - refers the value as follows
	 * <p>SI_MONITORING_TIMER_EXPIRED-The SIMonitoring timer expired
	 **/ 
	public void siMonitoringStatusChanged(byte status);
}



