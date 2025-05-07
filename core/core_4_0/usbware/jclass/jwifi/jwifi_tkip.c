/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_tkip.h"

typedef __PACKED_PRE__ struct iv_control_s {
    __PACKED_PRE__ union
    {
	__PACKED_PRE__ struct {
	    uint8_t	rc0;
	    uint8_t	rc1;
	    uint8_t	rc2;
	    uint8_t	b;
	    
#define IV_CONTROL_BYTE_RSV		0x1f /* 00011111 */
#define IV_CONTROL_BYTE_EXT_IV		0x20 /* 00100000 */
#define IV_CONTROL_BYTE_KEY_ID		0xc0 /* 11000000 */

	} __PACKED_POST__	field;

	uint32_t		word;
    } __PACKED_POST__		iv16;

    uint32_t			iv32;
} __PACKED_POST__ iv_control_t;

void jwifi_tkip_init(uint8_t key_id, uint8_t *tsc, uint32_t *iv16, 
    uint32_t *iv32)
{
    iv_control_t tkip_iv;

    j_memset(&tkip_iv, 0, sizeof(iv_control_t));
    
    tkip_iv.iv16.field.rc0 = *(tsc + 1);	
    tkip_iv.iv16.field.rc1 = (tkip_iv.iv16.field.rc0 | 0x20) & 0x7f;
    tkip_iv.iv16.field.rc2 = *tsc;
    
    __SF8((uint8_t *)&tkip_iv.iv16.field.b, IV_CONTROL_BYTE_EXT_IV, 1);
    __SF8((uint8_t *)&tkip_iv.iv16.field.b, IV_CONTROL_BYTE_KEY_ID, key_id);
    
    j_memcpy((void *)&tkip_iv.iv32, (tsc + 2), 4);

    *iv16 = tkip_iv.iv16.word;
    *iv32 = tkip_iv.iv32;
}

