/********************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             	*
*                                                                             	*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
*********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       	*
* without whose prior written permission its contents must not be published,  	*
* adapted or reproduced in any form or disclosed or issued to any third party.	*
*********************************************************************************
*                                                                             	*
*  Project Name         :  ResourcePool                                       	*
*  Task/Module Name     :  com.nds.core.epg.resourcepool                       	*
*  File Name            :  ResourceSchemas.java			                 		*
*  Author               :  Sujay B                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/

package com.nds.core.epg.resourcepool;


/**
 * <CODE>ResourceSchemas</CODE> defines schema identification constants for the Resources delivered by Girgit mechanism
 * and for non-Girgit specific Resources.
 *
 */
public interface ResourceSchemas {

    /**
     * Girgit schema ID for URL Resource.
     *
     * @see com.nds.core.epg.resourcepool.ResourcePool
     *
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_URL               = 0;

    /**
     * Girgit schema ID for FONT Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_FONT              = 1;

    /**
     * Girgit schema ID for Image Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_IMAGE			= 2;

    /**
     * Girgit schema ID for String Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_STRING            = 3;

    /**
     * Girgit schema ID for Color Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_COLOR            = 4;

    /**
     * Girgit schema ID for Screen Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_SCREEN            = 5;

    /**
     * Girgit schema ID for Animation Map Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_ANIMATIONMAP      = 6;

    /**
     * Girgit schema ID for Animation Scheme Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_ANIMATIONSCHEME   = 7;

    /**
     * Girgit schema ID for Style Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_STYLE            = 8;

    /**
     * Girgit schema ID for Group Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_GROUP            = 9;

    /**
     * Girgit schema ID for Context Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_CONTEXT            = 10;

    /**
     * Girgit schema ID for Font data Resource.
     */
    public static final byte RESOURCE_SCHEMA_GIRGIT_FONT_DATA            = 11;

    /**
     * Schema ID for an Abstract Resource which does not belong
     * to the girgit delivery mechanism.
     * This Schema ID should be used to store non girgit specific resources
     * in the ResourcePool.
     */
    public static final byte RESOURCE_SCHEMA_CUSTOM                 = 12;

    }

