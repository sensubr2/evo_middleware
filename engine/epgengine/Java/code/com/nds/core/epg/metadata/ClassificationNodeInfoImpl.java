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
 *  File Name           :  ClassificationNodeInfoImpl
 *  Author              :  Basavant
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.ClassificationNodeInfo;

public class ClassificationNodeInfoImpl implements ClassificationNodeInfo {

    private String classificationId;
    private String pathName;
    private String nodeIdPath;
    private long selfHandle;

    /*
     * Default constructor
     */
    protected ClassificationNodeInfoImpl() {
        classificationId = null;
        pathName = null;
        nodeIdPath = null;
        this.selfHandle = 0;
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.epg.metadata.ClassificationNodeInfo#getClassificationID()
     */
    public String getClassificationID()
    {
        return classificationId;
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.epg.metadata.ClassificationNodeInfo#getPathName()
     */
    public String getPathName()
    {
        return pathName;
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.epg.metadata.ClassificationNodeInfo#getIDPath()
     */
    public String getIDPath()
    {
        return nodeIdPath;
    }
}
//[FEATURE_RICH_METADATA_END]//
