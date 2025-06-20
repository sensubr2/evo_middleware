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
 *  File Name           :  ClassificationNodeInfo.java
 *  Author              :  Basavant
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>ClassificationNodeInfo</code> provides interface to application for getting 
 * node releated information as clasification ID, node path
 * 
 * <p>
 * Application can get a list of <code>ClassificationNodeInfo</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link ClassificationIDMap#getClassificationNodes()} 
 * </p>
 */
public interface ClassificationNodeInfo {

    /**
     * Method returns the clasification ID as String.
     * 
     * @return the classification ID
     */
    public String getClassificationID();
    
    /**
     * Method returns the navigation path of the node from root as string.
     * 
     * @return the nodePath
     */
    public String getPathName();
    
    /**
     * Method returns the seperated list of parentIds for the node from the root as string.
     * 
     * @return the nodeIdPath
     */
    public String getIDPath();
}
//[FEATURE_RICH_METADATA_END]//

