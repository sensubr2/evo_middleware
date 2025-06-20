/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  ServiceCategory.java    								*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   ruchid  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;
import com.nds.epg.si.DataNotAvailableException;

/**
 * The Service Category is the Base class for the broadcaster service
 * catategory. The broadcaster can define their own service category definition
 * compare to the default DVB service category, in that case Application
 * responsibility to map the category as per the broadcaster specification.
 * </p>
 */
public interface ServiceCategory {

	/**
	 * This method is used to get the genre data. A service can be associated
	 * with multiple genres. But this method returns first genre in the list.
	 * 
	 * @return the integer genre value.
	 * 
	 * @throws DataNotAvailableException
	 * 				If Service doesn't contain genre information.
	 * @see #getGenres() 
	 */
	public int getGenre() throws DataNotAvailableException;

	/**
	 * This method sets the genre value to the service category object, created
	 * to be used in Service Filter. This method can be used if the category
	 * object needs to be created with only a single genre.
	 * 
	 * @param genre
	 * 			Single genre value being set to Category object. 
	 * @see #setGenres(int[], boolean)
	 */
	public void setGenre(int genre);

	/**
	 * This method returns array of genres the service is associated with.
	 * 
	 * @return the integer array of genre values.
	 * 
	 * @throws DataNotAvailableException
	 * 				If Service doesn't contain genre information.
	 * @see #getGenre() 
	 */
	public int[] getGenres() throws DataNotAvailableException;

	/**
	 * This method sets the multiple genre values to the service category
	 * object, created to be used in Service Filter.
	 * 
	 * @param genres
	 *            List of service categories that need to be filtered.
	 *
	 * @param exclude
	 *            true: Engine will omit the services which fall under categories list
	 * 					and will add rest of services in service list.
	 *            false: Engine will add the services in service list which fall under
	 *					categories list.
	 *
	 * @throws IllegalArgumentException
	 *             If category list is NULL or list size is more than 15. 
	 * @see #setGenre(int)
	 */
	public void setGenres(int[] genres, boolean exclude) throws IllegalArgumentException;
	
	/**
	 * This method sets the multiple genre values to the service category
	 * object, created to be used in Service Filter.
	 * 
	 * @param genres
	 *            List of service categories that need to be filtered.
	 *
	 * @param exclude
	 *            true: Engine will omit the services which fall under categories list
	 * 					and will add rest of services in service list.
	 *            false: Engine will add the services in service list which fall under
	 *					categories list.
	 *@param matchAll
	 *            TRUE: Engine will add the services which have all service genres matched with the list
	 *            FALSE:Engine will add the services which have atleast one service genre matched with the list

	 * @throws IllegalArgumentException
	 *             If category list is NULL or list size is more than 15. 
	 * @see #setGenre(int)
	 */
	public void setGenres(int[] genres, boolean exclude, boolean matchAll) throws IllegalArgumentException;
}
