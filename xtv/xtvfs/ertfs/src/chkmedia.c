/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* Media check functions
*
*
*/
#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/
#include "xtvdisk.h"
#include "xtvhdwrap.h"




#define SERIAL_NUMBER_LENGHT 18		/* Originally 60 */




