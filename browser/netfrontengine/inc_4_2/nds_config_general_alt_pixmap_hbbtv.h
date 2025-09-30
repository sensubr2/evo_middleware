



/******************************************************************************/
/* This file will have the configurations which are enabled additionally      */
/* apart from the recommended configurations from NetFront. This is only to   */
/* enable and disable of any configuration has to be done on the config.h     */
/* file only.                                                                 */
/******************************************************************************/

#ifndef _NDS_NETFRONT_CONFIG_H
#define _NDS_NETFRONT_CONFIG_H

/* Memory Model - Alternate */
#define SLIM_CONFIG_MEMORY_ALTERNATIVE
#define SLIM_CONFIG_USE_ALT_MEMORY_PEER

/* Enabling pixmap externization */
#define STB_EXT_PIXMAP

/* HbbTV Related */
#define SLIM_CONFIG_USE_HBBTV

#endif /* _NDS_NETFRONT_CONFIG_H */

