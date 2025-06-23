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
*  File Name            :  ResourceSchemaFilters.java			                 		*
*  Author               :  Pranay J                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/

package com.nds.core.epg.resourcepool;


/**
 * <CODE>ResourceSchemaFilters</CODE> defines schema filter constants for the Resources delivered by Girgit mechanism
 * and for non-Girgit specific Resources.
 *
 */
public interface ResourceSchemaFilters {

    /**
     * Filter for Girgit schema URL Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_URL_FILTER               = 0x0001;

    /**
     * Filter for Girgit schema Font Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_FONT_FILTER              = 0x0002;

    /**
     * Filter for Girgit schema Image Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_IMAGE_FILTER           = 0x0004;

    /**
     * Filter for Girgit schema String Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_STRING_FILTER            = 0x0008;

    /**
     * Filter for Girgit schema Color Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_COLOR_FILTER            = 0x0010;

    /**
     * Filter for Girgit schema Screen Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_SCREEN_FILTER            = 0x0020;

    /**
     * Filter for Girgit schema Animation Map Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_ANIMATIONMAP_FILTER      = 0x0040;

    /**
     * Filter for Girgit schema Animation Scheme Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_ANIMATIONSCHEME_FILTER   = 0x0080;

    /**
     * Filter for Girgit schema Style Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_STYLE_FILTER            = 0x0100;

    /**
     * Filter for Girgit schema Group Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_GROUP_FILTER            = 0x0400;

    /**
     * Filter for Girgit schema Context Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_CONTEXT_FILTER            = 0x0800;

    /**
     * Filter for Girgit schema Font data Resource.
     */
    public static final int RESOURCE_SCHEMA_GIRGIT_FONT_DATA_FILTER            = 0x1000;

    /**
     * Filter for Custom schema Resource.
     */
    public static final int RESOURCE_SCHEMA_CUSTOM_FILTER            = 0x8000;

    /**
     * Filter for all the Girgit & Generic schema Resources.
     */
    public static final int RESOURCE_SCHEMA_ALL_FILTER	=   0xFFFFFFFF;

    }


