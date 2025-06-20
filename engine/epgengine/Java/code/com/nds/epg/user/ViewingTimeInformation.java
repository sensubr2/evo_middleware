/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.epg.user                 					*
 *  File Name           :  ViewingTimeInformation.java	     	        		*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.user;

/**
 * <p>
 * <code>ViewingTimeInformation</code> Interface gives the information about
 * Viewing Time Information.
 * </p>
 */
public interface ViewingTimeInformation {

	/**
	 * Method gets the Viewing Start Time.
	 *
	 * @return Viewing Start time. The start time in hours:minute format, e.g:
	 *         9:30 PM should be represented by the string "2130"
	 */
	public String getStartTime();

	/**
	 * Method sets the Viewing Start Time.
	 *
	 * @param time
	 *            The start time in hours:minute format, e.g: 9:30 PM should be
	 *            represented by the string "2130"
	 * @throws NullPointerException
	 *             if time is null.
	 */
	public void setStartTime(String time) throws NullPointerException;

	/**
	 * Method gets the Viewing Duration.
	 *
	 * @return Viewing Duration in minutes.
	 *
	 * @throws
	 */
	public int getDuration();

	/**
	 * Method sets the Viewing Duration.
	 *
	 * @param viewingDuration
	 *            Viewing Duration in minutes.
	 *
	 *
	 * @throws IllegalArgumentException
	 *             if duration is less than 0.
	 */
	public void setDuration(int duration) throws IllegalArgumentException;
}
