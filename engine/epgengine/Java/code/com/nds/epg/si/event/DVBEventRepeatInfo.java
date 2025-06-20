/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si.event									*
 *  File Name           :  DVBEventRepeatInfo.java                   			*
 *  Author              :  Saravana												*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with repeat evt information       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/
package com.nds.epg.si.event;
 
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceLocator;


/**
 * <p>
 * <code>DVBEventRepeatInfo</code> is an interface represents the DVB event 
 * repeat information
 * </p>
 * 
 * <p>
 * <code>DVBEventRepeatInfo</code> interface provides the DVB event methods to
 * get the repeat params.
 * </p>
 */ 
public interface DVBEventRepeatInfo
{                        
	/**
	 * Method returns the event strat time in the UTC time format(number of
	 * seconds since from 01-JAN-1970).
	 * 
	 * @return the event start time.
	 */	 
	int getEventStartTime();

	/**
	 * @return the event genre.
	 */
	int getEventGenre();

	/**
	 * Method returns the event user nibble in the content descriptor(present in EIT)
	 * The return value can be either nibble1 or nibble 2 depending on the parameter.
	 * if requiredNibble=1, first user nibble will be returned
	 * requiredNibble=2, second user nibble will be returned
	 * requiredNibble=3, the whole byte(both nibbles) will be returned.
	 * @param requiredNibble
	 * @return the user nibble
	 * @throws InvalidParameterException
	 *			if requiredNibble is other than the above passed values.
	 */
	int getEventUserNibble(byte requiredNibble) throws InvalidParameterException;

	/**
	 * Method will return the Service locator corresponding to the 
	 * passed event.
	 * @return returns service locator corresponding to this event.
	 * @throws InvalidLocatorException
	 *						If service not found
	 */
	ServiceLocator  getServiceLocator() throws InvalidLocatorException;

}

