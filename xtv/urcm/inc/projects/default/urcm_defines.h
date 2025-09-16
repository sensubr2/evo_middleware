#ifndef __URCM_DEFINES_H__
#define __URCM_DEFINES_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "urcm_rcm.h"

#define DISK_BOOKING_CHECK_MASK  (DISK_MODE_MASK(E_XDEL_MODE_WARN) | DISK_MODE_MASK(E_XDEL_MODE_MANUAL))

/* As per product, overlap reminder are not checked  */
#define CHECK_OVERLAP_REMINDER	FALSE


#ifdef __cplusplus
}
#endif

#endif /* !__URCM_DEFINES_H__ */




