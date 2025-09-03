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

#include <dev/usb/ohcireg.h>
#include <dev/usb/ohcivar.h>

/* USB Driver functions */
static result_t ohci_local_attach(jdevice_t self);
static result_t ohci_local_detach(jdevice_t self);
static result_t ohci_local_suspend(jdevice_t self);
static result_t ohci_local_resume(jdevice_t self);
static umatch_t ohci_local_probe(jdevice_t self);
static result_t ohci_local_ioctl(jdevice_t self, drv_ioctl_t ioctl, void *arg);

umatch_t ohci_local_probe(jdevice_t self)
{
    DBG_I(DHCD_INIT, ("OHCI: Probe %p\n", self));
    return UMATCH_NONE;
}

result_t ohci_local_attach(jdevice_t self)
{
    ohci_softc_t *sc = j_device_get_softc(self);
    result_t err = UWE_INVAL;
    
    DBG_I(DHCD_INIT, ("OHCI: Attach %p\n", self));
    
    sc->sc_bus.usbrev = USBREV_2_0;
    sc->sc_bus.bdev = self;
   
    /* Allocate memory resource */
    sc->io_res = j_bus_alloc_resource(j_device_get_bus(self), SYS_RES_MEMORY, 
	0);
    if (!sc->io_res)
    {
	DBG_E(DHCD_INIT, ("OHCI: Could not map memory 0\n"));
	goto error;
    }

    /* Allocate irq resource */
    sc->irq_res = j_bus_alloc_resource(j_device_get_bus(self), SYS_RES_IRQ, 0);

    if (!sc->irq_res) 
    {
	DBG_E(DHCD_INIT, ("OHCI: Could not allocate irq\n"));
	goto error;
    }

#if (defined(CONFIG_OMAPV1030) || defined(CONFIG_OMAPV2420) || \
    defined(CONFIG_OMAPV331))
    sc->otg_res = j_bus_alloc_resource(j_device_get_bus(self), 
        SYS_RES_MEMORY, 1);
    if (!sc->otg_res)
    {
        DBG_E(DHCD_INIT, ("OHCI: Could not map memory for OTG "
            "registers\n"));
        goto error;
    }
#endif

    /* Register interrupt handler */
    err = jinterrupt_setup(sc->irq_res, ohci_intr, sc,
        ohci_softintr, sc, &sc->interrupt_h);
    if (err) 
    {
	sc->interrupt_h = NULL;
	DBG_E(DHCD_INIT, ("OHCI: Could not setup interrupt, %d\n", err));
	goto error;
    }
    
    /* Initialize the hardware */
    err = ohci_init(sc);
    if (err)
	goto error;

    sc->sc_flags |= OHCI_DONEINIT;
   
    /* Attach the usb/core driver */
    err = controller_usb_attach(self, &sc->sc_bus.usb_wrap);
    if (err) 
    {
	DBG_E(DHCD_INIT, ("OHCI: USB init failed err=%d\n", err));
	goto error;
    }

    return UWE_OK;

error:
    
    ohci_local_detach(self);
    return err;
}

result_t ohci_local_detach(jdevice_t self)
{
    struct ohci_softc *sc = j_device_get_softc(self);
    jbus_h bus = j_device_get_bus(self);
    result_t rc = UWE_OK;

    DBG_I(DHCD_INIT, ("OHCI: Dettach %p\n", self));

    sc->sc_flags |= OHCI_DYING;

    /* Un-initialize the hardware */
    if (sc->sc_flags & OHCI_DONEINIT)
	ohci_uninit(sc, 0);

    /* Let the dust settle */
    jdelay_ms(300);

    /* Remove interrupt handler */
    if (sc->irq_res && sc->interrupt_h) 
        jinterrupt_teardown(sc->irq_res, sc->interrupt_h);
   
    /* Remove usb/core driver */
    if (sc->sc_bus.usb_wrap) 
    {
	controller_usb_detach(sc->sc_bus.usb_wrap);
	sc->sc_bus.usb_wrap = NULL;
    }
    
    /* Free irq resource */
    if (sc->irq_res) 
    {
	jbus_release_resource(bus, sc->irq_res);
	sc->irq_res = NULL;
    }
    
    /* Free memory resource */
    if (sc->io_res) 
    {
	jbus_release_resource(bus, sc->io_res);
	sc->io_res = NULL;
    }

#if (defined(CONFIG_OMAPV1030) || defined(CONFIG_OMAPV2420))
    /* Free OTG memory resource */
    if (sc->otg_res) 
    {
	jbus_release_resource(bus, sc->otg_res);
	sc->otg_res = NULL;
    }
#endif
    
    if (sc->sc_flags & OHCI_DONEINIT)
        ohci_freemem(sc);

    sc->sc_flags &= ~OHCI_DONEINIT;

    return (rc);
}

result_t ohci_local_suspend(jdevice_t self)
{
    ohci_softc_t *sc = j_device_get_softc(self);
    return controller_usb_suspend(sc->sc_bus.usb_wrap);
}

result_t ohci_local_resume(jdevice_t self)
{
    ohci_softc_t *sc = j_device_get_softc(self);
    return controller_usb_resume(sc->sc_bus.usb_wrap);
}

result_t ohci_local_ioctl(jdevice_t self, drv_ioctl_t ioctl, void *arg)
{
    return ohci_ioctl(self, ioctl, arg);
}

DRIVER_CONTROLLER_DECLARE(ohci_local, sizeof(ohci_softc_t))

