/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  
*  File Name           :  
*  Author              :  Steve Coul
*  Originated          :  uchai
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   CoulS  $$Date:   Nov 25 2002 09:50:24  $
*
******************************************************************************/

package com.nds.util;

/**
 * This class provides access to a real-time clock.
 * It handles time as local time and not GMT (UTC)
 * i.e. this class should only be used if the
 * time zone needs to be taken into account.
 */
public 
class Time 
{
	private byte seconds;
	private byte minutes;
	private byte hours;

	/**
	 * Construct a new object which records the time at which
	 * it was constructed.
     * It handles time as local time and not GMT (UTC)
     * i.e. this class should only be used if the
     * time zone needs to be taken into account.
	 */
	public 
	Time() 
	{
		update();
	}

	/**
	 * Modify this object to store current time. Current time comes from the
	 * platform RTC.
	 */
	public native void update();

	/**
	 * From the time recorded in this object ( either during creation, or in response
	 * to a call to <code>update</code> ), return the number of seconds.
	 *
	 * @return	seconds value.
	 */
	public 
	byte getSeconds() 
	{
		return seconds;
	}

	/**
	 * From the time recorded in this object ( either during creation, or in response
	 * to a call to <code>update</code> ), return the number of minutes.
	 *
	 * @return	minutes value.
	 */
	public 
	byte getMinutes() 
	{
		return minutes;	
	}

	/**
	 * From the time recorded in this object ( either during creation, or in response
	 * to a call to <code>update</code> ), return the number of hours.
	 *
	 * @return	hours value.
	 */
	public 
	byte getHours() 
	{
		return hours;	
	}
}

