//[FEATURE_CABLE_VOD_START] || [FEATURE_IP_VOD_START]//
/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  vod over Cable
*  Task/Module Name    :  com.nds.core.vod.Vod2Asset class
*  File Name           :  Asset.java
*  Author              :  Senapathy T
*  Originated          :  Senapahty T,  Nov 5, 2007
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

package com.nds.core.vod;

/**
 * To support VOD2 Metadata structures, Asset class is exteded as Vod2asset
 *
 */
public class Vod2Asset extends Asset{

    /**
     * Represents the content is of type Movie
     */
    public static final int CONTENT_TYPE_MOVIE = 0;

    /**
     * Represents the content is of type Trailer
     */
    public static final int CONTENT_TYPE_TRAILER = 2;

    /**
     * Denotes that the Conditional Access Mode for selected asset is ENCRYPTED
     */
    public static final int CA_MODE_ENCRYPTED = 0;

    /**
     * Denotes that the Conditional Access Mode for selected asset is CLEAR
     */
    public static final int CA_MODE_CLEAR = 1;


    private byte[] FECM;
    private String offeringID;
    private String serviceName;
    private int conditionalAccessMode;
    private int contentType;
    private long groupID;

    public Vod2Asset()
    {
        this.FECM = null;
        this.offeringID = null;
        this.serviceName = null;
        this.groupID = 0;
        this.contentType = CONTENT_TYPE_MOVIE;
        this.conditionalAccessMode = CA_MODE_ENCRYPTED;
    }
    


    /**
     * Sets the asset ID for current asset.
     *
     * Note: This method is added to support Cable VoD application that uses VOD-2 Metadata structures.
     *       This asset ID should not be accessed by the application directly.
     * @param assetID - An asset ID string.
     *
     */
    public void setID(String assetID) 
    {
        if (assetID == null)
        {
            throw new IllegalArgumentException("Invalid String(null) Id is provided ");
        }

        this.assetID = assetID;
    }

    /**
     * Sets the 'offeringId' for current asset.
     *
     * @param offeringID valid 'offeringId' as string.
     */
    public void setOfferingID(String offeringID) 
    {
        if (offeringID == null)
        {
            throw new IllegalArgumentException("Invalid String(null) Id is provided ");
        }

        this.offeringID = offeringID;
    }

    /**
     * Sets the 'FECM' for current asset.
     *
     * @param FECM shall be a valid 'FECM' as byte[].
     */
    public void setFECM (byte[] FECM) 
    {
        if (FECM == null)
        {
            throw new IllegalArgumentException("Invalid String(null) Id is provided ");
        }

        this.FECM = FECM;
    }

    /**
     * Sets the 'serviceName' for current asset.
     *
     * @param serviceName, a valid string object.
     */
    public void setServiceName (String serviceName) 
    {
        if (serviceName == null)
        {
            throw new IllegalArgumentException("Invalid String(null) Id is provided ");
        }

        this.serviceName = serviceName;
    }

    /**
     * Sets the Conditional Access Mode property for current asset.
     *
     * @param paramCAmode Value to set for property 'CAmode'.
     */
    public void setCAMode(int conditionalAccessMode)
    {
        switch(conditionalAccessMode)
        {
            case CA_MODE_CLEAR:
			this.conditionalAccessMode = CA_MODE_CLEAR;
			break;

		    case CA_MODE_ENCRYPTED:
			this.conditionalAccessMode = CA_MODE_ENCRYPTED;
                break;

            default:
                throw new IllegalArgumentException("Invalid String(null) Id is provided ");
                //break;
        }

    }

    /**
     * Sets the content type property for current asset.
     *
     * @param contentType Value as CONTENT_TYPE_TRAILER or CONTENT_TYPE_MOVIE
     */
    public void setContentType (int contentType) 
    {
        switch(contentType)
        {
            case CONTENT_TYPE_TRAILER:
                this.contentType = CONTENT_TYPE_TRAILER;
                break;

            case CONTENT_TYPE_MOVIE :
            	this.contentType = CONTENT_TYPE_MOVIE;                
                break;
            
            default:
                throw new IllegalArgumentException("Invalid String(null) Id is provided ");
        }
    }
    /**
     * Sets the 'group ID' property for current asset.
     * groupID represents which service group the STB belongs too.
     *
     * @param groupID Value to set for property 'groupID'.
     */
    public void setGroupID(long groupID) {
        this.groupID = groupID;
    }
}
//[FEATURE_CABLE_VOD_END]//
