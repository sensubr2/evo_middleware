/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jrt_usb.h"
#include "jrt_reg_access.h"
#include "jwifi_bss_table.h"
#include "jrt_adapter.h"
#include "jrt_mlme.h"
#include "jrt_rx.h"
#include "jrt_init.h"

#define FIRMWARE_IMAGE_BASE	0x800

/* Register set pair for initialzation register set definition */

typedef struct jwifi_reg_pair {
    uint32_t	reg;
    uint32_t	value;
} jwifi_reg_pair_t;

typedef struct jwifi_bbp_reg_pair {
    uint8_t	reg;
    uint8_t	value;
} jwifi_bbp_reg_pair_t;

/* MAC_CSR12: Manual power control / status register (merge CSR20 & PWRCSR1) */
#define JWIFI_MAC_CSR12_CUR_PWR_STATE	0x00000001UL
#define JWIFI_MAC_CSR12_PUT_TO_SLEEP	0x00000002UL
#define JWIFI_MAC_CSR12_FORCE_WAKEUP	0x00000004UL
#define JWIFI_MAC_CSR12_BBP_RF_STATUS	0x00000008UL
#define JWIFI_MAC_CSR12_RSV		0xfffffff0UL
typedef uint32_t jwifi_mac_csr12_t;

/* EEPROM Version */
#define JWIFI_EEPROM_VER_FAE_RN		0x00ff 
#define JWIFI_EEPROM_VER_VERSION	0xff00 
typedef uint16_t jwifi_eeprom_version_t;

/* EEPROM Led */
#define JWIFI_EEPROM_LED_PLR_RDY_G		0x0001 
#define JWIFI_EEPROM_LED_PLR_RDY_A		0x0002 
#define JWIFI_EEPROM_LED_PLR_ACT		0x0004 
#define JWIFI_EEPROM_LED_PLR_GPIO0		0x0008 
#define JWIFI_EEPROM_LED_PLR_GPIO1		0x0010 
#define JWIFI_EEPROM_LED_PLR_GPIO2		0x0020 
#define JWIFI_EEPROM_LED_PLR_GPIO3		0x0040 
#define JWIFI_EEPROM_LED_PLR_GPIO4		0x0080 
#define JWIFI_EEPROM_LED_MODE			0x1f00 
#define JWIFI_EEPROM_LED_RSV			0xe000 
typedef uint16_t jwifi_eeprom_led_t;

static uint8_t jrt_firmware[] = {
    0x02, 0x13, 0x25, 0x12, 0x10, 0xd9, 0x02, 0x12,
    0x58, 0x02, 0x13, 0x58, 0x02, 0x13, 0x5a, 0xc0, 
    0xd0, 0x75, 0xd0, 0x18, 0x12, 0x13, 0x5c, 0xd0,
    0xd0, 0x22, 0x02, 0x14, 0x5c, 0x02, 0x14, 0xe7, 
    0xed, 0x4c, 0x70, 0x44, 0x90, 0x01, 0xa8, 0x74, 
    0x80, 0xf0, 0xef, 0x30, 0xe5, 0x07, 0xe4, 0x90, 
    0x00, 0x0f, 0xf0, 0x80, 0x2c, 0xe5, 0x40, 0x24, 
    0xc0, 0x60, 0x13, 0x24, 0xc0, 0x60, 0x16, 0x24, 
    0xc0, 0x60, 0x19, 0x24, 0xc0, 0x70, 0x1a, 0xe4, 
    0x90, 0x00, 0x0b, 0xf0, 0x80, 0x13, 0xe4, 0x90, 
    0x00, 0x13, 0xf0, 0x80, 0x0c, 0xe4, 0x90, 0x00, 
    0x1b, 0xf0, 0x80, 0x05, 0xe4, 0x90, 0x00, 0x23, 
    0xf0, 0xe4, 0x90, 0x01, 0xa8, 0xf0, 0xd3, 0x22, 
    0x90, 0x02, 0x02, 0xed, 0xf0, 0x90, 0x02, 0x01, 
    0xef, 0xf0, 0xd3, 0x22, 0xef, 0x24, 0xc0, 0x60, 
    0x1f, 0x24, 0xc0, 0x60, 0x2e, 0x24, 0xc0, 0x60, 
    0x3d, 0x24, 0xc0, 0x70, 0x53, 0x90, 0x00, 0x0b, 
    0xe0, 0x30, 0xe1, 0x02, 0xc3, 0x22, 0x90, 0x00, 
    0x09, 0xe0, 0xfe, 0x90, 0x00, 0x08, 0x80, 0x37, 
    0x90, 0x00, 0x13, 0xe0, 0x30, 0xe1, 0x02, 0xc3, 
    0x22, 0x90, 0x00, 0x11, 0xe0, 0xfe, 0x90, 0x00, 
    0x10, 0x80, 0x24, 0x90, 0x00, 0x1b, 0xe0, 0x30, 
    0xe1, 0x02, 0xc3, 0x22, 0x90, 0x00, 0x19, 0xe0, 
    0xfe, 0x90, 0x00, 0x18, 0x80, 0x11, 0x90, 0x00, 
    0x23, 0xe0, 0x30, 0xe1, 0x02, 0xc3, 0x22, 0x90, 
    0x00, 0x21, 0xe0, 0xfe, 0x90, 0x00, 0x20, 0xe0, 
    0xfd, 0xee, 0xf5, 0x37, 0xed, 0xf5, 0x38, 0xd3, 
    0x22, 0x30, 0x09, 0x20, 0x20, 0x04, 0x0b, 0x90, 
    0x02, 0x08, 0xe0, 0x54, 0x0f, 0x70, 0x03, 0x02, 
    0x12, 0x57, 0xc2, 0x09, 0x90, 0x02, 0x00, 0xe0, 
    0x44, 0x04, 0xf0, 0x74, 0x04, 0x12, 0x0c, 0x3a, 
    0xc2, 0x04, 0xc2, 0x07, 0x90, 0x02, 0x01, 0xe0, 
    0x30, 0xe0, 0x03, 0x00, 0x80, 0xf6, 0x90, 0x03, 
    0x26, 0xe0, 0x20, 0xe2, 0x03, 0x02, 0x12, 0x57, 
    0x90, 0x02, 0x08, 0xe0, 0x70, 0x1b, 0x20, 0x07, 
    0x03, 0x02, 0x12, 0x57, 0x90, 0x03, 0x12, 0xe0, 
    0x64, 0x22, 0x60, 0x03, 0x02, 0x12, 0x57, 0xd2, 
    0x09, 0xc2, 0x07, 0x74, 0x02, 0x12, 0x0c, 0x3a, 
    0x22, 0x90, 0x02, 0x03, 0xe0, 0x30, 0xe4, 0x47, 
    0x20, 0x06, 0x44, 0xe5, 0x3c, 0x60, 0x34, 0xe5, 
    0x40, 0x24, 0xc0, 0x60, 0x14, 0x24, 0xc0, 0x60, 
    0x18, 0x24, 0xc0, 0x60, 0x1c, 0x24, 0xc0, 0x70, 
    0x22, 0x90, 0x00, 0x0b, 0xe0, 0x30, 0xe1, 0x1b, 
    0x22, 0x90, 0x00, 0x13, 0xe0, 0x30, 0xe1, 0x13, 
    0x22, 0x90, 0x00, 0x1b, 0xe0, 0x30, 0xe1, 0x0b, 
    0x22, 0x90, 0x00, 0x23, 0xe0, 0x30, 0xe1, 0x03, 
    0x02, 0x12, 0x57, 0x90, 0x02, 0x03, 0x74, 0x01, 
    0xf0, 0x00, 0xe0, 0x54, 0xc0, 0xf5, 0x40, 0xe5, 
    0x40, 0x24, 0xc0, 0x60, 0x20, 0x24, 0xc0, 0x60, 
    0x30, 0x24, 0xc0, 0x60, 0x40, 0x24, 0xc0, 0x70, 
    0x56, 0x90, 0x00, 0x0b, 0xe0, 0x30, 0xe1, 0x03, 
    0x02, 0x12, 0x57, 0x90, 0x00, 0x09, 0xe0, 0xfe, 
    0x90, 0x00, 0x08, 0x80, 0x3a, 0x90, 0x00, 0x13, 
    0xe0, 0x30, 0xe1, 0x03, 0x02, 0x12, 0x57, 0x90, 
    0x00, 0x11, 0xe0, 0xfe, 0x90, 0x00, 0x10, 0x80, 
    0x26, 0x90, 0x00, 0x1b, 0xe0, 0x30, 0xe1, 0x03, 
    0x02, 0x12, 0x57, 0x90, 0x00, 0x19, 0xe0, 0xfe, 
    0x90, 0x00, 0x18, 0x80, 0x12, 0x90, 0x00, 0x23, 
    0xe0, 0x30, 0xe1, 0x03, 0x02, 0x12, 0x57, 0x90, 
    0x00, 0x21, 0xe0, 0xfe, 0x90, 0x00, 0x20, 0xe0, 
    0xfd, 0xee, 0xf5, 0x37, 0xed, 0xf5, 0x38, 0x90, 
    0x03, 0x27, 0x74, 0x82, 0xf0, 0x90, 0x02, 0x01, 
    0xe5, 0x40, 0xf0, 0x90, 0x02, 0x06, 0xe0, 0xf5, 
    0x3c, 0xc3, 0xe5, 0x38, 0x95, 0x3a, 0xe5, 0x37, 
    0x95, 0x39, 0x50, 0x21, 0xe5, 0x40, 0x44, 0x05, 
    0xff, 0xe5, 0x37, 0xa2, 0xe7, 0x13, 0xfc, 0xe5, 
    0x38, 0x13, 0xfd, 0x12, 0x10, 0x20, 0xe5, 0x3c, 
    0x30, 0xe2, 0x04, 0xd2, 0x06, 0x80, 0x02, 0xc2, 
    0x06, 0x53, 0x3c, 0x01, 0x22, 0x30, 0x0b, 0x07, 
    0xe4, 0x90, 0x02, 0x02, 0xf0, 0x80, 0x06, 0x90, 
    0x02, 0x02, 0x74, 0x20, 0xf0, 0xe5, 0x40, 0x44, 
    0x01, 0x90, 0x02, 0x01, 0xf0, 0x90, 0x02, 0x01, 
    0xe0, 0x30, 0xe0, 0x03, 0x00, 0x80, 0xf6, 0x90, 
    0x03, 0x27, 0x74, 0x02, 0xf0, 0xaf, 0x40, 0x12, 
    0x10, 0x74, 0x40, 0xa5, 0x00, 0x80, 0xf6, 0x22, 
    0x90, 0x7f, 0xf8, 0xe0, 0xb4, 0x02, 0x03, 0x12, 
    0x16, 0x38, 0x90, 0x02, 0x01, 0xe0, 0x30, 0xe0, 
    0x03, 0x00, 0x80, 0xf6, 0x90, 0x03, 0x26, 0xe0, 
    0x20, 0xe1, 0x07, 0xe5, 0x3b, 0x70, 0x03, 0x02, 
    0x13, 0x24, 0xe5, 0x3b, 0x70, 0x15, 0x90, 0x03, 
    0x24, 0xe0, 0x75, 0xf0, 0x40, 0xa4, 0xf5, 0x36, 
    0x85, 0xf0, 0x35, 0x75, 0x24, 0x83, 0x75, 0x3b, 
    0x01, 0x80, 0x03, 0x75, 0x24, 0x03, 0xd3, 0xe5, 
    0x36, 0x95, 0x3a, 0xe5, 0x35, 0x95, 0x39, 0x40, 
    0x36, 0x90, 0x02, 0x01, 0xe0, 0x30, 0xe0, 0x03, 
    0x00, 0x80, 0xf6, 0x90, 0x03, 0x27, 0xe5, 0x24, 
    0xf0, 0x90, 0x00, 0x0f, 0xe0, 0x30, 0xe1, 0x04, 
    0x30, 0x0e, 0xf6, 0x22, 0x30, 0x0b, 0x07, 0xe4, 
    0x90, 0x02, 0x02, 0xf0, 0x80, 0x06, 0x90, 0x02, 
    0x02, 0x74, 0x20, 0xf0, 0x90, 0x02, 0x01, 0x74, 
    0x21, 0xf0, 0x75, 0x24, 0x03, 0x80, 0x3d, 0xe5, 
    0x35, 0xa2, 0xe7, 0x13, 0xfe, 0xe5, 0x36, 0x13, 
    0xfd, 0xac, 0x06, 0x90, 0x02, 0x01, 0xe0, 0x30, 
    0xe0, 0x03, 0x00, 0x80, 0xf6, 0x90, 0x03, 0x27, 
    0xe5, 0x24, 0xf0, 0x90, 0x00, 0x0f, 0xe0, 0x30, 
    0xe1, 0x04, 0x30, 0x0e, 0xf6, 0x22, 0x7f, 0x25, 
    0x12, 0x10, 0x20, 0xe5, 0x36, 0xb5, 0x3a, 0x08, 
    0xe5, 0x35, 0xb5, 0x39, 0x03, 0x00, 0x80, 0x04, 
    0xe4, 0xf5, 0x3b, 0x22, 0xc3, 0xe5, 0x36, 0x95, 
    0x3a, 0xf5, 0x36, 0xe5, 0x35, 0x95, 0x39, 0xf5, 
    0x35, 0x02, 0x12, 0x96, 0x22, 0x75, 0xa8, 0x0f, 
    0x90, 0x03, 0x06, 0x74, 0x01, 0xf0, 0x90, 0x03, 
    0x07, 0xf0, 0x90, 0x03, 0x08, 0x04, 0xf0, 0x90, 
    0x03, 0x09, 0x74, 0x6c, 0xf0, 0x90, 0x03, 0x0a, 
    0x74, 0xff, 0xf0, 0x90, 0x03, 0x02, 0x74, 0x1f, 
    0xf0, 0x90, 0x03, 0x00, 0x74, 0x04, 0xf0, 0x90, 
    0x03, 0x25, 0x74, 0x31, 0xf0, 0xd2, 0xaf, 0x22, 
    0x00, 0x22, 0x00, 0x22, 0x90, 0x03, 0x05, 0xe0, 
    0x30, 0xe0, 0x0b, 0xe0, 0x44, 0x01, 0xf0, 0x30, 
    0x09, 0x02, 0xd2, 0x04, 0xc2, 0x07, 0x22, 0x8d, 
    0x24, 0xa9, 0x07, 0x90, 0x7f, 0xfc, 0xe0, 0x75, 
    0x25, 0x00, 0xf5, 0x26, 0xa3, 0xe0, 0x75, 0x27, 
    0x00, 0xf5, 0x28, 0xa3, 0xe0, 0xff, 0xa3, 0xe0, 
    0xfd, 0xe9, 0x30, 0xe5, 0x14, 0x54, 0xc0, 0x60, 
    0x05, 0x43, 0x05, 0x03, 0x80, 0x03, 0x53, 0x05, 
    0xfc, 0xef, 0x54, 0x3f, 0x44, 0x40, 0xff, 0x80, 
    0x06, 0x53, 0x07, 0x3f, 0x53, 0x05, 0xf0, 0xe5, 
    0x24, 0x30, 0xe0, 0x05, 0x43, 0x05, 0x10, 0x80, 
    0x03, 0x53, 0x05, 0xef, 0x90, 0x7f, 0xfc, 0xe5, 
    0x26, 0xf0, 0xa3, 0xe5, 0x28, 0xf0, 0xa3, 0xef, 
    0xf0, 0xa3, 0xed, 0xf0, 0x22, 0x8f, 0x24, 0xa9, 
    0x05, 0x90, 0x7f, 0xfc, 0xe0, 0x75, 0x25, 0x00, 
    0xf5, 0x26, 0xa3, 0xe0, 0x75, 0x27, 0x00, 0xf5, 
    0x28, 0xa3, 0xe0, 0xff, 0xa3, 0xe0, 0xfd, 0xe5, 
    0x24, 0x30, 0xe5, 0x0b, 0x43, 0x05, 0x0f, 0xef, 
    0x54, 0x3f, 0x44, 0x40, 0xff, 0x80, 0x06, 0x53, 
    0x05, 0xf0, 0x53, 0x07, 0x3f, 0xe9, 0x30, 0xe0, 
    0x05, 0x43, 0x05, 0x10, 0x80, 0x03, 0x53, 0x05, 
    0xef, 0x90, 0x7f, 0xfc, 0xe5, 0x26, 0xf0, 0xa3, 
    0xe5, 0x28, 0xf0, 0xa3, 0xef, 0xf0, 0xa3, 0xed, 
    0xf0, 0x22, 0x90, 0x7f, 0xfc, 0xe0, 0xf9, 0xa3, 
    0xe0, 0xfe, 0xa3, 0xe0, 0xfc, 0xa3, 0xe0, 0xfb, 
    0xef, 0x30, 0xe5, 0x0b, 0x43, 0x03, 0x0f, 0xec, 
    0x54, 0x3f, 0x44, 0x40, 0xfc, 0x80, 0x06, 0x53, 
    0x03, 0xf0, 0x53, 0x04, 0x3f, 0xed, 0x30, 0xe0, 
    0x07, 0xef, 0x54, 0xc0, 0x60, 0x07, 0x80, 0x0a, 
    0xef, 0x54, 0xc0, 0x60, 0x05, 0x43, 0x03, 0x10, 
    0x80, 0x03, 0x53, 0x03, 0xef, 0x90, 0x7f, 0xfc, 
    0xe9, 0xf0, 0xa3, 0xee, 0xf0, 0xa3, 0xec, 0xf0, 
    0xa3, 0xeb, 0xf0, 0x22, 0xe5, 0x4b, 0xfd, 0x54, 
    0x1f, 0x90, 0x7f, 0xf8, 0xf0, 0xe5, 0x4a, 0xf5, 
    0x09, 0x90, 0x30, 0x38, 0xe0, 0x90, 0x7f, 0xfc, 
    0xf0, 0x90, 0x30, 0x39, 0xe0, 0x90, 0x7f, 0xfd, 
    0xf0, 0x90, 0x30, 0x3a, 0xe0, 0x90, 0x7f, 0xfe, 
    0xf0, 0x90, 0x30, 0x3b, 0xe0, 0x90, 0x7f, 0xff, 
    0xf0, 0xed, 0x30, 0xe5, 0x0c, 0x54, 0xc0, 0x60, 
    0x0d, 0x90, 0x7f, 0xf0, 0xe5, 0x47, 0xf0, 0x80, 
    0x05, 0xe4, 0x90, 0x7f, 0xf0, 0xf0, 0x90, 0x7f, 
    0xf8, 0xe0, 0x14, 0x60, 0x08, 0x24, 0xfe, 0x60, 
    0x0d, 0x24, 0x03, 0x80, 0x12, 0xaf, 0x05, 0xad, 
    0x09, 0x12, 0x13, 0xc5, 0x80, 0x10, 0xaf, 0x05, 
    0xad, 0x09, 0x12, 0x14, 0x12, 0x80, 0x07, 0xaf, 
    0x05, 0xad, 0x09, 0x12, 0x13, 0x6f, 0x90, 0x7f, 
    0xfc, 0xe0, 0x90, 0x30, 0x38, 0xf0, 0x90, 0x7f, 
    0xfd, 0xe0, 0x90, 0x30, 0x39, 0xf0, 0x90, 0x7f, 
    0xfe, 0xe0, 0x90, 0x30, 0x3a, 0xf0, 0x90, 0x7f, 
    0xff, 0xe0, 0x90, 0x30, 0x3b, 0xf0, 0x22, 0xe5, 
    0x4b, 0x64, 0x01, 0x60, 0x03, 0x02, 0x15, 0x71, 
    0xf5, 0x4b, 0xe5, 0x44, 0x45, 0x43, 0x70, 0x03, 
    0x02, 0x15, 0xa0, 0x12, 0x0c, 0x14, 0x12, 0x0b, 
    0x86, 0x50, 0xfb, 0x90, 0x00, 0x00, 0xe0, 0xf5, 
    0x25, 0x12, 0x15, 0xb4, 0xc2, 0x92, 0xe4, 0xf5, 
    0x24, 0xe5, 0x24, 0xc3, 0x95, 0x25, 0x50, 0x49, 
    0x7e, 0x00, 0x7f, 0x4c, 0x74, 0x40, 0x25, 0x24, 
    0xf5, 0x82, 0xe4, 0x34, 0x01, 0xad, 0x82, 0xfc, 
    0x75, 0x2b, 0x02, 0x7b, 0x10, 0x12, 0x07, 0x1e, 
    0xc2, 0x93, 0x12, 0x15, 0xa1, 0x7d, 0xa0, 0x12, 
    0x15, 0xd0, 0xe5, 0x24, 0x54, 0x0f, 0x24, 0x4c, 
    0xf8, 0xe6, 0xfd, 0xaf, 0x4b, 0xae, 0x4a, 0x12, 
    0x15, 0xd8, 0x05, 0x4b, 0xe5, 0x4b, 0x70, 0x02, 
    0x05, 0x4a, 0x12, 0x0a, 0x5f, 0x05, 0x24, 0xe5, 
    0x24, 0x54, 0x0f, 0x70, 0xd5, 0xd2, 0x93, 0x80, 
    0xb0, 0xc3, 0xe5, 0x44, 0x95, 0x25, 0xf5, 0x44, 
    0xe5, 0x43, 0x94, 0x00, 0xf5, 0x43, 0x02, 0x14, 
    0xf2, 0x12, 0x15, 0xb4, 0xc2, 0x93, 0xc2, 0x92, 
    0x12, 0x15, 0xa1, 0x7d, 0x80, 0x12, 0x15, 0xd0, 
    0x7d, 0xaa, 0x74, 0x55, 0xff, 0xfe, 0x12, 0x15, 
    0xd8, 0x7d, 0x55, 0x7f, 0xaa, 0x7e, 0x2a, 0x12, 
    0x15, 0xd8, 0x7d, 0x30, 0xaf, 0x4b, 0xae, 0x4a, 
    0x12, 0x15, 0xd8, 0x12, 0x0a, 0x5f, 0xd2, 0x93, 
    0x22, 0x7d, 0xaa, 0x74, 0x55, 0xff, 0xfe, 0x12, 
    0x15, 0xd8, 0x7d, 0x55, 0x7f, 0xaa, 0x7e, 0x2a, 
    0x12, 0x15, 0xd8, 0x22, 0xad, 0x47, 0x7f, 0x34, 
    0x7e, 0x30, 0x12, 0x15, 0xd8, 0x7d, 0xff, 0x7f, 
    0x35, 0x7e, 0x30, 0x12, 0x15, 0xd8, 0xe4, 0xfd, 
    0x7f, 0x37, 0x7e, 0x30, 0x12, 0x15, 0xd8, 0x22, 
    0x74, 0x55, 0xff, 0xfe, 0x12, 0x15, 0xd8, 0x22, 
    0x8f, 0x82, 0x8e, 0x83, 0xed, 0xf0, 0x22, 0xe4, 
    0xfc, 0x90, 0x7f, 0xf0, 0xe0, 0xaf, 0x09, 0x14, 
    0x60, 0x14, 0x14, 0x60, 0x15, 0x14, 0x60, 0x16, 
    0x14, 0x60, 0x17, 0x14, 0x60, 0x18, 0x24, 0x05, 
    0x70, 0x16, 0xe4, 0xfc, 0x80, 0x12, 0x7c, 0x01, 
    0x80, 0x0e, 0x7c, 0x03, 0x80, 0x0a, 0x7c, 0x07, 
    0x80, 0x06, 0x7c, 0x0f, 0x80, 0x02, 0x7c, 0x1f, 
    0xec, 0x6f, 0xf4, 0x54, 0x1f, 0xfc, 0x90, 0x30, 
    0x34, 0xe0, 0x54, 0xe0, 0x4c, 0xfd, 0xa3, 0xe0, 
    0xfc, 0x43, 0x04, 0x1f, 0x7f, 0x34, 0x7e, 0x30, 
    0x12, 0x15, 0xd8, 0xad, 0x04, 0x0f, 0x12, 0x15, 
    0xd8, 0xe4, 0xfd, 0x7f, 0x37, 0x02, 0x15, 0xd8, 
    0x02, 0x15, 0xdf, 0x00, 0x00, 0x00, 0x00, 0x00, 
};

/*
 * ASIC register initialization sets
 */

static jwifi_reg_pair_t mac_reg_table[] = {
    {TXRX_CSR0,		0x025fb032}, /* 0x3040, RX control,
					default Disable RX */
    {TXRX_CSR1,		0x9eaa9eaf}, /* 0x3044, BBP 30:Ant-A RSSI,
					R51:Ant-B RSSI,
					R42:OFDM rate,
					R47:CCK SIGNAL */
    {TXRX_CSR2,		0x8a8b8c8d}, /* 0x3048, CCK TXD BBP registers */
    {TXRX_CSR3,		0x00858687}, /* 0x304c, OFDM TXD BBP registers */
    {TXRX_CSR7,		0x2E31353B}, /* 0x305c, ACK/CTS payload consume
					time for 18/12/9/6 mbps */
    {TXRX_CSR8,		0x2a2a2a2c}, /* 0x3060, ACK/CTS payload consume
					time for 54/48/36/24 mbps */
    {TXRX_CSR15,	0x0000000f}, /* 0x307c, TKIP MIC priority byte
					"AND" mask */
    {MAC_CSR6,		0x00000fff}, /* 0x3018, MAX frame length */
    {MAC_CSR8,		0x016c030a}, /* 0x3020, SIFS/EIFS time,
					set SIFS delay time. */
    {MAC_CSR10,		0x00000718}, /* 0x3028, ASIC PIN control in various
					power states */
    {MAC_CSR12,		0x00000004}, /* 0x3030, power state control,
					set to AWAKE state */
    {MAC_CSR13,		0x00007f00}, /* 0x3034, GPIO pin#7 as bHwRadio
					(input:0), otherwise (output:1) */
    {SEC_CSR0,		0x00000000}, /* 0x30a0, invalidate all shared
					key entries */
    {SEC_CSR1,		0x00000000}, /* 0x30a4, reset all shared key
					algorithm to "none" */
    {SEC_CSR5,		0x00000000}, /* 0x30b4, reset all shared key
					algorithm to "none" */
    {PHY_CSR1,		0x000023b0}, /* 0x3084, BBP Register R/W mode set
					to "Parallel mode" */
    {PHY_CSR5,		0x00040a06},
    {PHY_CSR6,		0x00080606},
    {PHY_CSR7,		0x00000408},
    {AIFSN_CSR,		0x00002273},
    {CWMIN_CSR,		0x00002344},
    {CWMAX_CSR,		0x000034aa},
};

/* BBP register initialization set */
static jwifi_bbp_reg_pair_t bbp_reg_table[] = {
    {3, 	0x80},
    {15,	0x30},
    {17,	0x20},
    {21,	0xc8},
    {22,	0x38},
    {23,	0x06},
    {24,	0xfe},
    {25,	0x0a},
    {26,	0x0d},
    {32,	0x0b},
    {34,	0x12},
    {37,	0x07},
    {39,	0xf8},
    {41,	0x60},
    {53,	0x10},
    {54,	0x18},
    {60,	0x10},
    {61,	0x04},
    {62,	0x04},
    {75,	0xfe},
    {86,	0xfe},
    {88,	0xfe},
    {90,	0x0f},
    {99,	0x00},
    {102,	0x16},
    {107,	0x04},
};

static void jrt_init_port_cfg(jrt_softc_t *sc)
{
    DBG_V(DHOST_WIFI, ("jrt_init_port_cfg: Enter\n"));

    /* Part I. intialize common configuration */
    __SF16(&sc->ad.antenna, JWIFI_EEPROM_ANTENNA_TX_DEF_ANT, 2);
    __SF16(&sc->ad.antenna, JWIFI_EEPROM_ANTENNA_RX_DEF_ANT, 2);
    __SF16(&sc->ad.antenna, JWIFI_EEPROM_ANTENNA_ANT_COUNT, 2);

    __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_LED_MODE, LED_MODE_DEFAULT);
    sc->ad.led_indicator_strength = 0;

    sc->ad.auto_tx_agc_a = 0;
    sc->ad.auto_tx_agc_g = 0;
    sc->ad.rf_ic_type = RFIC_5226;

    sc->ad.port_cfg.dsifs = 10;
    sc->ad.port_cfg.tx_power = 100;
    sc->ad.port_cfg.tx_power_percentage = 0xffffffff;
    sc->ad.port_cfg.tx_power_default = 0xffffffff;
    sc->ad.port_cfg.tx_preamble = RT_802_11_PREAMBLE_AUTO;
    sc->ad.port_cfg.rts_threshold = 2347;
    sc->ad.port_cfg.fragment_threshold = 2346;
    sc->ad.port_cfg.use_bg_protection = 0;
    sc->ad.port_cfg.enable_tx_burst = 0;
    sc->ad.port_cfg.phy_mode = 0xff;
    sc->ad.port_cfg.band_state = UNKNOWN_BAND;
    sc->ad.port_cfg.use_short_slot_time = 1;

    sc->ad.accept_direct = 1;
    sc->ad.accept_multicast = 0;
    sc->ad.accept_broadcast = 1;
    sc->ad.accept_all_multicast = 1;

    /* Part II. intialize STA specific configuration */
    sc->ad.port_cfg.default_listen_count = 3;
    
    sc->link.bss_type = BSS_INFRA;

    JRT_OPSTATUS_SET_FLAG(sc, JRT_F_OP_STATUS_RECEIVE_DTIM);
    
    /* PHY specification */
    sc->ad.port_cfg.phy_mode = PHY_11ABG_MIXED;
    JRT_OPSTATUS_CLEAR_FLAG(sc, JRT_F_OP_STATUS_SHORT_PREAMBLE_INUSED);

    /* user desired power mode */
    sc->ad.port_cfg.hw_radio = 1;
    sc->ad.port_cfg.sw_radio = 1;
    sc->ad.port_cfg.radio = 1;
    sc->ad.port_cfg.hardware_radio = 0;

    /* Part III. others */
    
    /* Dynamic BBP R17:sensibity tuning to overcome background noise */
    sc->ad.bbp_tuning.enable = 1;
    sc->ad.bbp_tuning.r17_lower_bound_g = 0x20;
    sc->ad.bbp_tuning.r17_upper_bound_g = 0x40;
    sc->ad.bbp_tuning.r17_lower_bound_a = 0x28;
    sc->ad.bbp_tuning.r17_upper_bound_a = 0x48;
    sc->ad.bbp_tuning.r17_lower_upper_select = 0;
    sc->ad.bbp_tuning.false_cca_lower_threshold = 100;
    sc->ad.bbp_tuning.false_cca_upper_threshold = 512;
    sc->ad.bbp_tuning.r17_delta = 4;

    sc->ad.bbp94 = BBPR94_DEFAULT;
    sc->ad.bbp_for_cck = 0;
    
    DBG_V(DHOST_WIFI, ("jrt_init_port_cfg: OK\n"));
}

static result_t jrt_init_load_firmware(jrt_softc_t *sc)
{
    result_t rc = UWE_OK;
    int_t i = 0;
    
    DBG_V(DHOST_WIFI, ("jrt_init_load_firmware: Enter\n"));

    for (i = 0; i < sizeof(jrt_firmware) / sizeof(uint8_t); i += 4)
    {
	rc = jrt_usb_mult_write(sc, FIRMWARE_IMAGE_BASE + i,
	    (void *)&jrt_firmware[i], 4);

	if (rc)
	{
	    DBG_E(DHOST_WIFI, ("jrt_init_load_firmware: Error %d\n", rc));
	    return rc;
	}
    }

    jrt_usb_firmware_run(sc);

    DBG_V(DHOST_WIFI, ("jrt_init_load_firmware: OK\n"));
    
    return UWE_OK;
}

static result_t jrt_init_asic(jrt_softc_t *sc)
{
    uint32_t version = 0;
    int_t i = 0;
    uint8_t value = 0xff;
    uint32_t counter = 0;
    
    DBG_V(DHOST_WIFI, ("jrt_init_asic: Enter\n"));

    jrt_usb_reg_read_4(sc, MAC_CSR0, &version);

    DBG_I(DHOST_WIFI, ("jrt_init_asic: Version = %d\n", version));
 
    /* Initialize MAC register to default value */
    for (i = 0; i < (sizeof(mac_reg_table) / sizeof(jwifi_reg_pair_t)); i ++)
    {
	jrt_usb_reg_write_4(sc, (uint16_t)mac_reg_table[i].reg, 
            mac_reg_table[i].value);
    }
   
    /* Set Host ready before kicking Rx */
    jrt_usb_reg_write_4(sc, MAC_CSR1, 0x03);
    jrt_usb_reg_write_4(sc, MAC_CSR1, 0x00);

    /* Before program BBP, we need to wait BBP/RF get wake up.  */
    for (i = 0; i < 1000; i ++)
    {
	jwifi_mac_csr12_t mac_csr12;

	jrt_usb_reg_read_4(sc, MAC_CSR12, &mac_csr12);

	if (__GF32(mac_csr12, JWIFI_MAC_CSR12_BBP_RF_STATUS))
	    break;

	jrt_usb_reg_write_4(sc, MAC_CSR12, 0x04);

	jdelay_us(1000);
    }

    /* Read BBP register, make sure BBP is up and running before write new 
     * data */
    for (i = 0, value = 0xff;
	((i < 100) && ((value == 0xff) || (value == 0x00)));
	i ++)
    {
	jrt_read_bbp_register(sc, BBP_R0, &value);

	DBG_I(DHOST_WIFI, ("jrt_init_asic: BBP Version = %d\n", value));
    }

    for (i = 0; i < (sizeof(bbp_reg_table) / sizeof(jwifi_bbp_reg_pair_t)); 
        i ++)
    {
	jrt_write_bbp_register(sc, (uint8_t)bbp_reg_table[i].reg, 
            (uint8_t)bbp_reg_table[i].value);
    }

    /* Clear raw counters */
    jrt_usb_reg_read_4(sc, STA_CSR0, &counter);
    jrt_usb_reg_read_4(sc, STA_CSR1, &counter);
    jrt_usb_reg_read_4(sc, STA_CSR2, &counter);

    /* assert HOST ready bit */
    jrt_usb_reg_write_4(sc, MAC_CSR1, 0x04);
        
    DBG_V(DHOST_WIFI, ("jrt_init_asic: OK\n"));
    
    return UWE_OK;
}

static result_t jrt_init_read_eeprom(jrt_softc_t *sc)
{
    int_t i = 0;
    jwifi_eeprom_version_t version;
    jwifi_eeprom_antenna_t antenna;
    int8_t channel_tx_power[MAX_NUM_OF_CHANNELS];
    uint16_t value = 0;
    uint16_t value2 = 0;
    jwifi_eeprom_led_t led_settings;
    
    DBG_V(DHOST_WIFI, ("jrt_init_read_eeprom: Enter\n"));

    /* Read MAC address */

    jrt_usb_read_eeprom(sc, EEPROM_MAC_ADDRESS_BASE_OFFSET,
	sizeof(sc->ad.eeprom_mac), (uint8_t *)&sc->ad.eeprom_mac);

    DBG_I(DHOST_WIFI, ("jrt_init_read_eeprom: Local MAC = "
        "%02x:%02x:%02x:%02x:%02x:%02x\n", sc->ad.eeprom_mac[0],
	sc->ad.eeprom_mac[1], sc->ad.eeprom_mac[2], sc->ad.eeprom_mac[3],
	sc->ad.eeprom_mac[4], sc->ad.eeprom_mac[5]));

    /* Init the channel number for TX channel power */
    
    /* 0. 11b/g */
    for (i = 0; i < 14; i++)
	sc->ad.tx_power[i].channel = i + 1;
    
    /* 1. UNI 36 - 64 */
    for (i = 0; i < 8; i++)
	sc->ad.tx_power[i + 14].channel = 36 + i * 4;

    /* 2. HipperLAN 2 100 - 140 */
    for (i = 0; i < 11; i++)
	sc->ad.tx_power[i + 22].channel = 100 + i * 4;
    
    /* 3. UNI 140 - 165 */
    for (i = 0; i < 5; i++)
	sc->ad.tx_power[i + 33].channel = 149 + i * 4;
    
    /* 4. 34/38/42/46 */
    for (i = 0; i < 4; i++)
	sc->ad.tx_power[i + 38].channel = 34 + i * 4;

    /* Read Version */
    jrt_usb_read_eeprom(sc, EEPROM_VERSION_OFFSET,
	sizeof(jwifi_eeprom_version_t), (uint8_t *)&version);
    
    sc->ad.eeprom_version = __GF16(version, JWIFI_EEPROM_VER_VERSION) + 
	__GF16(version, JWIFI_EEPROM_VER_FAE_RN) * 256;

    DBG_I(DHOST_WIFI, ("jrt_init_read_eeprom: E2PROM: Version = %d, FAE "
        "release #%d\n", __GF16(version, JWIFI_EEPROM_VER_VERSION),
	__GF16(version, JWIFI_EEPROM_VER_FAE_RN)));

    /* Read BBP default value */
    jrt_usb_read_eeprom(sc, EEPROM_BBP_BASE_OFFSET,
	sizeof(sc->ad.eeprom_default_value),
	(uint8_t *)&sc->ad.eeprom_default_value);

    /* Read Tx AGC control bit */
    antenna = uw_letoh16(sc->ad.eeprom_default_value[0]);

    if (__GF16(antenna, JWIFI_EEPROM_ANTENNA_TX_AGC_CNTL))
	sc->ad.auto_tx_agc_a = sc->ad.auto_tx_agc_g = 1;
    else
	sc->ad.auto_tx_agc_a = sc->ad.auto_tx_agc_g = 0;

    /* Reset PhyMode if we don't support 802.11a */
    if ((sc->ad.port_cfg.phy_mode == PHY_11ABG_MIXED) ||
	(sc->ad.port_cfg.phy_mode == PHY_11A))
    {
	/* Only RFIC_5226, RFIC_5225 suport 11a */
	if ((__GF16(antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE) == RFIC_2528) ||
	    (__GF16(antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE) == RFIC_2527) ||
	    (__GF16(antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE) == RFIC_3020))
	{
	    sc->ad.port_cfg.phy_mode = PHY_11ABG_MIXED;
	}
    }

    jrt_usb_read_eeprom(sc, EEPROM_G_TX_PWR_OFFSET, NUM_EEPROM_TX_G_PARMS * 2,
	(uint8_t *)channel_tx_power);

    for (i = 0; i < NUM_EEPROM_TX_G_PARMS * 2; i ++)
    {
	if ((channel_tx_power[i] > 36) || (channel_tx_power[i] < -6))
	    sc->ad.tx_power[i].power = 24;
	else
	    sc->ad.tx_power[i].power = channel_tx_power[i];

	DBG_I(DHOST_WIFI, ("jrt_init_read_eeprom: Tx power for channel %d : "
            "%0x\n", sc->ad.tx_power[i].channel, sc->ad.tx_power[i].power));
    }
   
    /* 1. UNI 36 - 64, HipperLAN 2 100 - 140, UNI 140 - 165
     * Power value 0xFA (-6) ~ 0x24 (36) */

    jrt_usb_read_eeprom(sc, EEPROM_A_TX_PWR_OFFSET, MAX_NUM_OF_A_CHANNELS,
	(uint8_t *)channel_tx_power);

    for (i = 0; i < MAX_NUM_OF_A_CHANNELS; i ++)
    {
	if ((channel_tx_power[i] > 36) || (channel_tx_power[i] < -6))
	    sc->ad.tx_power[i + 14].power = 24;
	else
	    sc->ad.tx_power[i + 14].power = channel_tx_power[i];

	DBG_I(DHOST_WIFI, ("jrt_init_read_eeprom: Tx power for channel %d : "
            "%0x\n", sc->ad.tx_power[i + 14].channel, 
            sc->ad.tx_power[i + 14].power));
    }

    jrt_usb_read_eeprom(sc, EEPROM_J52_TX_PWR_OFFSET, 6, 
        (uint8_t *)channel_tx_power);

    for (i = 0; i < 4; i ++)
    {
	if ((channel_tx_power[i] > 36) || (channel_tx_power[i] < -6))
	{
	    sc->ad.tx_power[i + J52_CHANNEL_START_OFFSET].power = 24;
	}
	else
	{
	    sc->ad.tx_power[i + J52_CHANNEL_START_OFFSET].power =
		channel_tx_power[i + 1];
	}

	DBG_I(DHOST_WIFI, ("jrt_init_read_eeprom: Tx power for channel "
            "%d : %0x\n", sc->ad.tx_power[i + J52_CHANNEL_START_OFFSET].channel,
	    sc->ad.tx_power[i + J52_CHANNEL_START_OFFSET].power));
    }
    
    /* Read TSSI reference and TSSI boundary for temperature compensation.  */

    /* 0. 11b/g */
    jrt_usb_read_eeprom(sc, EEPROM_BG_TSSI_CALIBRAION, 10, 
        (uint8_t *)channel_tx_power);

    sc->ad.tx_agc_compensate_g = 0;
    
    sc->ad.tssi_ref_g = channel_tx_power[8];
    sc->ad.tx_agc_step_g = channel_tx_power[9];  
    
    sc->ad.tssi_minus_boundary_g[0] = sc->ad.tssi_ref_g;
    sc->ad.tssi_minus_boundary_g[4] = channel_tx_power[0];
    sc->ad.tssi_minus_boundary_g[3] = channel_tx_power[1];
    sc->ad.tssi_minus_boundary_g[2] = channel_tx_power[2];
    sc->ad.tssi_minus_boundary_g[1] = channel_tx_power[3];
    
    sc->ad.tssi_plus_boundary_g[0] = sc->ad.tssi_ref_g;
    sc->ad.tssi_plus_boundary_g[1] = channel_tx_power[4];
    sc->ad.tssi_plus_boundary_g[2] = channel_tx_power[5];
    sc->ad.tssi_plus_boundary_g[3] = channel_tx_power[6];
    sc->ad.tssi_plus_boundary_g[4] = channel_tx_power[7];

    /* Disable TxAgc if the based value is not right */

    if (sc->ad.tssi_ref_g == 0xff)
	sc->ad.auto_tx_agc_g = 0;

    DBG_I(DHOST_WIFI, ("jrt_init_read_eeprom: G Tssi[-4 .. +4] = "
	"%d %d %d %d - %d -%d %d %d %d, step=%d, tuning=%d\n",
	sc->ad.tssi_minus_boundary_g[4], sc->ad.tssi_minus_boundary_g[3],
	sc->ad.tssi_minus_boundary_g[2], sc->ad.tssi_minus_boundary_g[1],
	sc->ad.tssi_ref_g, sc->ad.tssi_plus_boundary_g[1],
	sc->ad.tssi_plus_boundary_g[2],	sc->ad.tssi_plus_boundary_g[3],
	sc->ad.tssi_plus_boundary_g[4],	sc->ad.tx_agc_step_g,
	sc->ad.auto_tx_agc_g));

    /* 1. 11a */
    jrt_usb_read_eeprom(sc, EEPROM_A_TSSI_CALIBRAION, 10, 
        (uint8_t *)channel_tx_power);

    sc->ad.tx_agc_compensate_a = 0;
    
    sc->ad.tssi_ref_a = channel_tx_power[8];
    sc->ad.tx_agc_step_a = channel_tx_power[9];  
    
    sc->ad.tssi_minus_boundary_a[0] = sc->ad.tssi_ref_g;
    sc->ad.tssi_minus_boundary_a[4] = channel_tx_power[0];
    sc->ad.tssi_minus_boundary_a[3] = channel_tx_power[1];
    sc->ad.tssi_minus_boundary_a[2] = channel_tx_power[2];
    sc->ad.tssi_minus_boundary_a[1] = channel_tx_power[3];
    
    sc->ad.tssi_plus_boundary_a[0] = sc->ad.tssi_ref_g;
    sc->ad.tssi_plus_boundary_a[1] = channel_tx_power[4];
    sc->ad.tssi_plus_boundary_a[2] = channel_tx_power[5];
    sc->ad.tssi_plus_boundary_a[3] = channel_tx_power[6];
    sc->ad.tssi_plus_boundary_a[4] = channel_tx_power[7];

    /* Disable TxAgc if the based value is not right */
    if (sc->ad.tssi_ref_a == 0xff)
	sc->ad.auto_tx_agc_a = 0;

    DBG_I(DHOST_WIFI, ("jrt_init_read_eeprom: A Tssi[-4 .. +4] = "
	"%d %d %d %d - %d -%d %d %d %d, step=%d, tuning=%d\n",
	sc->ad.tssi_minus_boundary_a[4], sc->ad.tssi_minus_boundary_a[3],
	sc->ad.tssi_minus_boundary_a[2], sc->ad.tssi_minus_boundary_a[1],
	sc->ad.tssi_ref_a, sc->ad.tssi_plus_boundary_a[1],
	sc->ad.tssi_plus_boundary_a[2],	sc->ad.tssi_plus_boundary_a[3],
	sc->ad.tssi_plus_boundary_a[4],	sc->ad.tx_agc_step_a,
	sc->ad.auto_tx_agc_a));

    sc->ad.bbp_rssi_to_dbm_delta = 0x79;

    jrt_usb_read_eeprom(sc, EEPROM_FREQ_OFFSET, 2, (uint8_t *)&value);
    
    if ((value & 0xFF00) == 0xFF00)
	sc->ad.rf_prog_seq = 0;
    else
	sc->ad.rf_prog_seq = (value & 0x0300) >> 8;

    value &= 0x00FF;
    
    if (value != 0x00FF)
	sc->ad.rf_freq_offset = (uint32_t)value;
    else
	sc->ad.rf_freq_offset = 0;
    
    DBG_I(DHOST_WIFI, ("jrt_init_read_eeprom: RF freq offset=0x%x\n",
	sc->ad.rf_freq_offset));

    /* CountryRegion byte offset = 0x25 */
    value = sc->ad.eeprom_default_value[2] >> 8;
    value2 = sc->ad.eeprom_default_value[2] & 0x00FF;

    if ((value <= REGION_MAXIMUM_BG_BAND) &&
	(value2 <= REGION_MAXIMUM_A_BAND))
    {
	sc->ad.port_cfg.country_region = ((uint8_t) value) | 0x80;
	sc->ad.port_cfg.country_region_for_a_band = ((uint8_t) value2) | 0x80;
    }

    /*
     * Get RSSI Offset on EEPROM 0x9Ah & 0x9Ch.
     * The valid value are (-10 ~ 10) 
     */
    
    jrt_usb_read_eeprom(sc, EEPROM_RSSI_BG_OFFSET, 2, (uint8_t *)&value);

    sc->ad.bg_rssi_offset1 = value & 0x00ff;
    sc->ad.bg_rssi_offset2 = (value >> 8);

    /* Validate 11b/g RSSI_1 offset */

    if ( (sc->ad.bg_rssi_offset1 < -10) || (sc->ad.bg_rssi_offset1 > 10))
	sc->ad.bg_rssi_offset1 = 0;

    /* Validate 11b/g RSSI_2 offset */
    if ( (sc->ad.bg_rssi_offset2 < -10) || (sc->ad.bg_rssi_offset2 > 10))
	sc->ad.bg_rssi_offset2 = 0;
   
    jrt_usb_read_eeprom(sc, EEPROM_RSSI_A_OFFSET, 2, (uint8_t *)&value);

    sc->ad.a_rssi_offset1 = value & 0x00ff;
    sc->ad.a_rssi_offset2 = (value >> 8);

    /* Validate 11a RSSI_1 offset */
    if ( (sc->ad.a_rssi_offset1 < -10) || (sc->ad.a_rssi_offset1 > 10))
	sc->ad.a_rssi_offset1 = 0;

    /* Validate 11a RSSI_2 offset */
    if ( (sc->ad.a_rssi_offset2 < -10) || (sc->ad.a_rssi_offset2 > 10))
	sc->ad.a_rssi_offset2 = 0;

    /* Get LED Setting.  */
    jrt_usb_read_eeprom(sc,EEPROM_LED_OFFSET, 2, (uint8_t *)&led_settings);

    if (led_settings == 0xffff)
    {
	/* Set it to Default. */
	led_settings = 0;
	__SF16(&led_settings, JWIFI_EEPROM_LED_MODE, LED_MODE_DEFAULT);
    }

    sc->ad.led_cntl = 0;

    __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_LED_MODE,
	__GF16(led_settings, JWIFI_EEPROM_LED_MODE));
    
    __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_POLARITY_RDY_G,
	__GF16(led_settings, JWIFI_EEPROM_LED_PLR_RDY_G));
    
    __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_POLARITY_RDY_A,
	__GF16(led_settings, JWIFI_EEPROM_LED_PLR_RDY_A));
    
    __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_POLARITY_ACT,
	__GF16(led_settings, JWIFI_EEPROM_LED_PLR_ACT));
    
    __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_POLARITY_GPIO_0,
	__GF16(led_settings, JWIFI_EEPROM_LED_PLR_GPIO0));
    
    __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_POLARITY_GPIO_1,
	__GF16(led_settings, JWIFI_EEPROM_LED_PLR_GPIO1));
    
    __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_POLARITY_GPIO_2,
	__GF16(led_settings, JWIFI_EEPROM_LED_PLR_GPIO2));
    
    __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_POLARITY_GPIO_3,
	__GF16(led_settings, JWIFI_EEPROM_LED_PLR_GPIO3));
    
    __SF16(&sc->ad.led_cntl, JWIFI_MCU_LEDS_POLARITY_GPIO_4,
	__GF16(led_settings, JWIFI_EEPROM_LED_PLR_GPIO4));

    jrt_usb_read_eeprom(sc, EEPROM_TXPOWER_DELTA_OFFSET, 2, (uint8_t *)&value);

    value = value & 0x00ff;

    if (value != 0x00ff)
    {
	sc->ad.tx_power_delta_config = (uint8_t)value;

	if (sc->ad.tx_power_delta_config > 0x04)
	    sc->ad.tx_power_delta_config = 0x04;
    }
    else
    {
	__SF8(&sc->ad.tx_power_delta_config,
	    JWIFI_EEPROM_TX_PWR_DELTA_TX_PWR_ENABLE, 0);
    }
    
    DBG_V(DHOST_WIFI, ("jrt_init_read_eeprom: OK\n"));

    return UWE_OK;
}
    
static result_t jrt_init_asic_from_eeprom(jrt_softc_t *sc)
{
    int_t i = 0;
    jwifi_eeprom_antenna_t antenna;
    jwifi_eeprom_nic_config2_t nic_config2;
    
    DBG_V(DHOST_WIFI, ("jrt_init_asic_from_eeprom: Emter\n"));

    for (i = 3; i < NUM_EEPROM_BBP_PARMS; i ++)
    {
	uint8_t bbp_reg;
	uint8_t bbp_value;

	if ((sc->ad.eeprom_default_value[i] != 0xffff) &&
	    (sc->ad.eeprom_default_value[i] != 0))
	{
	    bbp_reg = (uint8_t)(sc->ad.eeprom_default_value[i] >> 8);
	    bbp_value = (uint8_t)(sc->ad.eeprom_default_value[i] & 0xff);

	    jrt_write_bbp_register(sc, bbp_reg, bbp_value);
	}
    }

    antenna = uw_letoh16(sc->ad.eeprom_default_value[0]);

    if (antenna == 0xffff)
    {
	antenna = 0;

	__SF16(&antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE, RFIC_5226);
	__SF16(&antenna, JWIFI_EEPROM_ANTENNA_HW_RADIO_CNTL, 0);
	__SF16(&antenna, JWIFI_EEPROM_ANTENNA_TX_AGC_CNTL, 0);
	__SF16(&antenna, JWIFI_EEPROM_ANTENNA_FRAME_TYPE, 0);
	__SF16(&antenna, JWIFI_EEPROM_ANTENNA_RX_DEF_ANT, 2);
	__SF16(&antenna, JWIFI_EEPROM_ANTENNA_TX_DEF_ANT, 2);
	__SF16(&antenna, JWIFI_EEPROM_ANTENNA_ANT_COUNT, 2);

	DBG_I(DHOST_WIFI,
	    ("jrt_init_asic_from_eeprom: error, hard code as 0x%04x\n",
	    antenna));
    }

    sc->ad.rf_ic_type =
	(uint8_t)__GF16(antenna, JWIFI_EEPROM_ANTENNA_RF_IC_TYPE);

    DBG_I(DHOST_WIFI, ("jrt_init_asic_from_eeprom: rf_ic_type = %d\n", 
        sc->ad.rf_ic_type));

    /*
     * For RFIC RFIC_5225 & RFIC_2527
     * Must enable RF RPI mode on PHY_CSR1 bit 16.
     */

    if ((sc->ad.rf_ic_type == RFIC_5225) ||
	(sc->ad.rf_ic_type == RFIC_2527) ||
	(sc->ad.rf_ic_type == RFIC_3020))
    {
	uint32_t misc_mode;

	jrt_usb_reg_read_4(sc, PHY_CSR1, &misc_mode);
	misc_mode |= 0x10000;
	jrt_usb_reg_write_4(sc, PHY_CSR1, misc_mode);
    }

    /* Save the antenna for future use */
    sc->ad.antenna = antenna;

    /* Read Hardware controlled Radio state enable bit */
    if (__GF16(antenna, JWIFI_EEPROM_ANTENNA_HW_RADIO_CNTL))
    {
	uint32_t data;
	
	sc->ad.port_cfg.hardware_radio = 1;

	/* Read GPIO pin7 as Hardware controlled radio state */
	jrt_usb_reg_read_4(sc, MAC_CSR13, &data);

	/*
	 * The GPIO pin7 default is 1:Pull-High, means HW Radio Enable.
	 * When the value is 0, means HW Radio disable.
	 */
	if ((data & 0x80) == 0)
	    sc->ad.port_cfg.hw_radio = 0;
    }
    else
    {
	sc->ad.port_cfg.hardware_radio = 0;
    }

    sc->ad.port_cfg.radio = sc->ad.port_cfg.sw_radio && 
        sc->ad.port_cfg.hw_radio;

    if (!sc->ad.port_cfg.radio)
    {
	jrt_usb_reg_write_4(sc, MAC_CSR10, 0x00001818);
	jwifi_set_led(sc, LED_RADIO_OFF);
    }
    else
    {
	jwifi_set_led(sc, LED_RADIO_ON);
    }

    nic_config2 = uw_letoh16(sc->ad.eeprom_default_value[1]);

    if (nic_config2 == 0xffff)
	nic_config2 = 0;

    sc->ad.nic_config2 = nic_config2;
    
    DBG_I(DHOST_WIFI, ("jrt_init_asic_from_eeprom: Use Hw Radio Control "
        "Pin=%d; if used Pin=%d;\n", sc->ad.port_cfg.hardware_radio,
	sc->ad.port_cfg.hardware_radio));
	    
    DBG_I(DHOST_WIFI, ("jrt_init_asic_from_eeprom: RFIC=%d, LED mode=%d\n",
	sc->ad.rf_ic_type, __GF16(sc->ad.led_cntl, JWIFI_MCU_LEDS_LED_MODE)));

    sc->ad.port_cfg.band_state = UNKNOWN_BAND;
    
    DBG_V(DHOST_WIFI, ("jrt_init_asic_from_eeprom: OK\n"));

    return UWE_OK;
}

result_t jrt_init_init(jrt_softc_t *sc)
{
    result_t rc = UWE_OK;
    int_t i = 0;
    uint32_t mac_csr0 = 0;
    uint8_t phy_tmp;

    /* Init mediastate to disconnected */
    sc->connected = 0;

    /* Initialize port_cfg to manufacture default */
    jrt_init_port_cfg(sc);

    /* Wait for hardware stable */
    for (i = 0; i < 1000; i ++)
    {
	rc = jrt_usb_reg_read_4(sc, MAC_CSR0, &mac_csr0);
	
	if (mac_csr0)
	    break;

	jdelay_us(1000);
    }

    DBG_I(DHOST_WIFI, ("jrt_init_init: MAC_CSR0 = 0x%08x, Status = 0x%08x\n",
	mac_csr0, rc));

    rc = jrt_init_load_firmware(sc);

    if (rc)
	return rc;

    jrt_init_asic(sc);

    sc->ad.port_cfg.country_region = 0;
    sc->ad.port_cfg.country_region_for_a_band = 7;

    sc->link.bss_type = BSS_INFRA;

    sc->ad.port_cfg.phy_mode = 0xff;
    jwifi_adapter_set_phy_mode(sc, 0);

    jwifi_adapter_set_desired_rates(sc, -1);

    sc->ad.port_cfg.use_bg_protection = 0;

    sc->ad.port_cfg.rts_threshold = 2347;
    sc->ad.port_cfg.fragment_threshold = 2346;
    sc->ad.port_cfg.enable_tx_burst = 0;
    
    jrt_init_read_eeprom(sc);
    jrt_init_asic_from_eeprom(sc);

    jwifi_mac_copy(sc->mac_address, sc->ad.eeprom_mac);
    jwifi_adapter_set_mac_address(sc);
    
    if (__GF16(sc->ad.nic_config2, JWIFI_EEPROM_NIC_CFG2_EXT_LNA))
    {
	sc->ad.bbp_tuning.r17_lower_bound_a += 0x10;
	sc->ad.bbp_tuning.r17_upper_bound_a += 0x10;
	sc->ad.bbp_tuning.r17_lower_bound_g += 0x10;
	sc->ad.bbp_tuning.r17_upper_bound_g += 0x10;
    }

    phy_tmp = sc->ad.port_cfg.phy_mode;
    sc->ad.port_cfg.phy_mode = 0xff;

    jwifi_adapter_set_phy_mode(sc, phy_tmp);

    /*
     * Max desired rate might be reset as call phymode setup,
     * so set TxRate again
     */

    jwifi_adapter_set_desired_rates(sc, -1);

    return UWE_OK;
}

