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
 *  Task/Module Name    :  com.nds.coreepg.si.service							*
 *  File Name           :  DVBServiceCategoryImpl.java         					*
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
 *  $Revision:   1.1  $$Author:   ramarajb  $$Date:   Apr 17 2006 09:37:42  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.service;

import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.service.DVBServiceCategory;

/**
 * <p>
 * <code>DVBServiceCategoryImpl</code> is a dvb service category
 * implementation class.
 * </p>
 *
 * @see DVBServiceCategory <codeDVBServiceCategory</code> for more information.
 *
 */
public class DVBServiceCategoryImpl extends DVBServiceCategory {

	/**
	 * Broadcaster defined List of service category data memeber
	 */
	private int[] serviceGenreList;

	/**
	 * Service catetegory that need to be included or excluded while filtering services.
	 */
	private boolean exclude;

	/**
	 * match all genres in the list or atleaset one while filtering services.
	 */
	private boolean matchAll;

	/**
	 * Maximum size of service genre list.
	 */
	private static final int MAX_SERVICE_GENRE_LIST_SIZE = natGetMaxServiceGenreListSize();

	/**
	 * Default constructor.
	 */
	public DVBServiceCategoryImpl() {
		this.serviceGenreList = new int[] {0};
		this.exclude = false;
		this.matchAll = false;
	}

	/**
	 * Copy constructor.
	 */
	public DVBServiceCategoryImpl(final DVBServiceCategory category) {
		if (category != null) {
			try {
			this.serviceGenreList = ((DVBServiceCategoryImpl)category).getGenres();
			this.exclude = ((DVBServiceCategoryImpl)category).getExcludeOption();
			this.matchAll = ((DVBServiceCategoryImpl)category).getMatchAllOption();			
			} catch (DataNotAvailableException e) {
			/* Service doens't have genre info. */
			}
		}
	}

	/**
	 * DVB Service Category constructor.
	 *
	 * @param category
	 *            value of the service.
	 */
	public DVBServiceCategoryImpl(final int genre) {
		this.serviceGenreList = new int[] {genre};
		this.exclude = false;
		this.matchAll = false;
	}

	public DVBServiceCategoryImpl(final int[] genres, final boolean exclude) {
		this.serviceGenreList = genres;
		this.exclude = exclude;
		this.matchAll = false;
	}
	
	public DVBServiceCategoryImpl(final int[] genres, final boolean exclude, final boolean matchAll) {
			this.serviceGenreList = genres;
			this.exclude = exclude;
			this.matchAll = matchAll;			
		}

	public boolean getExcludeOption() {
		return this.exclude;
	}

	public boolean getMatchAllOption() {
		return this.matchAll;
	}

	/**
	 * @see ServiceCategory.
	 */
	public int getGenre() throws DataNotAvailableException {
		if((this.serviceGenreList == null) || (this.serviceGenreList.length <= 0)) {
			throw new DataNotAvailableException(0);
		}
		return this.serviceGenreList[0];
	}
	
	/**
	 * @see ServiceCategory.
	 */
	public void setGenre(final int genre) {
		this.serviceGenreList = new int[] {genre};
		this.exclude = false;
	}

	/**
	 * @see ServiceCategory.
	 */
	public int[] getGenres() throws DataNotAvailableException {
		if((this.serviceGenreList == null) || (this.serviceGenreList.length <= 0)) {
			throw new DataNotAvailableException(0);
		}
		return this.serviceGenreList;
	}

	/**
	 * @see ServiceCategory.
	 */
	public void setGenres(final int[] genres, final boolean exclude) throws IllegalArgumentException {
		if (genres == null || genres.length == 0 || genres.length > MAX_SERVICE_GENRE_LIST_SIZE) {
			throw new IllegalArgumentException();
		}

		this.serviceGenreList = genres;
		this.exclude = exclude;
	}

	/**
	 * @see ServiceCategory.
	 */
	public void setGenres(final int[] genres, final boolean exclude, final boolean matchAll) throws IllegalArgumentException {
		if (genres == null || genres.length == 0 || genres.length > MAX_SERVICE_GENRE_LIST_SIZE) {
			throw new IllegalArgumentException();
		}

		this.serviceGenreList = genres;
		this.exclude = exclude;
		this.matchAll = matchAll;		
	}

	/**
	 * Through this methos we can check all values are
	 * equal or not
	 * 
	 * @param DVBServiceCategoryImpl
	 * @return ok if both the objects are equal or not ok
	 */
	public boolean isEqualTo(final DVBServiceCategoryImpl category) {

		boolean found = false;

		if(category!=null && category.serviceGenreList.length != 0) {
			found = (this.serviceGenreList.length == category.serviceGenreList.length) &&
				(this.exclude == category.exclude) && (this.matchAll == category.matchAll);

			if(found)
			{
				for(int i=0;i<this.serviceGenreList.length;i++)
				{
					if(this.serviceGenreList[i] != category.serviceGenreList[i])
					{
						found = false;
						break;
					}
				}
			}			
		}

		return found;
	}
	

	/**
	 * Get the maximum genre list size from the native.
	 */
	 private static native int natGetMaxServiceGenreListSize();
}
