/********************************************************************************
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
 *  File Name           :  SwimlaneList.java                                    *
 *  Author              :  Smitha B S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for getting Swimlane information           *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:     $$Author:     $$Date:                                   $    *
 *                                                                              *
 ********************************************************************************/
//[FEATURE_ONEWAY_RECOMMENDATIONS_START]//
package com.nds.core.epg.recommendations;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.recommendations.SwimlaneList;
import com.nds.epg.recommendations.RecommendationException;
import com.nds.epg.appbase.JNI;

/**
 * SwimlaneList is the basic list interface for list of Swimlane objects
 * corresponding to recommendations data
 */
public class SwimlaneListImpl extends ListIteratorImpl implements SwimlaneList {
    
    public SwimlaneListImpl() throws RecommendationException {
        int ret = JNI.ERROR;
        int numOfSwimlanes = 0;     
        
        numOfSwimlanes = natGetNumofSwimlanes();

        if(numOfSwimlanes > 0) {
            for(int i = 0; i < numOfSwimlanes; i++) {
                this.add(new SwimlaneImpl());
            }
            ret = natGetSwimlaneList(this.getListObjectArray(), 0, numOfSwimlanes);         
        }

        if (ret <= JNI.ERROR) {
                throw new RecommendationException(RecommendationException.NO_INFO_AVAILABLE);
        }
        else {
            this.setCurrentIndex(0);
        }
    }

    private static native int natGetNumofSwimlanes();
    
    private static native int natGetSwimlaneList(Object obj[], int startIndex,int numItems);
}
//[FEATURE_ONEWAY_RECOMMENDATIONS_END]//
