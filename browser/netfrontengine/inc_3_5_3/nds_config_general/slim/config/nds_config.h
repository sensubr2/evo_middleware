
/******************************************************************************/
/* This file will have the configurations which are enabled additionally      */
/* apart from the recommended configurations from NetFront. This is only to   */
/* enable and disable of any configuration has to be done on the config.h     */
/* file only.                                                                 */
/******************************************************************************/

#ifndef _NDS_NETFRONT_CONFIG_H
#define _NDS_NETFRONT_CONFIG_H

#define STB_PATCHES_NDS_PROFILE
#define SII_CCCONFIG_32BIT
#define SLIM_BUILDING_PEER
#define SLIM_BUILDING_LIBRARIES
#define SLIM_CONFIG_SUPPORT_ALPHA_PEER
#define SLIM_CONFIG_USE_DNSPEER

#define STB_PATCHES_NO_PRINTF_LIBPNG

/* Memory Model */
#define SLIM_CONFIG_MOD_MEMORY /* TANK */

#define STB_PATCHES_228

/* Callback mechanism for key which is not handled in NF Engine & application */
#define STB_PATCHES_219a

/* onChange event trigger to input box */
#define STB_PATCHES_ONCHANGE

/** Include a header to rename all the pngxxx functions in order to avoid conflicts with the platform's libpng*/
#define STB_PATCHES_186

#endif /* !_NDS_NETFRONT_CONFIG_H */

