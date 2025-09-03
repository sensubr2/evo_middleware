/* Modifications by Jungo Ltd. Copyright (c) 2011 Jungo Ltd. All Rights reserved */
/*
 * Copyright (c) 2004 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Lennart Augustsson (lennart@augustsson.net) and by Charles M. Hannum.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *        This product includes software developed by the NetBSD
 *        Foundation, Inc. and its contributors.
 * 4. Neither the name of The NetBSD Foundation nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <include/jos.h>

#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>

#include <dev/usb/uhcireg.h>
#include <dev/usb/uhcivar.h>

#ifdef CONFIG_BUS_PCI

#define PCI_UHCI_VENDORID_INTEL		0x8086
#define PCI_UHCI_VENDORID_VIA		0x1106

#define PCI_UHCI_DEVICEID_PIIX3         0x70208086
static const char *uhci_device_piix3 = "Intel 82371SB (PIIX3) USB controller";

#define PCI_UHCI_DEVICEID_PIIX4         0x71128086
#define PCI_UHCI_DEVICEID_PIIX4E        0x7112808    /* no separate stepping */
static const char *uhci_device_piix4 = 
    "Intel 82371AB/EB (PIIX4) USB controller";

#define PCI_UHCI_DEVICEID_ICH		0x24128086
static const char *uhci_device_ich = "Intel 82801AA (ICH) USB controller";

#define PCI_UHCI_DEVICEID_ICH0		0x24228086
static const char *uhci_device_ich0 = "Intel 82801AB (ICH0) USB controller";

#define PCI_UHCI_DEVICEID_ICH2_A	0x24428086
static const char *uhci_device_ich2_a =
    "Intel 82801BA/BAM (ICH2) USB controller USB-A";

#define PCI_UHCI_DEVICEID_ICH2_B	0x24448086
static const char *uhci_device_ich2_b =
    "Intel 82801BA/BAM (ICH2) USB controller USB-B";

#define PCI_UHCI_DEVICEID_ICH3_A	0x24828086
static const char *uhci_device_ich3_a = 
    "Intel 82801CA/CAM (ICH3) USB controller USB-A";

#define PCI_UHCI_DEVICEID_ICH3_B	0x24848086
static const char *uhci_device_ich3_b =
    "Intel 82801CA/CAM (ICH3) USB controller USB-B";

#define PCI_UHCI_DEVICEID_ICH3_C	0x24878086
static const char *uhci_device_ich3_c =
    "Intel 82801CA/CAM (ICH3) USB controller USB-C";

#define PCI_UHCI_DEVICEID_ICH4_A	0x24c28086
static const char *uhci_device_ich4_a = 
    "Intel 82801DB (ICH4) USB controller USB-A";

#define PCI_UHCI_DEVICEID_ICH4_B	0x24c48086
static const char *uhci_device_ich4_b = 
    "Intel 82801DB (ICH4) USB controller USB-B";

#define PCI_UHCI_DEVICEID_ICH4_C	0x24c78086
static const char *uhci_device_ich4_c = 
    "Intel 82801DB (ICH4) USB controller USB-C";

#define PCI_UHCI_DEVICEID_ICH5_A	0x24d28086
static const char *uhci_device_ich5_a = 
    "Intel 82801EB (ICH5) USB controller USB-A";

#define PCI_UHCI_DEVICEID_ICH5_B	0x24d48086
static const char *uhci_device_ich5_b = 
    "Intel 82801EB (ICH5) USB controller USB-B";

#define PCI_UHCI_DEVICEID_ICH5_C	0x24d78086
static const char *uhci_device_ich5_c = 
    "Intel 82801EB (ICH5) USB controller USB-C";

#define PCI_UHCI_DEVICEID_ICH5_D	0x24de8086
static const char *uhci_device_ich5_d = 
    "Intel 82801EB (ICH5) USB controller USB-D";

#define PCI_UHCI_DEVICEID_440MX		0x719a8086
static const char *uhci_device_440mx = 
    "Intel 82443MX USB controller";

#define PCI_UHCI_DEVICEID_460GX		0x76028086
static const char *uhci_device_460gx = "Intel 82372FB/82468GX USB controller";

#define PCI_UHCI_DEVICEID_VT83C572	0x30381106
static const char *uhci_device_vt83c572 = "VIA 83C572 USB controller";

static const char *uhci_device_generic = "UHCI (generic) USB controller";

#define PCI_UHCI_BASE_REG               0x20
#endif

static result_t uhci_attach(jdevice_t self);
static result_t uhci_detach(jdevice_t self);
static result_t uhci_suspend(jdevice_t self);
static result_t uhci_resume(jdevice_t self);
static result_t uhci_ioctl(jdevice_t self, drv_ioctl_t ioctl, void *arg);

static result_t uhci_suspend(jdevice_t self)
{
    uhci_softc_t *sc = j_device_get_softc(self);
    return controller_usb_suspend(sc->sc_bus.usb_wrap);
}

static result_t uhci_resume(jdevice_t self)
{
    uhci_softc_t *sc = j_device_get_softc(self);
#ifdef CONFIG_BUS_PCI
    jbus_h bus = j_device_get_bus(self);

    j_pci_write_config(bus, PCI_LEGSUP, PCI_LEGSUP_USBPIRQDEN, 2);
#endif
    return controller_usb_resume(sc->sc_bus.usb_wrap);
}

#ifdef CONFIG_BUS_PCI
static const char *uhci_pci_match(jdevice_t self)
{
    jbus_h bus = j_device_get_bus(self);
    uint32_t device_id = j_pci_get_devid(bus);

    if (device_id == PCI_UHCI_DEVICEID_PIIX3) 
        return (uhci_device_piix3);
    else if (device_id == PCI_UHCI_DEVICEID_PIIX4) 
        return (uhci_device_piix4);
    else if (device_id == PCI_UHCI_DEVICEID_ICH)
        return (uhci_device_ich);
    else if (device_id == PCI_UHCI_DEVICEID_ICH0)
        return (uhci_device_ich0);
    else if (device_id == PCI_UHCI_DEVICEID_ICH2_A)
        return (uhci_device_ich2_a);
    else if (device_id == PCI_UHCI_DEVICEID_ICH2_B)
        return (uhci_device_ich2_b);
    else if (device_id == PCI_UHCI_DEVICEID_ICH3_A)
        return (uhci_device_ich3_a);
    else if (device_id == PCI_UHCI_DEVICEID_ICH3_B)
        return (uhci_device_ich3_b);
    else if (device_id == PCI_UHCI_DEVICEID_ICH3_C)
        return (uhci_device_ich3_c);
    else if (device_id == PCI_UHCI_DEVICEID_ICH4_A)
        return (uhci_device_ich4_a);
    else if (device_id == PCI_UHCI_DEVICEID_ICH4_B)
        return (uhci_device_ich4_b);
    else if (device_id == PCI_UHCI_DEVICEID_ICH4_C)
        return (uhci_device_ich4_c);
    else if (device_id == PCI_UHCI_DEVICEID_ICH5_A)
        return (uhci_device_ich5_a);
    else if (device_id == PCI_UHCI_DEVICEID_ICH5_B)
        return (uhci_device_ich5_b);
    else if (device_id == PCI_UHCI_DEVICEID_ICH5_C)
        return (uhci_device_ich5_c);
    else if (device_id == PCI_UHCI_DEVICEID_ICH5_D)
        return (uhci_device_ich5_d);
    else if (device_id == PCI_UHCI_DEVICEID_440MX)
        return (uhci_device_440mx);
    else if (device_id == PCI_UHCI_DEVICEID_460GX)
        return (uhci_device_460gx);
    else if (device_id == PCI_UHCI_DEVICEID_VT83C572)
        return (uhci_device_vt83c572);
    else 
    {
        if (j_pci_get_class(bus) == PCIC_SERIALBUS && 
            j_pci_get_subclass(bus) == PCIS_SERIALBUS_USB && 
            j_pci_get_progif(bus) == PCI_INTERFACE_UHCI) 
        {
            return (uhci_device_generic);
        }
    }

    return NULL;		/* dunno... */
}
#endif

static umatch_t uhci_probe(jdevice_t self)
{
#ifdef CONFIG_BUS_PCI
    const char *desc = uhci_pci_match(self);

    if (!desc)
        return UMATCH_NONE;

    j_device_set_desc(self, desc);
#endif
    return UMATCH_NONE;
}

static result_t uhci_attach(jdevice_t self)
{
    uhci_softc_t *sc = j_device_get_softc(self);
    jbus_h bus = j_device_get_bus(self);
    result_t rc;

    DBG_I(DHCD_TRANSFER, ("UHCI: Starting attach\n"));

    sc->sc_bus.bdev = self;

#ifdef CONFIG_BUS_PCI
    j_pci_enable_busmaster(bus);
#endif

    sc->io_res = j_bus_alloc_resource(bus, SYS_RES_IOPORT, 0);
    if (!sc->io_res) 
    {
        device_printf(self, ("Could not map ports\n"));
        return UWE_NXIO;
    }

    /* disable interrupts */
    j_bus_space_write_2(sc->io_res, UHCI_INTR, 0);

    sc->irq_res = j_bus_alloc_resource(bus, SYS_RES_IRQ, 0);
    if (sc->irq_res == NULL) 
    {
        device_printf(self, ("Could not allocate irq\n"));
        rc = UWE_NXIO;
        goto Error;
    }

    j_device_set_ivars(sc->sc_bus.bdev, sc);

#ifdef CONFIG_BUS_PCI
    /* uhci_pci_match must never return NULL if uhci_probe succeeded */
    j_device_set_desc(sc->sc_bus.bdev, uhci_pci_match(self));
    switch (j_pci_get_vendor(bus)) 
    {
    case PCI_UHCI_VENDORID_INTEL:
        j_sprintf(sc->sc_vendor, "Intel");
        break;
    case PCI_UHCI_VENDORID_VIA:
        j_sprintf(sc->sc_vendor, "VIA");
        break;
    default:
        device_printf(self, ("(New UHCI DeviceId=0x%08lx)\n",
                j_pci_get_devid(bus)));
        j_sprintf(sc->sc_vendor, "(0x%04x)", j_pci_get_vendor(bus));
    }

    switch (j_pci_read_config(bus, PCI_USBREV, 1) & PCI_USBREV_MASK) 
    {
    case PCI_USBREV_PRE_1_0:
        sc->sc_bus.usbrev = USBREV_PRE_1_0;
        break;
    case PCI_USBREV_1_0:
        sc->sc_bus.usbrev = USBREV_1_0;
        break;
    default:
        sc->sc_bus.usbrev = USBREV_UNKNOWN;
        break;
    }
#else
    sc->sc_bus.usbrev = USBREV_2_0;
#endif

    rc = jinterrupt_setup(sc->irq_res, uhci_intr, sc, 
        uhci_softintr, sc, &sc->interrupt_h);
    if (rc)
    {
        device_printf(self, ("Could not setup irq, %d\n", rc));
        goto Error;
    }

    /*
     * Set the PIRQD enable bit and switch off all the others. We don't
     * want legacy support to interfere with us XXX Does this also mean
     * that the BIOS won't touch the keyboard anymore if it is connected
     * to the ports of the root hub?
     */
#ifdef CONFIG_BUS_PCI
    DBG_IF(j_pci_read_config(bus, PCI_LEGSUP, 2) != PCI_LEGSUP_USBPIRQDEN)
    {
        device_printf(self, ("LegSup = 0x%04lx\n",
            j_pci_read_config(bus, PCI_LEGSUP, 2)));
    }
    j_pci_write_config(bus, PCI_LEGSUP, PCI_LEGSUP_USBPIRQDEN, 2);
#endif

    rc = uhci_hw_init(sc);
    if (rc) 
    {
        device_printf(self, ("Failed initializing HW, %d\n", rc));
        goto Error;
    }
    
    sc->sc_flags |= UHCI_SCFLG_DONEINIT;

    rc = controller_usb_attach(self, &sc->sc_bus.usb_wrap);
    if (rc || sc->sc_dying) 
    {
        device_printf(self, ("Failed controller attaching, %d\n", rc));
        goto Error;
    }

    return UWE_OK;

Error:
    uhci_detach(self);
    return rc;
}

result_t uhci_detach(jdevice_t self)
{
    uhci_softc_t *sc = j_device_get_softc(self);
    jbus_h bus = j_device_get_bus(self);

    DBG_V(DHCD_ABORT, ("uhci_detach: Entered\n"));

    if (sc->sc_flags & UHCI_SCFLG_DONEINIT) 
        uhci_hw_uninit(sc, 0);

    if (sc->irq_res && sc->interrupt_h)
        jinterrupt_teardown(sc->irq_res, sc->interrupt_h);
    if (sc->sc_bus.usb_wrap)
    {
        controller_usb_detach(sc->sc_bus.usb_wrap);
        sc->sc_bus.usb_wrap = NULL;
    }
    if (sc->irq_res)
    {
        jbus_release_resource(bus, sc->irq_res);
        sc->irq_res = NULL;
    }
    if (sc->io_res) 
    {
        jbus_release_resource(bus, sc->io_res);
        sc->io_res = NULL;
    }

    if (sc->sc_flags & UHCI_SCFLG_DONEINIT) 
    {
        uhci_freemem(sc);
        sc->sc_flags &= ~UHCI_SCFLG_DONEINIT;
    }

    return 0;
}

result_t uhci_ioctl(jdevice_t self, drv_ioctl_t ioctl, void *arg)
{
    DBG_E(DHCD_TRANSFER, ("UHCI: Unsupported IOCTL %x\n", ioctl));
    return UWE_INVAL;
}

DRIVER_CONTROLLER_DECLARE(uhci, sizeof(uhci_softc_t))

