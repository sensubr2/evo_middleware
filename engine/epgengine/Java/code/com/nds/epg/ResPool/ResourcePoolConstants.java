/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published, adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : NDS Core EPG Engine
 *  Task/Module Name    : Resource pool.
 *  File Name           : ResourceConstants.java
 *  Author              : Suresh G
 *  					: Ramaraj Bijur(Refactored)
 *  Originated          :
 *
 *  Description         : JAVA interface for the Resource Type Identifier.
 *******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   ajaym  $$Date:   Apr 27 2007 18:51:24  $
 ******************************************************************************/

package com.nds.epg.ResPool;

public interface ResourcePoolConstants {
	/**
	 * DUIF need to pass the below identifier as a resourcePoolID when using FEATURE_GIRGIT_1_0 .
	 */
	public static final int RESOURCE_POOL_ID_GIRGIT_1_0 = (-1);
    
	/**
	 * Identification for the screens(application screen definition) resource
	 * pool.
	 */
	public static final byte RESOURCE_POOL_ID_SCREENS = 1;

	/**
	 * Identification for the images(application bitmaps) resource pool.
	 */
	public static final byte RESOURCE_POOL_ID_IMAGES = 2;

	/**
	 * Identification for the strings(application texts) resource pool.
	 */
	public static final byte RESOURCE_POOL_ID_STRINGS = 3;

	/**
	 * Identification for the graphics(like color..) resource pool.
	 */
	public static final byte RESOURCE_POOL_ID_GRAPHICS = 4;

	/**
	 * Identification for the Global configuration resource pool.
	 */
	public static final byte RESOURCE_POOL_ID_GLBCFG = 5;

	/**
	 * Identification for the configuration resource pool.
	 */
	public static final byte RESOURCE_POOL_ID_CFG = 6;

	/**
	 * Identification for the animation schemes resource pool.
	 */
	public static final byte RESOURCE_POOL_ID_ANIMATION_SCHEMES = 7;

	/**
	 * Identification for the animation map resource pool.
	 */
	public static final byte RESOURCE_POOL_ID_ANIMATION_MAP = 8;	

	/**
	 * Identification for the URL resource pool.
	 */
	public static final byte RESOURCE_POOL_ID_URL = 9;

	/**
	 * Identification for the Styles resource pool.
	 */
	public static final byte RESOURCE_POOL_ID_STYLES = 10;

	/**
	 * DUIF need to pass the below identifier as a resourceIDType to  identify the AD Image Resource, when DUIF create a Canvas for an AD Image.
	 */
	public static final byte RESOURCE_POOL_ID_ADIMAGES = 100;
	

	/**
	 * Load the default resource pool configuration.
	 */
	public static final byte RESOURCE_POOL_LOCATION_DEFAULT = 0;

	/**
	 * Load the resource pool from the flash
	 */
	public static final byte RESOURCE_POOL_LOCATION_FLASH = 1;

	/**
	 * Load the resource pool from the DSMCC cache.
	 */
	public static final byte RESOURCE_POOL_LOCATION_DSMCC = 2;

	/**
	 * Load the resource pool from the FFS cache.
	 */
	public static final byte RESOURCE_POOL_LOCATION_FFS = 3;

    /**
	 * Constant to indicate location HTTP.
	 */
	public static final byte RESOURCE_POOL_LOCATION_HTTP = 4;

    /**
	 * Constant to indicate location DISK.
	 */
	public static final byte RESOURCE_POOL_LOCATION_DISK = 5;

    /**
	 * Constant to indicate location USB.
	 */
	public static final byte RESOURCE_POOL_LOCATION_USB = 6;

	/**
	 * Engine won't do any cache any resource pool data.
	 */
	public static final byte RESOURCE_POOL_NO_CACHE = 0;

	/**
	 * Engine will cache the resource pool data.
	 */
	public static final byte RESOURCE_POOL_DSMCC_CACHE = 1;

	/*
	 * Constant to indicate dynamic updates.
	 */
	public static final byte RESOURCE_TYPE_DYNAMIC_UPDATES = 0;

	/*
	 * Constant to indicate themes.
	 */
       public static final byte RESOURCE_TYPE_THEMES = 1;

    /*
	 * Constant to indicate Ad.
	 */
       public static final byte RESOURCE_TYPE_AD = 2;

	/*
	 * Constant to indicate serial version.
	 */
	public static final byte VERSION_TYPE_SERIAL = 0;

	/*
	 * Constant to indicate file version.
	 */
	public static final byte VERSION_TYPE_FILE = 1;

	/*
	 * Constant to indicate resource id for all images. This should be passed to getResource() to get the 
	 * image id and the corresponding image type.
	 */
    	public static final byte RESOURCE_ID_ALL_IMAGES = -1;

	public static final byte RESOURCE_ID_FULL_DATA = 0;

	/*
	 * Mask to find out whether screen resource has been loaded.
	 */
    public static final int ID_SCREENS_MASK				= 1;

	/*
	 * Mask to find out whether Image resource has been loaded.
	 */
    public static final int ID_IMAGES_MASK				= 2;

	/*
	 * Mask to find out whether String resource has been loaded.
	 */
    public static final int ID_STRINGS_MASK				= 4;

	/*
	 * Mask to find out whether Graphics resource has been loaded.
	 */
    public static final int ID_GRAPHICS_MASK				= 8;

	/*
	 * Mask to find out whether Global Configuration resource has been loaded.
	 */
    public static final int ID_GLBCFG_MASK				= 16;

	/*
	 * Mask to find out whether Configuration resource has been loaded.
	 */
    public static final int ID_CONFIG_MASK				= 32;

	/*
	 * Mask to find out whether Animation Scheme resource has been loaded.
	 */
    public static final int ID_ANIMATION_SCHEMES_MASK	= 64;

	/*
	 * Mask to find out whether Animation Map resource has been loaded.
	 */
    public static final int ID_ANIMATION_MAP_MASK		= 128;

	/*
	 * Mask to find out whether URL resource has been loaded.
	 */
    public static final int ID_URL_MASK					 = 256;

	/*
	 * Mask to find out whether Styles resource has been loaded.
	 */
	public static final int ID_STYLES_MASK 				 = 512;
	
}
