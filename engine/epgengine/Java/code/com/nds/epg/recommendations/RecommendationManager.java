/* ******************************************************************************
 *           Copyright (c) 2019       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Recommendations                                       *
 *  Task/Module Name    :  com.nds.epg.recommendations                           *
 *  File Name           :  RecommendationManager.java                           *
 *  Author              :  Smitha B S                                                     *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with one way recommendation        *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.recommendations;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_ONEWAY_RECOMMENDATIONS_START]//
import com.nds.core.epg.recommendations.RecommendationManagerImpl;
//[FEATURE_ONEWAY_RECOMMENDATIONS_END]//
import com.nds.epg.recommendations.SwimlaneList;

/**
 * <p>
 * <code>RecommendationManager</code> is the singleton class for managing the EPG
 * recommendations.
 * </p>
 *
 * <p>
 * <code>RecommendationManager</code> will provide the functionality to access the recommendation
 * and promotions data to be displayed.
 * <p>
  * <p>
 * The recommendations are curated as rows with similar content recommendations/ promotions 
 * in a single row with posters tiled horizontally is called Swimlanes.
 * <p>
 */
public abstract class RecommendationManager
{
    /**
     * Private static instance of the RecommendationManager.
     */
    private static RecommendationManager _Instance = null;

    public static final boolean featureEnabled = true;

    /**
     * Method returns Singleton RecommendationManager handle for the application.
     *
     * @return an Instance of the RecommendationManager.
     */

     public static RecommendationManager getInstance() {
//[FEATURE_ONEWAY_RECOMMENDATIONS_START]//  
    	 if(featureEnabled) {
                if (_Instance == null) {
                    _Instance = new RecommendationManagerImpl();
                }
                return _Instance;
            }
         else
//[FEATURE_ONEWAY_RECOMMENDATIONS_END]//	 
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_ONEWAY_RECOMMENDATIONS);
            }
        }


    /**
     * This method returns list of possible Swimlanes with recommendation data.
     * Method returns the Swimlane List objects, which contains the list of swimlane
     * items which represent the rows of data.
     *
     * @return SwimlaneList
     *                  List of recommendation data and information. 
     * @throws RecommendationException
     *                  thrown if we are not able to recommendation List.
     */
    public abstract SwimlaneList getSwimlaneList() throws RecommendationException;

	/**
	 * This method gives the list of Most Viewed Genres by the user of specified
	 * input Genre filter value.
	 *
	 * @param filterGenreValue input filter Genre value
	 * @param numItems         number of output items required
	 * @return Genre values as byte array
	 *
	 * @throws RecommendationException If the most viewed genres are not present or
	 *                                 unable to get
	 *
	 */
	public abstract byte[] getMostViewedGenres(int filterGenreValue, int numItems) throws RecommendationException;

	/**
	 * This method gives the list of Most Viewed Genres by the user of specified
	 * input Genre filter value.
	 *
	 * @param filterGenreValue        input filter Genre value
	 * @param numItems                number of output items required
	 * @param includeFilterGenreValue Whether to include the first param genre value
	 *                                or not. Note that the value 'true' is same as
	 *                                above method without 3rd param
	 * @return Genre values as byte array
	 *
	 * @throws RecommendationException If the most viewed genres are not present or
	 *                                 unable to get
	 *
	 */
	public abstract byte[] getMostViewedGenres(int filterGenreValue, int numItems, boolean includeFilterGenreValue)
			throws RecommendationException;
}


