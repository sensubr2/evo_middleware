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
 *  Task/Module Name    :  com.nds.epg.recommendationengine                     *
 *  File Name           :  RecommendationException.java                         *
 *  Author              : Smitha B S                              				*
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

import com.nds.buildconfig.BuildConfig;

/**
 * RecommendationException is raised if application tries to get recommendation data
 * When there is no info available.
 */
public class RecommendationException extends Exception {

    /**
     * Exception ID
     */
    private int exceptionID;

    /**
     * RecommendationException raised when update is not available.
     */
    public static final int NO_INFO_AVAILABLE = 1;
   
      /**
     * RecommendationException raised when link is not available.
     */
    public static final int NO_LINK_AVAILABLE = 2;
	   

    /**
     * Constructs a RecommendationException object
     */
    public RecommendationException() {
        super();
    }

    public RecommendationException(final int exceptionId, final String message) {
        super(message);
        this.exceptionID = exceptionId;
    }

    public RecommendationException(final int exceptionId) {
        this.exceptionID = exceptionId;
    }

    /**
     * Gets the Exception Id of the exception that was thrown
     *
     * @return int identifier
     */
    public int getExceptionId() {
        return this.exceptionID;
    }

    /**
     * Gets the error message of the id specified
     *
     * @param exceptionID
     *            exception identifier
     *
     * @return String message
     */
    public static String getMessage(final int exceptionID) {

        String ErrMsg = null;

        if (BuildConfig.IS_DEBUG_BUILD){
            switch (exceptionID) {
            case NO_INFO_AVAILABLE:
                ErrMsg = "NO_INFO_AVAILABLE";
                break;
	    case NO_LINK_AVAILABLE:
                ErrMsg = "NO_LINK_AVAILABLE";
                break;			

            default:
                ErrMsg = "Incorrect Exception ID";
                break;
            }
        }

        return ErrMsg;
    }

}

