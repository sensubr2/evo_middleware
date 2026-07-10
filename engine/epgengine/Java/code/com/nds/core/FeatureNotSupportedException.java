/* ***************************************************************************
 *  Copyright (c) 2019  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.core
 *  File Name           :  FeatureNotSupportedException.java
 *  Author              :  Venkata Sujith Babu
 *  Originated          :  Interface to handle the Feature not supported exception
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core;
import com.nds.buildconfig.BuildConfig;

/**
 * The <code>FeatureNotSupportedException</code> exception is thrown when the
 * Feature called is not supported.
 *
 */

public class FeatureNotSupportedException extends RuntimeException {

    /**
     * For internal usage for feature diversity. Should not be used by application.
     */
    public static final boolean featureEnabled = true;

    /**
     * This exception is thrown when some functionality is not suppsorted
     *  eg 22khz
     */

    public static final int FEATURE_UNKNOWN = 0;

    /**
     * This exception is thrown when BISS Feature not suppsorted
     */
    public static final int FEATURE_BISS = 1;

    /**
     * This exception is thrown when CAM Feature not supported
     */
    public static final int FEATURE_CAM = 2;

    /**
     * This exception is thrown when BMAIL Feature not supported
     */
    public static final int FEATURE_BMAIL = 3;

    /**
     * This exception is thrown when AZ Search Feature not supported
     */
    public static final int FEATURE_AZ_SEARCH = 4;

    /**
     * This exception is thrown when targeting is not supported.
     */
    public static final int FEATURE_DU_TARGETING = 5;

    /**
     * This exception is thrown when MOSAIC Feature not supported
     */
    public static final int FEATURE_MOSAIC = 6;

    /**
     * This exception is thrown when PSTN Callback Feature not supported
     */
    public static final int FEATURE_PSTN_CALLBACK = 7;

    /**
     * This exception is thrown when bookmarks Feature not supported.
     */
    public static final int FEATURE_BOOKMARKS = 8;

    /**
     * This exception is thrown when HDTV Feature not supported
     */
    public static final int FEATURE_HDSUPPORT = 9;

    /**
     * This exception is thrown when HDTV Feature not supported
     */
    public static final int FEATURE_NVOD = 10;

    /**
     * This exception is thrown when IP Feature not supported
     */
    public static final int FEATURE_IP_SUPPORT = 11;

    /**
     * This exception is thrown when CallerID Feature not supported
     */
    public static final int FEATURE_CALLER_ID_SUPPORT = 12;

    /**
     * This exception is thrown when Extended event information Feature not
     * supported
     */
    public static final int FEATURE_EXT_EVENT_INFO = 13;

    /**
     * This exception is thrown when VOD Feature not supported
     */
    public static final int FEATURE_VOD = 14;

    /**
     * This exception is thrown when repeat event information Feature not
     * supported
     */
    public static final int FEATURE_EVENT_REPEAT_INFO = 15;

    /**
     * This exception is thrown when Advance search Feature not supported.
     */
    public static final int FEATURE_ADVANCE_SEARCH = 16;

    /**
     * This exception is thrown when EPG Colouring Feature not supported
     */
    public static final int FEATURE_EPG_COLOURING = 17;

    /**
     * This exception is thrown when Multi Offer Feature not supported
     */
    public static final int FEATURE_MULTI_OFFER = 18;

    /**
     * This exception is thrown when XPUSH not supported
     */
    public static final int FEATURE_XPUSH = 19;

    /**
     * This exception is thrown when OPTIMIZED SERVICE LIST not supported
     */
    public static final int FEATURE_OPTIMIZED_SERVICE_LIST = 20;

    /**
     * This exception is thrown when FEATURE_VM_NATIVE_PROFILING not supported
     */
    public static final int FEATURE_VM_NATIVE_PROFILING = 21;

    /**
     * This exception is thrown when Overlay App Feature not supported
     */
    public static final int FEATURE_OVERLAY_APP = 22;

    /**
     * This exception is thrown when RCU Low Battery Notification Feature is not
     * supported.
     */
    public static final int FEATURE_RCU_LOW_BATTERY = 23;

    /**
     * This exception is thrown when Sub Title Featrue is not supported
     */
    public static final int FEATURE_ALL_SUBTITLING_SERVICES = 24;

    /**
     * This exception is thrown when FFS Featrue is not supported
     */
    public static final int FEATURE_FFS = 25;

    /**
     * This exception is thrown when Teletext Magazine Featrue is not supported.
     */
    public static final int FEATURE_TELETEXT_MAGAZINE_DECODER = 26;

    /**
     * This exception is thrown when PDL Feature not supported
     */
    public static final int FEATURE_IP_PDL = 27;

    /**
     * This exception is thrown when SOCKET Feature is not supported
     */
    public static final int FEATURE_SOCKET = 28;

    /**
     * This exception is thrown when FEATURE_DYNAMIC_CLASS_LOADING not supported
     */
    public static final int FEATURE_DYNAMIC_CLASS_LOADING = 29;

    /**
     * This exception is thrown when FEATURE_HDMI_ENABLER not supported
     */
    public static final int FEATURE_HDMI_ENABLER = 30;

    /**
     * This exception is thrown when FEATURE_EIT_CACHE_IN_FLASH not supported
     */
    public static final int FEATURE_EIT_CACHE_IN_FLASH = 31;

    /**
     * This exception is thrown when FEATURE_SI_MONITORING not supported
     */
    public static final int FEATURE_SI_MONITORING = 32;

    public static final int FEATURE_HOUSEKEEPING = 33;

    public static final int FEATURE_PASSIVE_STANDBY = 34;

    public static final int FEATURE_AMS = 35;

    /**
     * This exception is thrown when FEATURE_XTV_TWO_STEP_INIT not supported
     */
    public static final int FEATURE_XTV_TWO_STEP_INIT = 36;

    /**
     * This exception is thrown when FEATURE_PLUGGABLE_DEVICE not supported
     */
    public static final int FEATURE_PLUGGABLE_DEVICE = 37;

    public static final int FEATURE_AUTO_STANDBY = 38;

    /**
     * This exception is thrown when FEATURE_GIRGIT_1_0 is not supported
     */
    public static final int FEATURE_GIRGIT_1_0 = 39;

    /**
     * This exception is thrown when FEATURE_GIRGIT_MANAGER is not supported
     */
    public static final int FEATURE_GIRGIT_MANAGER = 40;

    /**
     * This exception is thrown when FEATURE_JAVA_REFLECTION is not supported
     */
    public static final int FEATURE_JAVA_REFLECTION = 41;

    /**
     * This exception is thrown when FEATURE_AUTO_FAVOURITES is not supported
     */
    public static final int FEATURE_AUTO_FAVOURITES = 42;

    /**
     * This exception is thrown when FEATURE_AUTO_FAVOURITES is not supported
     */
    public static final int FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT = 43;

    /**
     * This exception is thrown when FEATURE_SELECT_NETWORK_INTERFACE not supported
     */
    public static final int FEATURE_SELECT_NETWORK_INTERFACE = 44;

    /**
     * This exception is thrown when FEATURE_PROMO_EX_SUPPORT not supported
     */
    public static final int FEATURE_PROMO_EX_SUPPORT = 45;

    /**
     * This exception is thrown when FEATURE_THERMAL_SHUTDOWN not supported
     */
    public static final int FEATURE_THERMAL_SHUTDOWN = 46;

    /**
     * This exception is thrown when FEATURE_APPSTORE not supported
     */
    public static final int FEATURE_APPSTORE = 47;

    /**
     * This exception is thrown when FEATURE_RESOURCE_POOL is not supported
     */
    public static final int FEATURE_RESOURCE_POOL = 48;

    /**
     * This exception is thrown when FEATURE_STEREOSCOPIC_3D_SUPPORT is not
     * supported
     */
    public static final int FEATURE_STEREOSCOPIC_3D_SUPPORT = 49;

    /**
     * This exception is thrown when FEATURE_EPG_ADS is not
     * supported
     */
    public static final int FEATURE_EPG_ADS = 50;

    /**
     * This exception is thrown when FEATURE_GLOBAL_SEARCH is not supported
     */
    public static final int FEATURE_GLOBAL_SEARCH = 51;
    /**
     * This exception is thrown when FEATURE_IXTV not supported
     */
    public static final int FEATURE_IXTV = 52;

    /**
     * This exception is thrown when FEATURE_RICH_METADATA is not supported
     */
    public static final int FEATURE_RICH_METADATA = 53;

    /**
     * This exception is thrown when FEATURE_METADATA_IMAGE_CACHING is not supported
     */
    public static final int FEATURE_METADATA_IMAGE_CACHING = 54;

    /**
     * This exception is thrown when FEATURE_MHSI_SUPPORT is not defined.
     */
    public static final int FEATURE_MHSI_SUPPORT = 55;

    /**
     * This exception is thrown when FEATURE_DRM_SUPPORT is not defined.
     */
    public static final int FEATURE_DRM_SUPPORT = 56;

    /**
     * This exception is thrown when FEATURE_KARAOKE is not supported.
     */
    public static final int FEATURE_KARAOKE = 57;

    /**
     * This exception is thrown when FEATURE_WISHLIST is not supported.
     */
    public static final int FEATURE_WISHLIST = 58;

    /**
     * This exception is thrown when FEATURE_HEADEND_PURCHASE_HISTORY is not
     * supported.
     */
    public static final int FEATURE_HEADEND_PURCHASE_HISTORY = 59;

    /**
     * This exception is thrown when FEATURE_FOLDER_SUPPORT is not supported.
     */
    public static final int FEATURE_FOLDER_SUPPORT = 60;
    /**
     * This exception is thrown when FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE is not supported.
     */
    public static final int FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE = 61;

    /**
     * This exception is thrown when FEATURE_APPSTORE_HTTPDOWNLOAD not supported
     */
    public static final int FEATURE_APPSTORE_HTTPDOWNLOAD = 62;

    /**
     * This exception is thrown when FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION is not supported.
     */
    public static final int FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION = 63;

    /**
     * This exception is thrown when FEATURE_CHANNEL_LOGO not supported
     */
    public static final int FEATURE_CHANNEL_LOGO = 64;
    
    /**
     * This exception is thrown when FEATURE_TIME_BASED_BLOCK is not supported.
     */
    public static final int FEATURE_TIME_BASED_BLOCK = 65;

    /**
     * This exception is thrown when FEATURE_PROXIMITY_SUPPORT is not supported.
     */
    public static final int FEATURE_PROXIMITY_SUPPORT = 66;

    /**
     * This exception is thrown when FEATURE_PERSIST_CRITICAL_ERROR is not supported.
     */
    public static final int FEATURE_PERSIST_CRITICAL_ERROR = 67;

    
    /**
     * This exception is thrown when FEATURE_MEDIA_GATEWAY_CLIENT is not supported.
     */
    public static final int FEATURE_MEDIA_GATEWAY_CLIENT = 68;
    
    /**
     * This exception is thrown when FEATURE_MEDIA_GATEWAY is not supported.
     */
    public static final int FEATURE_MEDIA_GATEWAY = 69;
    
    /**
    * This exception is thrown when FEATURE_SERVERSOCKET_SUPPORT is not supported.
     */
    public static final int FEATURE_SERVERSOCKET_SUPPORT = 70;
    
    /**
    * This exception is thrown when FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV is not supported.
     */
    public static final int FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV = 71;

    /**
    * This exception is thrown when FEATURE_VOD_PHASE3_SUPPORT is not supported.
     */
    public static final int FEATURE_VOD_PHASE3_SUPPORT = 72;
    
    /**
     * This exception is thrown when FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
     * is not supported.
     */
    public static final int FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST = 73;

    /**
    * This exception is thrown when FEATURE_IP_CMDC_CLIENT is not supported.
     */
    public static final int FEATURE_IP_CMDC_CLIENT = 74;


    public static final int FEATURE_CONTENT_PREDICTION=75;

    /**
    * This exception is thrown when FEATURE_NETFLIX_APP is not supported.
     */
    public static final int FEATURE_NETFLIX_APP = 76;

    /**
    * This exception is thrown when FEATURE_VOICE_COMMAND is not supported.
     */
    public static final int FEATURE_VOICE_COMMAND = 77;
    
    /**
     * This exception is thrown when FEATURE_INCREASE_IN_MAIN_GENRE_RANGE Feature not suppsorted
     */
    public static final int FEATURE_INCREASE_IN_MAIN_GENRE_RANGE = 78;

    /**
    * This exception is thrown when FEATURE_VOICE_ASSISTANT is not supported.
     */
    public static final int FEATURE_VOICE_ASSISTANT = 79;

        /**
    * This exception is thrown when FEATURE_ONEWAY_RECOMMENDATIONS is not supported.
     */
    public static final int FEATURE_ONEWAY_RECOMMENDATIONS = 80;

    /**
     * This exception is thrown when FEATURE_CHANNEL_SUBSCRIPTION is not supported.
     */
    public static final int FEATURE_CHANNEL_SUBSCRIPTION = 81;
    
    /**
     * This exception is thrown when FEATURE_DCSS_REPROGRAMMING is not supported.
     */
    public static final int FEATURE_DCSS_REPROGRAMMING = 82;

	/**
	 * This exception is thrown when FEATURE_PERIODIC_REBOOT is not supported.
	 */
	public static final int FEATURE_PERIODIC_REBOOT = 83;

	/**
	 * This exception is thrown when FEATURE_FP_MONITORING is not supported.
	 */
	public static final int FEATURE_FP_MONITORING = 84;

    /**
     * Exception ID
     */
    private int exceptionID;

    /**
     * Constructs a Feature not supported Exception object
     */
    public FeatureNotSupportedException() {
        super();
    }

    /**
     * Constructor which takes a message id and strings are the input.
     *
     * @param exceptionId
     * @param message
     */
    public FeatureNotSupportedException(final int exceptionId, final String message) {
        super(message);
        this.exceptionID = exceptionId;
    }

    /**
     * Constructor which takes a message id is as the input.
     *
     * @param exceptionId
     */
    public FeatureNotSupportedException(final int exceptionId) {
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

        if (BuildConfig.IS_DEBUG_BUILD) {
            switch (exceptionID) {

            case FEATURE_UNKNOWN:
                ErrMsg = "Functionity NOT Supported";
                break;
            case FEATURE_BISS:
                ErrMsg = "BISS Feature NOT Supported";
                break;

            case FEATURE_CAM:
                ErrMsg = "CAM Feature NOT Supported";
                break;

            case FEATURE_BMAIL:
                ErrMsg = "BMAIL Feature NOT Supported";
                break;

            case FEATURE_AZ_SEARCH:
                ErrMsg = "AZ Search Feature NOT Supported";
                break;

            case FEATURE_DU_TARGETING:
                ErrMsg = "Targeting Feature NOT Supported";
                break;

            case FEATURE_MOSAIC:
                ErrMsg = "MOSAIC Feature NOT Supported";
                break;

            case FEATURE_PSTN_CALLBACK:
                ErrMsg = "PSTN CALLBACK Feature NOT Supported";
                break;

            case FEATURE_BOOKMARKS:
                ErrMsg = "BOOKMARKS Feature NOT Supported";
                break;

            case FEATURE_HDSUPPORT:
                ErrMsg = "HDTV Feature NOT Supported";
                break;

            case FEATURE_NVOD:
                ErrMsg = "NVOD Feature NOT Supported";
                break;

            case FEATURE_IP_SUPPORT:
                ErrMsg = "IP Feature NOT Supported";
                break;

            case FEATURE_CALLER_ID_SUPPORT:
                ErrMsg = "CallerID Feature NOT Supported";
                break;

            case FEATURE_EPG_COLOURING:
                ErrMsg = "EPG Colouring Feature NOT Supported";
                break;

            case FEATURE_EXT_EVENT_INFO:
                ErrMsg = "Extended event Info Feature NOT Supported";
                break;

            case FEATURE_VOD:
                ErrMsg = "VOD Feature is NOT Supported";
                break;

            case FEATURE_EVENT_REPEAT_INFO:
                ErrMsg = "Event repeat info Feature NOT Supported";
                break;

            case FEATURE_ADVANCE_SEARCH:
                ErrMsg = "ADVANCE SEARCH Feature NOT Supported";
                break;

            case FEATURE_MULTI_OFFER:
                ErrMsg = "Multi Offer Feature is NOT Supported";
                break;

            case FEATURE_XPUSH:
                ErrMsg = "XPUSH Feature is NOT Supported";
                break;

            case FEATURE_OPTIMIZED_SERVICE_LIST:
                ErrMsg = "OPTIMIZED SERVICE LIST Feature is NOT Supported";
                break;

            case FEATURE_VM_NATIVE_PROFILING:
                ErrMsg = "FEATURE_VM_NATIVE_PROFILING Feature is NOT Supported";
                break;

            case FEATURE_RCU_LOW_BATTERY:
                ErrMsg = "RCU Low Battery Notification Feature is NOT Supported";
                break;

            case FEATURE_ALL_SUBTITLING_SERVICES:
                ErrMsg = "SUBTITLING SERVICES Feature is NOT Supported";
                break;

            case FEATURE_FFS:
                ErrMsg = "FFS Feature is NOT Supported";
                break;

            case FEATURE_TELETEXT_MAGAZINE_DECODER:
                ErrMsg = "TELETEXT MAGAZINE Feature is NOT Supported";
                break;

            case FEATURE_IP_PDL:
                ErrMsg = "FEATURE_IP_PDL Feature is NOT Supported";
                break;

            case FEATURE_SOCKET:
                ErrMsg = "SOCKET Feature is NOT Supported";
                break;

            case FEATURE_DYNAMIC_CLASS_LOADING:
                ErrMsg = "DYNAMIC_CLASS_LOADING Feature is NOT Supported";
                break;

            case FEATURE_HDMI_ENABLER:
                ErrMsg = "FEATURE_HDMI_ENABLER Feature is NOT Supported";
                break;

            case FEATURE_EIT_CACHE_IN_FLASH:
                ErrMsg = "EIT cache in FFS Feature NOT Supported";
                break;

            case FEATURE_SI_MONITORING:
                ErrMsg = "FEATURE_SI_MONITORING is not supported";
                break;

            case FEATURE_HOUSEKEEPING:
                ErrMsg = "FEATURE_HOUSEKEEPING Feature is NOT Supported";
                break;

            case FEATURE_PASSIVE_STANDBY:
                ErrMsg = "FEATURE_PASSIVE_STANDBY Feature is NOT supported";
                break;

            case FEATURE_AMS:
                ErrMsg = "FEATURE_AMS Feature is NOT Supported";
                break;

            case FEATURE_XTV_TWO_STEP_INIT:
                ErrMsg = "FEATURE_XTV_TWO_STEP_INIT Feature is NOT supported";
                break;

            case FEATURE_PLUGGABLE_DEVICE:
                ErrMsg = "FEATURE_PLUGGABLE_DEVICE Feature is NOT supported";
                break;

            case FEATURE_AUTO_STANDBY:
                ErrMsg = "FEATURE_AUTO_STANDBY Feature is NOT Supported";
                break;

            case FEATURE_JAVA_REFLECTION:
                ErrMsg = "FEATURE_JAVA_REFLECTION Feature is NOT Supported";
                break;

            case FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT:
                ErrMsg = "FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT Feature is NOT Supported";
                break;

            case FEATURE_GIRGIT_1_0:
                ErrMsg = "Girgit 1.0 feature is not supported";
                break;

            case FEATURE_GIRGIT_MANAGER:
                ErrMsg = "Girgit Manager feature is not supported";
                break;

            case FEATURE_AUTO_FAVOURITES:
                ErrMsg = "Auto Favourite Feature is NOT Supported";
                break;

            case FEATURE_SELECT_NETWORK_INTERFACE:
                ErrMsg = "FEATURE_SELECT_NETWORK_INTERFACE Feature is NOT Supported";
                break;

            case FEATURE_PROMO_EX_SUPPORT:
                ErrMsg = "FEATURE_PROMO_EX_SUPPORT Feature is NOT Supported";
                break;

            case FEATURE_THERMAL_SHUTDOWN:
                ErrMsg = "FEATURE_THERMAL_SHUTDOWN Feature is NOT Supported";
                break;

            case FEATURE_APPSTORE:
                ErrMsg = "FEATURE_APPSTORE Feature is NOT Supported";
                break;

            case FEATURE_RESOURCE_POOL:
                ErrMsg = "FEATURE_RESOURCE_POOL is NOT Supported";
                break;

            case FEATURE_STEREOSCOPIC_3D_SUPPORT:
                ErrMsg = "FEATURE_STEREOSCOPIC_3D_SUPPORT is NOT supported";
                break;

            case FEATURE_EPG_ADS:
                ErrMsg = "FEATURE_EPG_ADS is NOT supported";
                break;

            case FEATURE_GLOBAL_SEARCH:
                ErrMsg = "FEATURE_GLOBAL_SEARCH is NOT supported";
                break;

            case FEATURE_IXTV:
                ErrMsg = "FEATURE_IXTV Feature is NOT Supported";
                break;

            case FEATURE_RICH_METADATA:
                ErrMsg = "FEATURE_RICH_METADATA is NOT supported";
                break;

            case FEATURE_METADATA_IMAGE_CACHING:
                ErrMsg = "FEATURE_METADATA_IMAGE_CACHING is NOT supported";
                break;

            case FEATURE_MHSI_SUPPORT:
                ErrMsg = "FEATURE_MHSI_SUPPORT is NOT supported";
                break;

            case FEATURE_DRM_SUPPORT:
                ErrMsg = "FEATURE_DRM_SUPPORT is NOT supported";
                break;
                
            case FEATURE_KARAOKE:
                ErrMsg = "FEATURE_KARAOKE is NOT supported";
                break;
                
            case FEATURE_WISHLIST:
                ErrMsg = "FEATURE_WISHLIST is NOT supported";
                break;
                
            case FEATURE_HEADEND_PURCHASE_HISTORY:
                ErrMsg = "FEATURE_HEADEND_PURCHASE_HISTORY is NOT supported";
                break;
                
            case FEATURE_FOLDER_SUPPORT:
                ErrMsg = "FEATURE_FOLDER_SUPPORT is NOT supported";
                break;
                
            case FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE:
                ErrMsg = "FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE is NOT supported";
                break;
                
            case FEATURE_APPSTORE_HTTPDOWNLOAD:
                ErrMsg = "FEATURE_APPSTORE_HTTPDOWNLOAD is NOT supported";
                break;
                
            case FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION:
                ErrMsg = "FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION is NOT supported";
                break;
                
            case FEATURE_CHANNEL_LOGO:
                ErrMsg = "FEATURE_CHANNEL_LOGO is NOT supported";
                break;
                
            case FEATURE_TIME_BASED_BLOCK:
                ErrMsg = "FEATURE_TIME_BASED_BLOCK is NOT supported";
                break;

            case FEATURE_PROXIMITY_SUPPORT:
                ErrMsg = "FEATURE_PROXIMITY_SUPPORT is NOT supported";
                break;
            
            case FEATURE_PERSIST_CRITICAL_ERROR:
                ErrMsg = "FEATURE_PERSIST_CRITICAL_ERROR is NOT supported";
                break;
                        
            case FEATURE_MEDIA_GATEWAY_CLIENT:
                ErrMsg = "FEATURE_MEDIA_GATEWAY_CLIENT is NOT supported";
                break;
                
            case FEATURE_MEDIA_GATEWAY:
                ErrMsg = "FEATURE_MEDIA_GATEWAY is NOT supported";
                break;
                
            case FEATURE_SERVERSOCKET_SUPPORT:
                ErrMsg = "FEATURE_SERVERSOCKET_SUPPORT is NOT supported";
                break;

            case FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV:
                ErrMsg = "FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV os NOT supported";
                break;

            case FEATURE_VOD_PHASE3_SUPPORT:
                ErrMsg = "FEATURE_VOD_PHASE3_SUPPORT is NOT supported";
                break;
                
            case FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST:
                ErrMsg = "FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST is NOT supported";
                break;

            case FEATURE_CONTENT_PREDICTION:
                ErrMsg = "FEATURE_CONTENT_PREDICTION is NOT supported";
                break;

            case FEATURE_NETFLIX_APP:
                ErrMsg = "FEATURE_NETFLIX_APP is NOT supported";
                break;

            case FEATURE_VOICE_COMMAND:
                ErrMsg = "FEATURE_VOICE_COMMAND is NOT supported";
                break;
                
            case FEATURE_INCREASE_IN_MAIN_GENRE_RANGE:
                ErrMsg = "FEATURE_INCREASE_IN_MAIN_GENRE_RANGE is NOT supported";
                break;

            case FEATURE_VOICE_ASSISTANT:
                ErrMsg = "FEATURE_VOICE_ASSISTANT is NOT supported";
                break;

            case FEATURE_ONEWAY_RECOMMENDATIONS:
                ErrMsg = "FEATURE_ONEWAY_RECOMMENDATIONS is NOT supported";
                break;

            case FEATURE_CHANNEL_SUBSCRIPTION:
                 ErrMsg = "FEATURE_CHANNEL_SUBSCRIPTION is NOT supported";
                 break;
                 
            case FEATURE_DCSS_REPROGRAMMING:
                ErrMsg = "FEATURE_DCSS_REPROGRAMMING is NOT supported";
                break;

            case FEATURE_PERIODIC_REBOOT:
            	ErrMsg = "FEATURE_PERIODIC_REBOOT is NOT supported";
                break;

            case FEATURE_FP_MONITORING:
                ErrMsg = "FEATURE_FP_MONITORING is NOT supported";
                break;

            default:
                ErrMsg = "Incorrect Exception ID";
                break;
            }
        }
        return ErrMsg;
    } /* End switch */
}
