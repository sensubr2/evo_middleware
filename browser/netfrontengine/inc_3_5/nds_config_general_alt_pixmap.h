



/******************************************************************************/
/* This file will have the configurations which are enabled additionally      */
/* apart from the recommended configurations from NetFront. This is only to   */
/* enable and disable of any configuration has to be done on the config.h     */
/* file only.                                                                 */
/******************************************************************************/

#ifndef _NDS_NETFRONT_CONFIG_H
#define _NDS_NETFRONT_CONFIG_H

#define SLIM_CONFIG_USE_SIMPLIFIED_CHINESE

#define STB_PATCHES_NDS_PROFILE
#define SLIM_BUILDING_PEER
#define SLIM_BUILDING_LIBRARIES
#define SLIM_CONFIG_SUPPORT_ALPHA_PEER
#define SLIM_CONFIG_USE_DNSPEER

/* Evolution Specific Patches */
#define STB_PATCHES_216 /* NDC Object Finalization */
#define STB_PATCHES_216a /* NDC Object Finalization */

#define STB_PATCHES_NO_PRINTF_LIBPNG

/* Memory Model */
//#define SLIM_CONFIG_MOD_MEMORY /* TANK */
#define SLIM_CONFIG_MEMORY_ALTERNATIVE
#define SLIM_CONFIG_USE_ALT_MEMORY_PEER

/** Include a header to rename all the pngxxx functions in order to avoid conflicts with the platform's libpng*/
#define STB_PATCHES_186

/* Focus issue on page history */
#define STB_PATCHES_SET_FOCUS_EVO

/* For onchange event trigger in input box */
#define STB_PATCHES_ONCHANGE

/*To enable decoding of Turkish characters in UTF-8 charset*/
#define SLIM_CONFIG_USE_TURKISH

/* Keyboard Redraw issue fix */
#define STB_PATCHES_DRAWATONCE_FIX

/* Externalisation of pixmap */
#define STB_EXT_PIXMAP

/* Upscaling/downscaling image */
#define USE_EXT_RESIZE

/* To prevent defaut key action */
#define STB_PATCHES_CANCELED_EVENT_FIX

/** fix for OTRS 2012072510000015 - notify SLIM_BROWSER_WINSTATE_DOCSTARTLOAD and SLIM_BROWSER_WINSTATE_DOCDONELOAD when not only changing innerHtml content */
#define STB_PATCHES_WINSTATE_DOCLOAD

/* to remove safe encoding in the urls */
#define STB_PATCHES_CLEAN_URL

/* only the urls listed in Black list will be accessible, rest will be ignored - enabling/disabling the list is run time configurable */
#define STB_PATCHES_SOP_BLACK_LIST

/* to avoid history entry for location.replace */
#define STB_PATCHES_IGNORE_URL_HISTORY_INHIBIT

/* Focus history */
#define STB_PATCHES_210

/* For Setting the focused text color in the textbox */
#define STB_PATCHES_217

/* Key handling callback for unconsumed keys by Application and Engine */
#define STB_PATCHES_219a

/* NetFront 4.x related configuration */
#ifndef SII_CCCONFIG_32BIT
#define SII_CCCONFIG_32BIT
#endif

#endif /* _NDS_NETFRONT_CONFIG_H */


