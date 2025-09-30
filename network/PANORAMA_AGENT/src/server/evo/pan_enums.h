
#ifndef PAN_ENUMS_H
#define PAN_ENUMS_H
#include "libpan.h"

/* PAN_PARAM_E_LNB_SETTINGS_INPUT_SOURCE values */
#define PAN_ENUM_LNB_SETTINGS_INPUT_SOURCE_LNB                       ((PAN_ENUM)1U)
#define PAN_ENUM_LNB_SETTINGS_INPUT_SOURCE_SatCR                     ((PAN_ENUM)2U)

/* PAN_PARAM_E_USER_USER_HOH_SUBTITLES values */
#define PAN_ENUM_USER_USER_HOH_SUBTITLES_standard                    ((PAN_ENUM)3U)
#define PAN_ENUM_USER_USER_HOH_SUBTITLES_HOH                         ((PAN_ENUM)4U)

/* PAN_PARAM_E_LNB_SETTINGS_LOW_SWITCHING_MODE values */
#define PAN_ENUM_LNB_SETTINGS_LOW_SWITCHING_MODE_Tone                ((PAN_ENUM)5U)
#define PAN_ENUM_LNB_SETTINGS_LOW_SWITCHING_MODE_None                ((PAN_ENUM)6U)

/* PAN_PARAM_E_LNB_SETTINGS_LOW_BAND_SELECTION values */
#define PAN_ENUM_LNB_SETTINGS_LOW_BAND_SELECTION_TypeA               ((PAN_ENUM)7U)
#define PAN_ENUM_LNB_SETTINGS_LOW_BAND_SELECTION_TypeB               ((PAN_ENUM)8U)
#define PAN_ENUM_LNB_SETTINGS_LOW_BAND_SELECTION_UserA               ((PAN_ENUM)9U)
#define PAN_ENUM_LNB_SETTINGS_LOW_BAND_SELECTION_UserB               ((PAN_ENUM)10U)
#define PAN_ENUM_LNB_SETTINGS_LOW_BAND_SELECTION_UserFrequency       ((PAN_ENUM)11U)
#define PAN_ENUM_LNB_SETTINGS_LOW_BAND_SELECTION_Not_Applicable      ((PAN_ENUM)12U)

/* PAN_PARAM_E_EPG_ASSETS_VIEW_LIBRARY values */
#define PAN_ENUM_EPG_ASSETS_VIEW_LIBRARY_Mosaic                      ((PAN_ENUM)13U)
#define PAN_ENUM_EPG_ASSETS_VIEW_LIBRARY_List                        ((PAN_ENUM)14U)

/* PAN_PARAM_E_LNB_SETTINGS_TYPE values */
#define PAN_ENUM_LNB_SETTINGS_TYPE_SingleBand                        ((PAN_ENUM)15U)
#define PAN_ENUM_LNB_SETTINGS_TYPE_Universal                         ((PAN_ENUM)16U)
#define PAN_ENUM_LNB_SETTINGS_TYPE_SatCR                             ((PAN_ENUM)17U)

/* PAN_PARAM_E_STATUS values */
#define PAN_ENUM_STATUS_Not_Ready                                    ((PAN_ENUM)18U)
#define PAN_ENUM_STATUS_Unavailable                                  ((PAN_ENUM)19U)
#define PAN_ENUM_STATUS_Ready                                        ((PAN_ENUM)20U)
#define PAN_ENUM_STATUS_Migration                                    ((PAN_ENUM)21U)
#define PAN_ENUM_STATUS_Digibox                                      ((PAN_ENUM)22U)

/* PAN_PARAM_E_USER_USER_CHANNEL_LINEUP_FILTER values */
#define PAN_ENUM_USER_USER_CHANNEL_LINEUP_FILTER_off                 ((PAN_ENUM)23U)
#define PAN_ENUM_USER_USER_CHANNEL_LINEUP_FILTER_Favorites           ((PAN_ENUM)24U)
#define PAN_ENUM_USER_USER_CHANNEL_LINEUP_FILTER_Subscribed          ((PAN_ENUM)25U)

/* PAN_PARAM_E_PVR_SETTINGS_SERIES_BOOKING values */
#define PAN_ENUM_PVR_SETTINGS_SERIES_BOOKING_Single_Channel          ((PAN_ENUM)26U)
#define PAN_ENUM_PVR_SETTINGS_SERIES_BOOKING_Across_Channels         ((PAN_ENUM)27U)

/* PAN_PARAM_E_EPG_TV_GUIDE_BACKGROUND values */
#define PAN_ENUM_EPG_TV_GUIDE_BACKGROUND_Overlay_Video               ((PAN_ENUM)28U)
#define PAN_ENUM_EPG_TV_GUIDE_BACKGROUND_Full_Screen_With_MiniTV     ((PAN_ENUM)29U)

/* PAN_PARAM_E_PAN_DeviceStatus values */
#define PAN_ENUM_PAN_DeviceStatus_Up                                 ((PAN_ENUM)30U)
#define PAN_ENUM_PAN_DeviceStatus_Initializing                       ((PAN_ENUM)31U)
#define PAN_ENUM_PAN_DeviceStatus_Error                              ((PAN_ENUM)32U)
#define PAN_ENUM_PAN_DeviceStatus_Disabled                           ((PAN_ENUM)33U)

/* PAN_PARAM_E_X_NDS_COM_LAST_SWDL_STATUS values */
#define PAN_ENUM_X_NDS_COM_LAST_SWDL_STATUS_None                     ((PAN_ENUM)34U)
#define PAN_ENUM_X_NDS_COM_LAST_SWDL_STATUS_Success                  ((PAN_ENUM)35U)
#define PAN_ENUM_X_NDS_COM_LAST_SWDL_STATUS_Fail                     ((PAN_ENUM)36U)

/* PAN_PARAM_E_USER_USER_DEFAULT_STBY_MODE values */
#define PAN_ENUM_USER_USER_DEFAULT_STBY_MODE_active                  ((PAN_ENUM)37U)
#define PAN_ENUM_USER_USER_DEFAULT_STBY_MODE_suspend                 ((PAN_ENUM)38U)
#define PAN_ENUM_USER_USER_DEFAULT_STBY_MODE_off                     ((PAN_ENUM)39U)
#define PAN_ENUM_USER_USER_DEFAULT_STBY_MODE_suspend_cm_on           ((PAN_ENUM)40U)
#define PAN_ENUM_USER_USER_DEFAULT_STBY_MODE_off_cm_on               ((PAN_ENUM)41U)

/* PAN_PARAM_E_LNB_SETTINGS_HIGH_BAND_SELECTION values */
#define PAN_ENUM_LNB_SETTINGS_HIGH_BAND_SELECTION_TypeA              ((PAN_ENUM)42U)
#define PAN_ENUM_LNB_SETTINGS_HIGH_BAND_SELECTION_TypeB              ((PAN_ENUM)43U)
#define PAN_ENUM_LNB_SETTINGS_HIGH_BAND_SELECTION_UserA              ((PAN_ENUM)44U)
#define PAN_ENUM_LNB_SETTINGS_HIGH_BAND_SELECTION_UserB              ((PAN_ENUM)45U)
#define PAN_ENUM_LNB_SETTINGS_HIGH_BAND_SELECTION_UserFrequency      ((PAN_ENUM)46U)
#define PAN_ENUM_LNB_SETTINGS_HIGH_BAND_SELECTION_Not_Applicable     ((PAN_ENUM)47U)

/* PAN_PARAM_E_EPG_ASSETS_VIEW_STORE values */
#define PAN_ENUM_EPG_ASSETS_VIEW_STORE_Mosaic                        ((PAN_ENUM)48U)
#define PAN_ENUM_EPG_ASSETS_VIEW_STORE_List                          ((PAN_ENUM)49U)
    

#endif


