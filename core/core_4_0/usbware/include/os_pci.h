/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _PCI_DEFS_H_
#define _PCI_DEFS_H_

#define PCIC_SERIALBUS          0x0c
#define PCIS_SERIALBUS_USB      0x03
#define PCIP_SERIALBUS_USB_UHCI 0x00
#define PCIP_SERIALBUS_USB_OHCI 0x10
#define PCIP_SERIALBUS_USB_EHCI 0x20

#define RF_ALLOCATED    0x0001  /* resource has been reserved */
#define RF_ACTIVE       0x0002  /* resource allocation has been activated */
#define RF_SHAREABLE    0x0004  /* resource permits contemporaneous sharing */

#define PCI_POWERSTATE_D0       0
#define PCIR_INTLINE            0x3c
#define PCIR_BARS               0x10
#define PCIR_BAR(x)             (PCIR_BARS + (x) * 4)

#define PCI_MAX_BUS  256
#define PCI_MAX_SLOT 32
#define PCI_MAX_FUNC 8

#define PCI_DEV_BASE(bus, slot, func, offset) \
    (0x80000000L | (uint32_t)((bus) & 0xff) << 16 | \
	           (uint32_t)((slot) & 0x1f) << 11 | \
	           (uint32_t)((func) & 0x7) << 8 |   \
	           (uint32_t)((offset) & 0xfc))

/* PCI configuration registers definitions */
enum {
    PCI_IDR  = 0x00,  /* 31:16 - device ID, 15:0 - vendor ID */
    PCI_CR   = 0x04,  /* command register */
    PCI_SR   = 0x06,  /* status register */
    PCI_REV  = 0x08,  /* revision ID */
    PCI_CCR  = 0x09,  /* prog interface */
    PCI_CCSC = 0x0a,  /* sub class code */
    PCI_CCBC = 0x0b,  /* base class code */
    PCI_CLSR = 0x0c,  /* cache line size */
    PCI_LTR  = 0x0d,  /* latency timer */
    PCI_HTR  = 0x0e,  /* header type */
    PCI_BISTR= 0x0f,  /* built-in self test */
    PCI_BAR0 = 0x10,  /* base address register */
    PCI_BAR1 = 0x14,  /* base address register */
    PCI_BAR2 = 0x18,  /* base address register */
    PCI_BAR3 = 0x1c,  /* base address register */
    PCI_BAR4 = 0x20,  /* base address register */
    PCI_BAR5 = 0x24,  /* base address register */
    PCI_CIS  = 0x28,  /* cardbus CIS pointer */
    PCI_SVID = 0x2c,  /* subsystem vendor ID */
    PCI_SID  = 0x2e,  /* subsystem ID */
    PCI_ERBAR= 0x30,  /* expansion ROM base address */
    PCI_CAP  = 0x34,  /* new capability pointer */
    PCI_ILR  = 0x3c,  /* interrupt line */
    PCI_IPR  = 0x3d,  /* interrupt pin */
    PCI_MGR  = 0x3e,  /* how long a burst period device needs */
    PCI_MLR  = 0x3f   /* how often device must gain access to PCI bus */
};

#endif

