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
 *  File Name           :  SwimlaneItemList.java                                *
 *  Author              :  Smitha B S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for getting recommendation information     *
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
import com.nds.epg.appbase.JNI;
import com.nds.epg.recommendations.SwimlaneItemList;
import com.nds.epg.recommendations.RecommendationException;

/**
 * SwimlaneItemList is the basic list interface for list of Swimlane Item objects
 * corresponding to recommendations data.
 */
public class SwimlaneItemListImpl extends ListIteratorImpl implements SwimlaneItemList {
    
    public SwimlaneItemListImpl(int swimlaneId) throws RecommendationException {
        int status = JNI.ERROR;     
        
        final int ret[] = natCreateSwimlaneItemList(swimlaneId);

        if (null != ret && ret.length > 0) {
            for(int i = 0; i < ret.length; i++) {
                this.add(new SwimlaneItemImpl(ret[i]));
            }

            status = natGetSwimlaneItemList(swimlaneId,this.getListObjectArray(), 0, ret.length);
        }
        natDestroySwimlaneItemList(swimlaneId);
        
        if (status <= JNI.ERROR) {
                throw new RecommendationException(RecommendationException.NO_INFO_AVAILABLE);
        }
        else {
            this.setCurrentIndex(0);
        }
    }

    private static native int[] natCreateSwimlaneItemList(int swimlaneId);
    
    private static native int natGetSwimlaneItemList(int swimlaneId,Object obj[], int startIndex,int numItems);

    private static native int natDestroySwimlaneItemList(int swimlaneId);

}
//[FEATURE_ONEWAY_RECOMMENDATIONS_END]//

