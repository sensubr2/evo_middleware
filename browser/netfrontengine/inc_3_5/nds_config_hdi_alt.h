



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
#define STB_PATCHES_NO_PRINTF_LIBPNG
#define SLIM_CONFIG_USE_DRAWATONCE
#define EBL_USE_DRAWATONCE

/* Memory Model */
/*#define SLIM_CONFIG_MOD_MEMORY*/ /* TANK */
#define SLIM_CONFIG_MEMORY_ALTERNATIVE
#define SLIM_CONFIG_USE_ALT_MEMORY_PEER

/* NetFront 4.x related configuration */
#ifndef SII_CCCONFIG_32BIT
#define SII_CCCONFIG_32BIT
#endif

/* Only for HDI Targets */
#define SLIM_WWWPIXMAP_SCANLINEALIGN 2

#endif /* _NDS_NETFRONT_CONFIG_H */


