//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  ClassificationIDMapImpl.java
 *  Author              :  Basavant
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.ClassificationIDMap;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.RequestInfo;
import com.nds.core.epg.metadata.MetadataPropertyTypeEx;

public class ClassificationIDMapImpl implements ClassificationIDMap {

    private MetadataList nodeList;
    private String classificationKey;
    private long selfHandle;

    /*
     * Default constructor
     */
    protected ClassificationIDMapImpl() {
       nodeList = null;
       classificationKey = null;
       selfHandle = 0;
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.metadata.ClassificationIDMap#getClassificationKey()
     */
    public String getClassificationKey() {
        return this.classificationKey;
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.metadata.ClassificationIDMap#getClassificationNodes()
     */
    public MetadataList getClassificationNodes() throws MetadataException {
        if (this.nodeList == null) {
            // List is not created yet. Hence create it now.
            this.nodeList = new MetadataListImpl(
                MetadataPropertyTypeEx.PROPERTY_CLASSIFICATION_NODE,
                this.selfHandle, 0 , RequestInfo.CLASSIFICATION_ID_LOOKUP);
        }
        return this.nodeList;
    }
}
//[FEATURE_RICH_METADATA_END]//
