/* ******************************************************************************
 *           Copyright (c) 2006       : Cisco Video Technology             		*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  StreamFollowMeInfo.java    							*
 *  Author              :  Surendra Singh	                                   	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Stream Follow Me information	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.stream;

/**
 * <code>StreamFollowMeInfo</code> interface provides Stream Follow Me
 * Information.
 *
 * @see StreamManager#getStreamFollowMeInfo(com.nds.epg.appbase.Locator)
 **/
public interface StreamFollowMeInfo {

	/**
	 * Method to check follow Me Initiated for requested Service Locator.
	 *
	 * @return true if initiated else false.
	 */
	public boolean isFollowMeInitiated();

	/**
	 * Method to get Follow Me Position for requested Service
	 * locator.Application shall check first if follow me initiated for
	 * requested Service Locator then use this method to get Follow Me Position.
	 *
	 * @return the position in milli seconds from the beginning
	 * 
	 * @throws StreamException
	 *             when unable to get the stream Follow Me position.
	 */
	public int getFollowMePosition() throws StreamException;
}
