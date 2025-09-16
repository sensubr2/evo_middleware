/*===========================================================================*/
/** @mainpage  meta_def_nds.h -- Meta Manager basic definitions
 *
 * This file contains definitions that are required by all files in the Meta
 * Manager, and by all files that include calls to functions in the Meta Manager.
 * 
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 12/27/04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/
#ifndef _INC_META_DEF_NDS
#define _INC_META_DEF_NDS

#include "meta_def.h"

#define META_TAG_MAX				(sizeof(META_PACKET_NUM))
#define META_CONTROL_PACKET_MAX		2560
#define META_INDEX_INFO_MAX			8

/** @defgroup enums Enumerations 
 *
 * @{
 */
enum
{
	META_FAIL_DISK_READ			= 0x300,	/*!< @brief a disk read (hardware) error		*/
	META_FAIL_DISK_WRITE,					/*!< @brief a disk write (hardware) error		*/
	META_FAIL_DISK_OUT_OF_SPACE,			/*!< @brief disk is out of space and thus could */
											/*			not be written to					*/
	META_WARN_IN_APPEND_GAP,				/*!< @brief the requested time is in the gap    */
											/*          between the beginning of the append */
											/*          and the end of the previous record  */
	META_INFO_NOT_AVAILABLE 				/*!< @brief the requested information is not    */
											/*          available (this may happen if utc   */
											/*          is requested before the actual		*/
											/*          recording begins               		*/
		/* Add more return codes above this line, as needed. */
};

/** @} 
    * End of group belonging
    */

/** @brief META_SRV_USER_COOKIE User Context parameter (aka user cookie) */
typedef XULONG META_USER_COOKIE;

#endif  /* _INC_META_DEF_NDS */
