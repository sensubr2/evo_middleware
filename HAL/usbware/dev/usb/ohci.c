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
#include <dev/usb/usb_quirks.h>

#include <dev/usb/ohcireg.h>
#include <dev/usb/ohcivar.h>
#include <dev/usb/root_hub.h>

struct ohci_pipe;

static ohci_soft_ed_t  *ohci_alloc_sed(ohci_softc_t *sc);
static void		ohci_free_sed(ohci_softc_t *sc, ohci_soft_ed_t *sed);

static ohci_soft_td_t  *ohci_alloc_std(ohci_softc_t *sc);
static void		ohci_free_std(ohci_softc_t *sc, ohci_soft_td_t *std);

static ohci_soft_itd_t *ohci_alloc_sitd(ohci_softc_t *sc);
static void		ohci_free_sitd(ohci_softc_t *sc,ohci_soft_itd_t *sitd);

static void		ohci_free_all_dma(ohci_softc_t *sc);

static result_t  	ohci_alloc_std_chain(struct ohci_pipe *opipe,
    ohci_softc_t *sc, uint32_t alen, int_t rd, usbd_xfer_handle xfer,
    ohci_soft_td_t *sp, ohci_soft_td_t **ep);

static result_t  	ohci_open(usbd_pipe_handle pipe);
static void		ohci_poll(struct usbd_bus *bus);
void		ohci_softintr(void *v);
static void		ohci_waitintr(ohci_softc_t *sc, usbd_xfer_handle xfer);

static result_t   	ohci_device_request(usbd_xfer_handle xfer, bool_t full);
static void		ohci_add_ed(ohci_soft_ed_t *sed, ohci_soft_ed_t *head);
static void		ohci_rem_ed(ohci_soft_ed_t *sed, ohci_soft_ed_t *head);
static void		ohci_hash_add_td(ohci_softc_t *sc, ohci_soft_td_t *std);
static void		ohci_hash_rem_td(ohci_softc_t *sc, ohci_soft_td_t *std);
static ohci_soft_td_t  *ohci_hash_find_td(ohci_softc_t *sc, ohci_physaddr_t a);
static void		ohci_hash_add_itd(ohci_softc_t *sc, 
    ohci_soft_itd_t *sitd);
static void		ohci_hash_rem_itd(ohci_softc_t *sc, 
    ohci_soft_itd_t *sitd);
static ohci_soft_itd_t *ohci_hash_find_itd(ohci_softc_t *sc, ohci_physaddr_t a);

result_t   		ohci_setup_isoc(usbd_pipe_handle pipe, int_t ival);
static void		ohci_device_isoc_enter(usbd_xfer_handle);

static result_t  	ohci_allocm(struct usbd_bus *bus, jdma_handle *dma,
    uint32_t size);
static void		ohci_freem(struct usbd_bus *bus, jdma_handle *dma);

static usbd_xfer_handle	ohci_allocx(struct usbd_bus *bus);
static void		ohci_freex(struct usbd_bus *bus, usbd_xfer_handle xfer);
static bool_t		ohci_is_active(struct usbd_bus *bus);
static result_t         ohci_suspend(usbd_bus_handle bus);
static result_t         ohci_resume(usbd_bus_handle bus);

static result_t  	ohci_do_port_change(void *context, uint8_t index, 
    int_t value, bool_t set);
static uint16_t		ohci_get_port_status(void *context, uint8_t index);
static uint16_t		ohci_get_port_change(void *context, uint8_t index);
static void   		ohci_port_interrupt_set(void *context, bool_t enable);

static result_t  	ohci_device_ctrl_start(usbd_xfer_handle xfer);
static void		ohci_device_ctrl_abort(usbd_xfer_handle, result_t);
static void		ohci_device_ctrl_close(usbd_pipe_handle pipe);
static void		ohci_device_ctrl_done(usbd_xfer_handle xfer);

static result_t  	ohci_device_bulk_start(usbd_xfer_handle xfer);
static void		ohci_device_bulk_abort(usbd_xfer_handle, result_t);
static void		ohci_device_bulk_close(usbd_pipe_handle pipe);
static void		ohci_device_bulk_done(usbd_xfer_handle xfer);

static result_t  	ohci_device_intr_start(usbd_xfer_handle xfer);
static void		ohci_device_intr_abort(usbd_xfer_handle, result_t);
static void		ohci_device_intr_close(usbd_pipe_handle pipe);
static void		ohci_device_intr_done(usbd_xfer_handle xfer);

static result_t  	ohci_device_isoc_transfer(usbd_xfer_handle xfer);
static result_t  	ohci_device_isoc_start(usbd_xfer_handle xfer);
static void		ohci_device_isoc_abort(usbd_xfer_handle, result_t);
static void		ohci_device_isoc_close(usbd_pipe_handle pipe);
static void		ohci_device_isoc_done(usbd_xfer_handle xfer);

static result_t  	ohci_device_setintr(ohci_softc_t *sc,
    struct ohci_pipe *pipe, int_t ival);

static void		ohci_close_pipe(usbd_pipe_handle pipe, 
    ohci_soft_ed_t *sed);
static void		ohci_abort_xfer(usbd_xfer_handle xfer, 
    result_t status);

static void		ohci_device_clear_toggle(usbd_pipe_handle pipe);
static void		ohci_noop(usbd_pipe_handle pipe);

#ifdef USB_DEBUG
static void		ohci_dumpregs(ohci_softc_t *sc);
static void		ohci_dump_tds(ohci_soft_td_t *std);
static void		ohci_dump_td(ohci_soft_td_t *std);
static void		ohci_dump_ed(ohci_soft_ed_t *sed);
static void		ohci_dump_itd(ohci_soft_itd_t *sitd);
static void		ohci_dump_itds(ohci_soft_itd_t *sitd);
#endif

#define OWRITE1(sc, r, x) \
    do { j_bus_space_write_1((sc)->io_res, (r), (x)); } while (0)
#define OWRITE2(sc, r, x) \
    do { j_bus_space_write_2((sc)->io_res, (r), (x)); } while (0)
#define OWRITE4(sc, r, x) \
    do { j_bus_space_write_4((sc)->io_res, (r), (x)); } while (0)
#define OREAD1(sc, r) (j_bus_space_read_1((sc)->io_res, (r)))
#define OREAD2(sc, r) (j_bus_space_read_2((sc)->io_res, (r)))
#define OREAD4(sc, r) (j_bus_space_read_4((sc)->io_res, (r)))
    
#define DEVNAME        j_device_get_nameunit(sc->sc_bus.bdev)

#define IS_IN_RANGE(val, start, end) \
	(((start) <= (end)) && ((val) >= (start) && (val) <= (end))) || \
	(((start) >  (end)) && ((val) >= (start) || (val) <= (end)))

#define FLUSH_XFER_CACHE(membuf, length, isread) \
    do { \
        if ((length) && !(isread)) \
                j_cache_flush((membuf), (length)); \
    } while (0)

#define INVALIDATE_XFER_CACHE(membuf, length, isread) \
    do { \
        if ((length) && (isread)) \
                j_cache_invalidate(membuf, length); \
    } while (0)

/* Reverse the bits in a value 0 .. 31 */
static uint8_t revbits[OHCI_NO_INTRS] =
{ 0x00, 0x10, 0x08, 0x18, 0x04, 0x14, 0x0c, 0x1c,
    0x02, 0x12, 0x0a, 0x1a, 0x06, 0x16, 0x0e, 0x1e,
    0x01, 0x11, 0x09, 0x19, 0x05, 0x15, 0x0d, 0x1d,
    0x03, 0x13, 0x0b, 0x1b, 0x07, 0x17, 0x0f, 0x1f };

struct ohci_pipe {
    struct usbd_pipe pipe;
    ohci_soft_ed_t *sed;
    union {
        ohci_soft_td_t *td;
        ohci_soft_itd_t *itd;
    } tail;
    /* Info needed for different pipe kinds. */
    union {
        /* Control pipe */
        struct {
            jdma_handle reqdma;
            uint_t length;
            ohci_soft_td_t *setup, *data, *stat;
        } ctl;
        /* Interrupt pipe */
        struct {
            int_t nslots;
            int_t pos;
        } intr;
        /* Bulk pipe */
        struct {
            uint_t length;
            int_t isread;
        } bulk;
        /* Iso pipe */
        struct iso {
            uint16_t start;
	    uint16_t last;
	    bool_t inuse;
	    bool_t active;
	    uint16_t period;
        } iso;
    } u;
};

#define OHCI_INTR_ENDPT 1

static struct usbd_bus_methods ohci_bus_methods = {
    ohci_open,
    ohci_poll,
    ohci_allocm,
    ohci_freem,
    ohci_allocx,
    ohci_freex,
    ohci_is_active,
    ohci_suspend,
    ohci_resume,
    NULL  /* get_frame_number */
};

static struct root_hub_methods ohci_root_hub_methods = {
    ohci_do_port_change,
    ohci_get_port_status,
    ohci_get_port_change,
    ohci_port_interrupt_set
};

static struct usbd_pipe_methods ohci_device_ctrl_methods = {
    NULL,
    ohci_device_ctrl_start,
    ohci_device_ctrl_abort,
    ohci_device_ctrl_close,
    ohci_noop,
    ohci_device_ctrl_done,
};

static struct usbd_pipe_methods ohci_device_intr_methods = {
    NULL,
    ohci_device_intr_start,
    ohci_device_intr_abort,
    ohci_device_intr_close,
    ohci_device_clear_toggle,
    ohci_device_intr_done,
};

static struct usbd_pipe_methods ohci_device_bulk_methods = {
    NULL,
    ohci_device_bulk_start,
    ohci_device_bulk_abort,
    ohci_device_bulk_close,
    ohci_device_clear_toggle,
    ohci_device_bulk_done,
};

static struct usbd_pipe_methods ohci_device_isoc_methods = {
    ohci_device_isoc_transfer,
    ohci_device_isoc_start,
    ohci_device_isoc_abort,
    ohci_device_isoc_close,
    ohci_noop,
    ohci_device_isoc_done,
};

int_t ohci_uninit(struct ohci_softc *sc, int_t flags)
{
    int_t rv = 0;

    sc->sc_dying = 1;

    OWRITE4(sc, OHCI_INTERRUPT_DISABLE, OHCI_ALL_INTRS);
    OWRITE4(sc, OHCI_CONTROL, OHCI_HCFS_RESET);

#ifdef CONFIG_JTRANSCEIVER
    /* Un-Initialize transceiver */
    trcv_host_uninit(sc->trcv);
#endif

    /* Un-Initialize the root hub */
    root_hub_uninit(&(sc->sc_bus.rootsoftc));

    jdelay_ms(300); /* let stray task complete */

    return (rv);
}

void ohci_freemem(ohci_softc_t *sc)
{
    int_t i;

    for (i = 0; i < OHCI_NO_EDS; i++)
        ohci_free_sed(sc, sc->sc_eds[i]);
    ohci_free_sed(sc, sc->sc_isoc_head);
    ohci_free_sed(sc, sc->sc_bulk_head);
    ohci_free_sed(sc, sc->sc_ctrl_head);

    ohci_free_all_dma(sc);
    jdma_free(sc->sc_hccadma);
    jtask_uninit(sc->sc_tmo_rhsc);
}

ohci_soft_ed_t *ohci_alloc_sed(ohci_softc_t *sc)
{
    ohci_soft_ed_t *sed;
    result_t err;
    int_t i, offs;
    ohci_dma_allocs_t *dmaw;

    if (sc->sc_freeeds == NULL) 
    {
        DBG_V(DHCD_TRANSFER, ("ohci_alloc_sed: allocating chunk\n"));

        dmaw = jmalloc(sizeof(ohci_dma_allocs_t), 0);
        if (!dmaw)
            return (NULL);

        err = jdma_alloc(OHCI_SED_SIZE * OHCI_SED_CHUNK, OHCI_ED_ALIGN,
            0, 0, 0, &dmaw->dma);
        if (err)
            return (NULL);

        LIST_INSERT_HEAD(&(sc->sc_dma_allocs), (dmaw), list);

        for(i = 0; i < OHCI_SED_CHUNK; i++) 
        {
            offs = i * OHCI_SED_SIZE;
            sed = KERNADDR(&dmaw->dma, offs);
            sed->physaddr = DMAADDR(&dmaw->dma, offs);
            sed->next = sc->sc_freeeds;
            sc->sc_freeeds = sed;
        }
    }
    sed = sc->sc_freeeds;
    sc->sc_freeeds = sed->next;
    j_memset(&sed->ed, 0, sizeof(ohci_ed_t));
    sed->next = 0;
    return (sed);
}

void ohci_free_sed(ohci_softc_t *sc, ohci_soft_ed_t *sed)
{
    sed->next = sc->sc_freeeds;
    sc->sc_freeeds = sed;
}

ohci_soft_td_t *ohci_alloc_std(ohci_softc_t *sc)
{
    ohci_soft_td_t *std;
    result_t err;
    int_t i, offs;
    ohci_dma_allocs_t *dmaw;

    if (sc->sc_freetds == NULL) 
    {
        DBG_V(DHCD_TRANSFER, ("ohci_alloc_std: allocating chunk\n"));

        dmaw = jmalloc(sizeof(ohci_dma_allocs_t), 0);
        if (!dmaw)
            return (NULL);

        err = jdma_alloc(OHCI_STD_SIZE * OHCI_STD_CHUNK, OHCI_TD_ALIGN,
            0, 0, 0, &dmaw->dma);
        if (err)
            return (NULL);

        LIST_INSERT_HEAD(&(sc->sc_dma_allocs), (dmaw), list);

        for(i = 0; i < OHCI_STD_CHUNK; i++) 
        {
            offs = i * OHCI_STD_SIZE;
            std = KERNADDR(&dmaw->dma, offs);
            std->physaddr = DMAADDR(&dmaw->dma, offs);
            std->nexttd = sc->sc_freetds;
            sc->sc_freetds = std;
        }
    }

    std = sc->sc_freetds;
    sc->sc_freetds = std->nexttd;
    j_memset(&std->td, 0, sizeof(ohci_td_t));
    std->nexttd = NULL;
    std->xfer = NULL;
    std->flags = 0;
    ohci_hash_add_td(sc, std);

    return (std);
}

void ohci_free_std(ohci_softc_t *sc, ohci_soft_td_t *std)
{
    ohci_hash_rem_td(sc, std);
    std->nexttd = sc->sc_freetds;
    sc->sc_freetds = std;
}

static void ohci_free_all_dma(ohci_softc_t *sc)
{
    ohci_dma_allocs_t *p;

    while ((p = LIST_FIRST(&(sc->sc_dma_allocs))) != NULL)
    {
        LIST_REMOVE(p, list);
        jdma_free(p->dma);
        jfree(p);
    }
}

result_t ohci_alloc_std_chain(struct ohci_pipe *opipe, ohci_softc_t *sc,
    uint32_t alen, int_t rd, usbd_xfer_handle xfer, ohci_soft_td_t *sp, 
    ohci_soft_td_t **ep)
{
    ohci_soft_td_t *next, *cur;
    ohci_physaddr_t dataphys, dataphysend;
    phys_addr vaddr, paddr, *sg_list;
    uint32_t tdflags;
    int_t len, curlen = 0, curr_sg = 0;
    uint16_t flags = xfer->flags;

    if (alen < 4096)
        DBG_V(DHCD_TRANSFER ,("ohci_alloc_std_chain: start len=%ld\n", alen));

    if (!alen)
    {
	vaddr = paddr = dataphys = 0;
	sg_list = NULL;
    }
    else
    {
	vaddr = (phys_addr)xfer->hcd_buffer->vaddr;
	dataphys = paddr = xfer->hcd_buffer->paddr;
	sg_list = xfer->hcd_buffer->sg_list;
    }

    len = alen;
    next = cur = sp;
    dataphysend = OHCI_PAGE(dataphys + len - 1);
    tdflags = htole32((rd ? OHCI_TD_IN : OHCI_TD_OUT) |
	OHCI_TD_NOCC | OHCI_TD_TOGGLE_CARRY);

    for (;alen;) 
    {
        next = ohci_alloc_std(sc);
        if (next == NULL)
            goto nomem;

        /* Do we have a Scatter-Gather list ? Load data from it */
        if (sg_list)
        {
            /* The first block is special, as it may have an offset */
            if (curr_sg == 0)
            {
                dataphys = sg_list[0];
                dataphys += vaddr % PAGE_SIZE;
                curlen = MIN(len, PAGE_SIZE - (vaddr % PAGE_SIZE));
            }
            /* Just put the whole page in the TD */
            else
            {
                dataphys = sg_list[curr_sg];
                curlen = MIN(len, PAGE_SIZE);
            }
            curr_sg++;
        }
        /* If not try the continious physical buffer */
        else if (paddr)
        {
            dataphys += curlen;

            /* The OHCI hardware can handle at most one page crossing. */
            if (OHCI_PAGE(dataphys) == dataphysend ||
                OHCI_PAGE(dataphys) + OHCI_PAGE_SIZE == dataphysend) 
            {
                /* we can handle it in this TD */
                curlen = len;
            } 
            else
            {
                /* must use multiple TDs, fill as much as possible. */
                curlen = 2 * OHCI_PAGE_SIZE -
                    (dataphys & (OHCI_PAGE_SIZE-1));
                /* the length must be a multiple of the max size */
                curlen -= 
                    curlen % UGETW(opipe->pipe.endpoint->edesc->wMaxPacketSize);
            }
        }
#ifdef DEBUG
        else
        {
            DBG_E(DHCD_TRANSFER, ("OHCI: No phys or sg_list in transfer\n"));
            return UWE_PARAM;
        }
#endif
        DBG_X(DHCD_TRANSFER, ("ohci_alloc_std_chain: dataphys=0x%08lx "
            "dataphysend=0x%08lx len=%d curlen=%d\n",
            dataphys, dataphysend,
            len, curlen));
        len -= curlen;

        cur->td.td_flags = tdflags;
        cur->td.td_cbp = htole32(dataphys);
        cur->nexttd = next;
        cur->td.td_nexttd = htole32(next->physaddr);
        cur->td.td_be = htole32(dataphys + curlen - 1);
        cur->len = (uint16_t)curlen;
        cur->flags = OHCI_ADD_LEN;
        cur->xfer = xfer;
        DBG_X(DHCD_TRANSFER, ("ohci_alloc_std_chain: cbp=0x%08lx be=0x%08lx\n",
            dataphys, dataphys + curlen - 1));
        if (len == 0)
            break;
        DBG_X(DHCD_TRANSFER, ("ohci_alloc_std_chain: extend chain\n"));
        cur = next;
    }

    if ((!rd && (flags & USBD_FORCE_SHORT_XFER) &&
        alen % UGETW(opipe->pipe.endpoint->edesc->wMaxPacketSize) == 0) ||
	alen == 0)
    {
        /* Force a 0 length transfer at the end. */

        cur = next;
        next = ohci_alloc_std(sc);
        if (next == NULL)
            goto nomem;

        cur->td.td_flags = tdflags;
        cur->td.td_cbp = 0; /* indicate 0 length packet */
        cur->nexttd = next;
        cur->td.td_nexttd = htole32(next->physaddr);
        cur->td.td_be = ~0;
        cur->len = 0;
        cur->flags = 0;
        cur->xfer = xfer;
        DBG_V(DHCD_TRANSFER, ("ohci_alloc_std_chain: add 0 xfer\n"));
    }
    *ep = cur;

    return UWE_OK;

nomem:
    return UWE_NOMEM;
}

ohci_soft_itd_t *ohci_alloc_sitd(ohci_softc_t *sc)
{
    ohci_soft_itd_t *sitd;
    result_t err;
    int_t i, offs;
    ohci_dma_allocs_t *dmaw;

    if (sc->sc_freeitds == NULL) 
    {
        DBG_V(DHCD_TRANSFER, ("ohci_alloc_sitd: allocating chunk\n"));

        dmaw = jmalloc(sizeof(ohci_dma_allocs_t), 0);
        if (!dmaw)
            return (NULL);

        err = jdma_alloc(OHCI_SITD_SIZE * OHCI_SITD_CHUNK,
            OHCI_ITD_ALIGN, 0, 0, 0, &dmaw->dma);
        if (err)
            return (NULL);

        LIST_INSERT_HEAD(&(sc->sc_dma_allocs), (dmaw), list);

        for(i = 0; i < OHCI_SITD_CHUNK; i++) 
        {
            offs = i * OHCI_SITD_SIZE;
            sitd = KERNADDR(&dmaw->dma, offs);
            sitd->physaddr = DMAADDR(&dmaw->dma, offs);
            sitd->nextitd = sc->sc_freeitds;
            sc->sc_freeitds = sitd;
        }
    }

    sitd = sc->sc_freeitds;
    sc->sc_freeitds = sitd->nextitd;
    j_memset(&sitd->itd, 0, sizeof(ohci_itd_t));
    sitd->nextitd = NULL;
    sitd->xfer = NULL;
    ohci_hash_add_itd(sc, sitd);

#ifdef DIAGNOSTIC
    sitd->isdone = 0;
#endif

    return (sitd);
}

void ohci_free_sitd(ohci_softc_t *sc, ohci_soft_itd_t *sitd)
{
    DBG_X(DHCD_TRANSFER, ("ohci_free_sitd: sitd=%p\n", sitd));

#ifdef DIAGNOSTIC
    if (!sitd->isdone) 
    {
        j_panic("ohci_free_sitd: sitd=%p not done", sitd);
        return;
    }
    /* Warn double free */
    sitd->isdone = 0;
#endif

    ohci_hash_rem_itd(sc, sitd);
    sitd->nextitd = sc->sc_freeitds;
    sc->sc_freeitds = sitd;
}

#if (defined(CONFIG_OMAPV1030) || defined(CONFIG_OMAPV2420) || \
    defined(CONFIG_OMAPV331))

#define OMAP_FS_OTG_SYSCON_1_REG   0x04
#define OMAP_FS_OTG_SYSCON_1_USB0_TRX_MODE_OFF 16
#define OMAP_FS_USBn_TRX_MODE_0 0x0
#define OMAP_FS_USBn_TRX_MODE_1 0x1
#define OMAP_FS_USBn_TRX_MODE_2 0x2
#define OMAP_FS_USBn_TRX_MODE_3 0x3

#define OMAP_FS_OTG_SYSCON_2_REG   0x08
#define OMAP_FS_OTG_SYSCON_2_USBx_SYNCHRO  0x40000000
#define OMAP_FS_OTG_SYSCON_2_UHOST_EN      0x100
#define OMAP_FS_OTG_SYSCON_2_HMC_MODE_HOST_ONE 0x10

static void omap_otg_init(ohci_softc_t *sc)
{
    uint32_t syscon;

#ifdef CONFIG_JOTG
    if (sc->sc_bus.ocd_handle)
        return; 
#endif

    syscon = 
        j_bus_space_read_4(sc->otg_res, OMAP_FS_OTG_SYSCON_1_REG) & 0xFFFF;
#ifdef CONFIG_OMAPV2420
    /* OMAP2420 uses 3 pins connection */
    syscon |= 
        OMAP_FS_USBn_TRX_MODE_2 << OMAP_FS_OTG_SYSCON_1_USB0_TRX_MODE_OFF;
#elif (defined CONFIG_OMAPV1030)
    /* OMAP1030 uses 4 pins connection */
    syscon |= 
        OMAP_FS_USBn_TRX_MODE_1 << OMAP_FS_OTG_SYSCON_1_USB0_TRX_MODE_OFF;
#elif (defined CONFIG_OMAPV331)
    /* OMAP331 uses 6 pins connection */
    syscon |=
        OMAP_FS_USBn_TRX_MODE_3 << OMAP_FS_OTG_SYSCON_1_USB0_TRX_MODE_OFF;
#endif

    j_bus_space_write_4(sc->otg_res, OMAP_FS_OTG_SYSCON_1_REG, syscon);

    syscon = OMAP_FS_OTG_SYSCON_2_HMC_MODE_HOST_ONE |
        OMAP_FS_OTG_SYSCON_2_USBx_SYNCHRO | 
        OMAP_FS_OTG_SYSCON_2_UHOST_EN;
    j_bus_space_write_4(sc->otg_res, OMAP_FS_OTG_SYSCON_2_REG, syscon);

#ifdef CONFIG_OMAPV331
#define OMAP_USB_TRANSCEIVER_CTRL (*(volatile uint32_t *)0xfffe1064)
#define OMAP_CONF_USB0_ISOLATE (1<<3)

    OMAP_USB_TRANSCEIVER_CTRL &= ~(OMAP_CONF_USB0_ISOLATE);
#endif
}
#endif

#ifdef RESERVE_DMA_ALLOCATION
#define OHCI_DMA_1_BLOCK_ALLOC_COUNT 10
#define OHCI_DMA_2_BLOCK_ALLOC_COUNT 5
#endif
result_t ohci_init(ohci_softc_t *sc)
{
    ohci_soft_ed_t *sed, *psed;
    result_t err;
    int_t i;
    uint32_t s, ctl, rwc, ival, hcr, fm, per, rev, desca;
    root_hub_desc_t *root_desc;
#ifdef RESERVE_DMA_ALLOCATION
    jdma_handle dma_1_block_reserv[OHCI_DMA_1_BLOCK_ALLOC_COUNT];
    jdma_handle dma_2_block_reserv[OHCI_DMA_2_BLOCK_ALLOC_COUNT];
#endif

    DBG_I(DHCD_INIT, ("ohci_init: start\n"));

    jprintf("%s:", DEVNAME);

    LIST_INIT(&sc->sc_dma_allocs);
    
#if (defined(CONFIG_OMAPV1030) || defined(CONFIG_OMAPV2420) || \
    defined(CONFIG_OMAPV331))
    omap_otg_init(sc);
#endif

    rev = OREAD4(sc, OHCI_REVISION);
    jprintf(" OHCI version %ld.%ld%s\n", OHCI_REV_HI(rev), OHCI_REV_LO(rev),
        OHCI_REV_LEGACY(rev) ? ", legacy support" : "");

    if (OHCI_REV_HI(rev) != 1 || OHCI_REV_LO(rev) != 0) 
    {
        jprintf("%s: unsupported OHCI revision %ld:%ld\n",
            DEVNAME, OHCI_REV_HI(rev), OHCI_REV_LO(rev));
        sc->sc_bus.usbrev = USBREV_UNKNOWN;
        return UWE_NOTSUP;
    }
    sc->sc_bus.usbrev = USBREV_1_0;

    for (i = 0; i < OHCI_HASH_SIZE; i++)
        LIST_INIT(&sc->sc_hash_tds[i]);
    for (i = 0; i < OHCI_HASH_SIZE; i++)
        LIST_INIT(&sc->sc_hash_itds[i]);

    /* Allocate the HCCA area. */
    if (jdma_alloc(OHCI_HCCA_SIZE, OHCI_HCCA_ALIGN, 0, 0, 0, 
        &sc->sc_hccadma))
    {
        return UWE_NOMEM;
    }

    sc->sc_hcca = KERNADDR(&sc->sc_hccadma, 0);
    j_memset(sc->sc_hcca, 0, OHCI_HCCA_SIZE);

    sc->sc_eintrs = OHCI_NORMAL_INTRS;

    /* Allocate dummy ED that starts the control list. */
    sc->sc_ctrl_head = ohci_alloc_sed(sc);
    if (sc->sc_ctrl_head == NULL) 
    {
        err = UWE_NOMEM;
        goto bad1;
    }
    sc->sc_ctrl_head->ed.ed_flags |= htole32(OHCI_ED_SKIP);

    /* Allocate dummy ED that starts the bulk list. */
    sc->sc_bulk_head = ohci_alloc_sed(sc);
    if (sc->sc_bulk_head == NULL) 
    {
        err = UWE_NOMEM;
        goto bad2;
    }
    sc->sc_bulk_head->ed.ed_flags |= htole32(OHCI_ED_SKIP);

    /* Allocate dummy ED that starts the isochronous list. */
    sc->sc_isoc_head = ohci_alloc_sed(sc);
    if (sc->sc_isoc_head == NULL) 
    {
        err = UWE_NOMEM;
        goto bad3;
    }
    sc->sc_isoc_head->ed.ed_flags |= htole32(OHCI_ED_SKIP);

    /* Allocate all the dummy EDs that make up the interrupt tree. */
    for (i = 0; i < OHCI_NO_EDS; i++) 
    {
        sed = ohci_alloc_sed(sc);
        if (sed == NULL) 
        {
            while (--i >= 0)
                ohci_free_sed(sc, sc->sc_eds[i]);
            err = UWE_NOMEM;
            goto bad4;
        }
        /* All ED fields are set to 0. */
        sc->sc_eds[i] = sed;
        sed->ed.ed_flags |= htole32(OHCI_ED_SKIP);
        if (i != 0)
            psed = sc->sc_eds[(i-1) / 2];
        else
            psed= sc->sc_isoc_head;
        sed->next = psed;
        sed->ed.ed_nexted = htole32(psed->physaddr);
    }
    /*
     * Fill HCCA interrupt table.  The bit reversal is to get
     * the tree set up properly to spread the interrupts.
     */
    for (i = 0; i < OHCI_NO_INTRS; i++)
    {
        sc->sc_hcca->hcca_interrupt_table[revbits[i]] =
            htole32(sc->sc_eds[OHCI_NO_EDS-OHCI_NO_INTRS+i]->physaddr);
    }

#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_INIT) >= DL_EX_VERBOSE) 
    {
        for (i = 0; i < OHCI_NO_EDS; i++) 
        {
            jprintf("ed#%d ", i);
            ohci_dump_ed(sc->sc_eds[i]);
        }
        jprintf("iso ");
        ohci_dump_ed(sc->sc_isoc_head);
    }
#endif

    /* Preserve values programmed by SMM/BIOS but lost over reset. */
    ctl = OREAD4(sc, OHCI_CONTROL);
    rwc = ctl & OHCI_RWC;
    fm = OREAD4(sc, OHCI_FM_INTERVAL);
    desca = OREAD4(sc, OHCI_RH_DESCRIPTOR_A);

    /* Determine in what context we are running. */
    if (ctl & OHCI_IR) 
    {
        /* SMM active, request change */
        DBG_I(DHCD_INIT, ("ohci_init: SMM active, request owner change\n"));
        if ((sc->sc_intre & (OHCI_OC | OHCI_MIE)) ==
            (OHCI_OC | OHCI_MIE))
        {
            OWRITE4(sc, OHCI_INTERRUPT_ENABLE, OHCI_MIE);
        }
        s = OREAD4(sc, OHCI_COMMAND_STATUS);
        OWRITE4(sc, OHCI_COMMAND_STATUS, s | OHCI_OCR);
        for (i = 0; i < 100 && (ctl & OHCI_IR); i++)
        {
            jdelay_ms(2);
            ctl = OREAD4(sc, OHCI_CONTROL);
        }
        OWRITE4(sc, OHCI_INTERRUPT_DISABLE, OHCI_MIE);
        if ((ctl & OHCI_IR) == 0) 
        {
            jprintf("%s: SMM does not respond, resetting\n", DEVNAME);
            OWRITE4(sc, OHCI_CONTROL, OHCI_HCFS_RESET | rwc);
            goto reset;
        }
    } 
    else 
    {
        DBG_I(DHCD_INIT, ("ohci_init: cold started\n"));
reset:
        /* Controller was cold started. */
        jdelay_ms(USB_BUS_RESET_DELAY);
    }

    /*
     * This reset should not be necessary according to the OHCI spec, but
     * without it some controllers do not start.
     */
    DBG_V(DHCD_INIT, ("%s: resetting\n", DEVNAME));
    OWRITE4(sc, OHCI_CONTROL, OHCI_HCFS_RESET | rwc);
    jdelay_ms(USB_BUS_RESET_DELAY);


    if (jtask_init(&sc->sc_tmo_rhsc, TASK_CONTROLLER))
    {
        err = UWE_NOMEM;
        goto bad5;
    }

    /* We now own the host controller and the bus has been reset. */

    OWRITE4(sc, OHCI_COMMAND_STATUS, OHCI_HCR); /* Reset HC */
    /* Nominal time for a reset is 10 us. */
    for (i = 0, hcr = 0xffffffff; i < 10 && hcr; i++) 
    {
        jdelay_us(10);
        hcr = OREAD4(sc, OHCI_COMMAND_STATUS) & OHCI_HCR;
    }
    if (hcr) 
    {
        jprintf("%s: reset timeout\n", DEVNAME); 
        err = UWE_IO;
        goto bad5;
    }
#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_INIT) >= DL_EX_VERBOSE)
        ohci_dumpregs(sc);
#endif

    /* The controller is now in SUSPEND state, we have 2ms to finish. */

    /* Set up HC registers. */
    OWRITE4(sc, OHCI_HCCA, DMAADDR(&sc->sc_hccadma, 0));
    OWRITE4(sc, OHCI_CONTROL_HEAD_ED, sc->sc_ctrl_head->physaddr);
    OWRITE4(sc, OHCI_BULK_HEAD_ED, sc->sc_bulk_head->physaddr);
    /* disable all interrupts and then switch on all desired interrupts */
    OWRITE4(sc, OHCI_INTERRUPT_DISABLE, OHCI_ALL_INTRS);
    /* switch on desired functional features */
    ctl = OREAD4(sc, OHCI_CONTROL);
    ctl &= ~(OHCI_CBSR_MASK | OHCI_LES | OHCI_HCFS_MASK | OHCI_IR);
    ctl |=  OHCI_PLE | OHCI_IE | OHCI_CLE | OHCI_BLE |
        OHCI_RATIO_1_4 | OHCI_HCFS_OPERATIONAL | rwc;
    /* And finally start it! */
    OWRITE4(sc, OHCI_CONTROL, ctl);

    /*
     * The controller is now OPERATIONAL.  Set a some final
     * registers that should be set earlier, but that the
     * controller ignores when in the SUSPEND state.
     */
    ival = OHCI_GET_IVAL(fm);
    fm = (OREAD4(sc, OHCI_FM_INTERVAL) & OHCI_FIT) ^ OHCI_FIT;
    fm |= OHCI_FSMPS(ival) | ival;
    OWRITE4(sc, OHCI_FM_INTERVAL, fm);
    per = OHCI_PERIODIC(ival); /* 90% periodic */
    OWRITE4(sc, OHCI_PERIODIC_START, per);

    /* Fiddle the No OverCurrent Protection bit to avoid chip bug. */
    OWRITE4(sc, OHCI_RH_DESCRIPTOR_A, desca | OHCI_NOCP);

    /* Enable port power and remote-wakeup on port change event */
    OWRITE4(sc, OHCI_RH_STATUS, OHCI_LPSC | OHCI_DRWE); 

    jdelay_ms(OHCI_ENABLE_POWER_DELAY);
    OWRITE4(sc, OHCI_RH_DESCRIPTOR_A, desca);

    /*
     * The AMD756 requires a delay before re-reading the register,
     * otherwise it will occasionally report 0 ports.
     */
    sc->sc_noport = 0;
    for (i = 0; i < 10 && sc->sc_noport == 0; i++) 
    {
        jdelay_ms(OHCI_READ_DESC_DELAY);
        sc->sc_noport = OHCI_GET_NDP(OREAD4(sc, OHCI_RH_DESCRIPTOR_A));
    }

#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_INIT) >= DL_EX_VERBOSE)
        ohci_dumpregs(sc);
#endif

    /* Set up the bus struct. */
    sc->sc_bus.methods = &ohci_bus_methods;
    sc->sc_bus.pipe_size = sizeof(struct ohci_pipe);

#ifdef CONFIG_JTRANSCEIVER
    /* Init transceiver */
    err = trcv_host_init(sc->sc_bus.bdev, sc->sc_noport, &sc->trcv);
    if (err)
    {
        sc->trcv = NULL;
        DBG_E(DHCD_INIT, ("ohci_init: Transceiver init failed, err=%d\n", err));
        goto bad5;
    }
#endif

    /* OHCI driver supports both single physical buffer and SG list transfers */
    sc->sc_bus.support_map |= (HCD_DATA_PHYS | HCD_DATA_SG);

    /* Init root hub descriptor */
    root_desc = &sc->sc_bus.root_desc;
    root_desc->noport 	= sc->sc_noport;
    root_desc->speed 	= USB_SPEED_FULL;
    root_desc->self_powered = 1;
    root_desc->pwr_on_2_pwr_good = 200;

    /* Init the root hub */
    root_hub_init(&(sc->sc_bus.rootsoftc), &ohci_root_hub_methods,
        root_desc, sc); 

#ifdef RESERVE_DMA_ALLOCATION
    /* reserve dma memory in the pool to avoid having to allocate under DSR
     * or ISR
     */
    for (i = 0; i < OHCI_DMA_1_BLOCK_ALLOC_COUNT; ++i)
    {
        jdma_handle tmp;
        if (!jdma_alloc(4096, OHCI_HCCA_ALIGN, 0, 0, 0, &tmp))
            dma_1_block_reserv[i] = tmp;
        else
            DBG_E(DHCD_INIT, ("ohci_init error reserving 4096 bytes\n"));
    }
    for (i = 0; i < OHCI_DMA_1_BLOCK_ALLOC_COUNT; ++i)
    {
        jdma_free(dma_1_block_reserv[i]);
    }

    for (i = 0; i < OHCI_DMA_2_BLOCK_ALLOC_COUNT; ++i)
    {
        jdma_handle tmp;
        if (!jdma_alloc(4096 * 2, OHCI_HCCA_ALIGN, 0, 0, 0, &tmp))
            dma_2_block_reserv[i] = tmp;
        else
            DBG_E(DHCD_INIT, ("ohci_init error reserving 2 * 4096 bytes\n"));
    }
    for (i = 0; i < OHCI_DMA_2_BLOCK_ALLOC_COUNT; ++i)
    {
        jdma_free(dma_2_block_reserv[i]);
    }
#endif

    /* Finally, turn on interrupts. */
    DBG_V(DHCD_INIT, ("ohci_init: enabling\n"));
    OWRITE4(sc, OHCI_INTERRUPT_ENABLE, sc->sc_eintrs | OHCI_MIE);

    return UWE_OK;

bad5:
    for (i = 0; i < OHCI_NO_EDS; i++)
        ohci_free_sed(sc, sc->sc_eds[i]);
bad4:
    ohci_free_sed(sc, sc->sc_isoc_head);
bad3:
    ohci_free_sed(sc, sc->sc_bulk_head);
bad2:
    ohci_free_sed(sc, sc->sc_ctrl_head);
bad1:
    jdma_free(sc->sc_hccadma);
    return (err);
}

result_t ohci_allocm(struct usbd_bus *bus, jdma_handle *dma, uint32_t size)
{
    if (jdma_alloc(size, 0, 0, 0, M_CACHABLE, dma))
	return UWE_NOMEM;
    return UWE_OK;
}

void ohci_freem(struct usbd_bus *bus, jdma_handle *dma)
{
    jdma_free(*dma);
}

usbd_xfer_handle ohci_allocx(struct usbd_bus *bus)
{
    usbd_xfer_handle xfer;

    xfer = (usbd_xfer_handle)jmalloc(sizeof(struct ohci_xfer), M_ZERO);

    if (!xfer)
        j_panic("ohci_allocx: cannot alloc new xfer\n");

    return xfer;
}

void ohci_freex(struct usbd_bus *bus, usbd_xfer_handle xfer)
{
    jfree((void *)xfer);
}

bool_t ohci_is_active(struct usbd_bus *bus)
{
    struct ohci_softc *sc = (struct ohci_softc *)bus;
    return (!sc->sc_dying);
}

/*
 * Handle suspend/resume.
 *
 * We need to switch to polling mode here, because this routine is
 * called from an interupt context.  This is all right since we
 * are almost suspended anyway.
 */
static result_t ohci_suspend(usbd_bus_handle bus)
{
    ohci_softc_t *sc = (ohci_softc_t *)bus;
    uint32_t ctl;

    DBG_I(DHCD_POWER, ("%s: Suspend [%d]\n", DEVNAME, sc->sc_suspended));

    if (sc->sc_suspended)
    {
	DBG_I(DHCD_POWER, ("OHCI: Already suspended\n"));
	return UWE_OK;
    }

    /* Get controller status except the state */
    ctl = OREAD4(sc, OHCI_CONTROL) & ~OHCI_HCFS_MASK;

    if (sc->sc_intre == 0) 
    {
        /*
         * Preserve register values, in case that APM BIOS
         * does not recover them.
         */
        sc->sc_intre = OREAD4(sc, OHCI_INTERRUPT_ENABLE);
    }

    /* Set state to suspended */
    ctl |= OHCI_HCFS_SUSPEND;
    OWRITE4(sc, OHCI_CONTROL, ctl);
   
    /* Enable port change as a Remote Wakeup event */
    sc->sc_eintrs |= OHCI_RD;
    OWRITE4(sc, OHCI_RH_STATUS, OHCI_DRWE); 
    OWRITE4(sc, OHCI_INTERRUPT_DISABLE, sc->sc_intre | sc->sc_eintrs);
    OWRITE4(sc, OHCI_INTERRUPT_ENABLE, 
	OHCI_RD | OHCI_UE | OHCI_OC | OHCI_MIE);

    sc->sc_suspended = 1;
    
    /* Wait minimal suspend time */
    jdelay_ms(USB_RESUME_WAIT);
    
    return UWE_OK;
}

static result_t ohci_resume(usbd_bus_handle bus)
{
    ohci_softc_t *sc = (ohci_softc_t *)bus;
    uint32_t ctl;

    DBG_I(DHCD_POWER, ("%s: Resume [%d]\n", DEVNAME, sc->sc_suspended));

    if (!sc->sc_suspended)
    {
	DBG_I(DHCD_POWER, ("OHCI: Not suspended\n"));
	return UWE_OK;
    }

    sc->sc_suspended = 0;
    
    /* Disable port change as a Remote Wakeup event */
    sc->sc_eintrs &= ~OHCI_RD;
    OWRITE4(sc, OHCI_RH_STATUS, OHCI_CRWE); 
    OWRITE4(sc, OHCI_INTERRUPT_DISABLE, OHCI_RD);

    /* Some broken BIOSes do not recover these values */
    OWRITE4(sc, OHCI_HCCA, DMAADDR(&sc->sc_hccadma, 0));
    OWRITE4(sc, OHCI_CONTROL_HEAD_ED, sc->sc_ctrl_head->physaddr);
    OWRITE4(sc, OHCI_BULK_HEAD_ED, sc->sc_bulk_head->physaddr);
    
    ctl = OREAD4(sc, OHCI_CONTROL);

    /* If we were in SUSPEND state move to RESUME state */
    if ((ctl & OHCI_HCFS_MASK) == OHCI_HCFS_SUSPEND)
    {
	/* Set state to RESUME */
	ctl = (ctl & ~OHCI_HCFS_MASK) | OHCI_HCFS_RESUME;
	OWRITE4(sc, OHCI_CONTROL, ctl);

	/* Update the control register */
	ctl = OREAD4(sc, OHCI_CONTROL);
    }
#ifdef DEBUG
    else
	DBG_I(DHCD_POWER, ("OHCI: Skip resume setting, not in SUSPEND\n"));
#endif

    /* Make sure we are in RESUME state */
    if ((ctl & OHCI_HCFS_MASK) != OHCI_HCFS_RESUME)
    {
	DBG_E(DHCD_POWER, ("OHCI: Cannot resume, not in RESUME state %02lx\n",
	    ctl & OHCI_HCFS_MASK));
	return UWE_INVAL;
    }

    /* Wait for bus to resume */
    jdelay_ms(USB_RESUME_DELAY);

    /* Set state to OPERATIONAL */
    ctl = (ctl & ~OHCI_HCFS_MASK) | OHCI_HCFS_OPERATIONAL;
    OWRITE4(sc, OHCI_CONTROL, ctl);

    /* Allow controller to start */
    jdelay_ms(USB_RESUME_RECOVERY);

    if (sc->sc_intre)
    {
        OWRITE4(sc, OHCI_INTERRUPT_ENABLE,
            sc->sc_intre & (OHCI_ALL_INTRS | OHCI_MIE));
        
	sc->sc_eintrs = sc->sc_intre;
        sc->sc_intre = 0;
    }
    
    return UWE_OK;
}

#ifdef USB_DEBUG
void ohci_dumpregs(ohci_softc_t *sc)
{
    DBG_E(DHCD_TRANSFER, ("ohci_dumpregs: rev=0x%08lx control=0x%08lx "
	"command=0x%08lx\n",
	OREAD4(sc, OHCI_REVISION),
	OREAD4(sc, OHCI_CONTROL),
	OREAD4(sc, OHCI_COMMAND_STATUS)));
    DBG_E(DHCD_TRANSFER, 
	("               intrstat=0x%08lx intre=0x%08lx intrd=0x%08lx\n",
	OREAD4(sc, OHCI_INTERRUPT_STATUS),
	OREAD4(sc, OHCI_INTERRUPT_ENABLE),
	OREAD4(sc, OHCI_INTERRUPT_DISABLE)));
    DBG_E(DHCD_TRANSFER, 
	("               hcca=0x%08lx percur=0x%08lx ctrlhd=0x%08lx\n",
	OREAD4(sc, OHCI_HCCA),
	OREAD4(sc, OHCI_PERIOD_CURRENT_ED),
	OREAD4(sc, OHCI_CONTROL_HEAD_ED)));
    DBG_E(DHCD_TRANSFER, 
	("               ctrlcur=0x%08lx bulkhd=0x%08lx bulkcur=0x%08lx\n",
	OREAD4(sc, OHCI_CONTROL_CURRENT_ED),
	OREAD4(sc, OHCI_BULK_HEAD_ED),
	OREAD4(sc, OHCI_BULK_CURRENT_ED)));
    DBG_E(DHCD_TRANSFER, 
	("               done=0x%08lx fmival=0x%08lx fmrem=0x%08lx\n",
	OREAD4(sc, OHCI_DONE_HEAD),
	OREAD4(sc, OHCI_FM_INTERVAL),
	OREAD4(sc, OHCI_FM_REMAINING)));
    DBG_E(DHCD_TRANSFER, 
	("               fmnum=0x%08lx perst=0x%08lx lsthrs=0x%08lx\n",
	OREAD4(sc, OHCI_FM_NUMBER),
	OREAD4(sc, OHCI_PERIODIC_START),
	OREAD4(sc, OHCI_LS_THRESHOLD)));
    DBG_E(DHCD_TRANSFER, 
	("               desca=0x%08lx descb=0x%08lx stat=0x%08lx\n",
	OREAD4(sc, OHCI_RH_DESCRIPTOR_A),
	OREAD4(sc, OHCI_RH_DESCRIPTOR_B),
	OREAD4(sc, OHCI_RH_STATUS)));
    DBG_E(DHCD_TRANSFER, 
	("               port1=0x%08lx port2=0x%08lx\n",
	OREAD4(sc, OHCI_RH_PORT_STATUS(1)),
	OREAD4(sc, OHCI_RH_PORT_STATUS(2))));
    DBG_E(DHCD_TRANSFER, 
	("         HCCA: frame_number=0x%04lx done_head=0x%08lx\n",
	le32toh(sc->sc_hcca->hcca_frame_number),
	le32toh(sc->sc_hcca->hcca_done_head)));
}
#endif

static int_t ohci_intr1(ohci_softc_t *);

int_t ohci_intr(void *p)
{
    ohci_softc_t *sc = p;

    if (sc == NULL || sc->sc_dying)
	return (0);

    /* If we get an interrupt while polling, then just ignore it. */
    if (sc->sc_bus.use_polling) 
    {
#ifdef DIAGNOSTIC
	jprintf("ohci_intr: ignored interrupt while polling\n");
#endif
	/* for level triggered intrs, should do something to ack */
	OWRITE4(sc, OHCI_INTERRUPT_STATUS,
	    OREAD4(sc, OHCI_INTERRUPT_STATUS));

	return (0);
    }

    return (ohci_intr1(sc));
}

static int_t ohci_intr1(ohci_softc_t *sc)
{
    uint32_t intrs, eintrs;
    int_t rc = 0;

    DBG_I(DHCD_INTR, ("ohci_intr1: enter\n"));

    /* In case the interrupt occurs before initialization has completed. */
    if (sc == NULL || sc->sc_hcca == NULL) 
    {
#ifdef DIAGNOSTIC
        DBG_W(DHCD_INTR, ("ohci_intr: sc->sc_hcca == NULL\n"));
#endif
        return (0);
    }

    intrs = OREAD4(sc, OHCI_INTERRUPT_STATUS);
    if (!intrs)
        return (ISR_NOT_RECOGNIZED);

    /* Acknowledge */
    OWRITE4(sc, OHCI_INTERRUPT_STATUS, intrs & ~(OHCI_MIE|OHCI_WDH)); 
    eintrs = intrs & sc->sc_eintrs;
    if (!eintrs)
        return (0);

    sc->sc_bus.intr_context++;
    sc->sc_bus.no_intrs++;
    DBG_I(DHCD_INTR, ("ohci_intr: sc=%p intrs=0x%x(0x%lx) eintrs=0x%x\n",
        sc, (uint_t)intrs, OREAD4(sc, OHCI_INTERRUPT_STATUS),
        (uint_t)eintrs));

    if (sc->sc_overrun_cnt_ignore)
        sc->sc_overrun_cnt_ignore --;

    if (eintrs & OHCI_SO) 
    {
        sc->sc_overrun_cnt++;

        if (sc->sc_overrun_cnt > OHCI_OVERRUN_WARNING &&
            !sc->sc_overrun_cnt_ignore) 
        {
            jprintf("%s: %u scheduling overruns\n",
                DEVNAME, sc->sc_overrun_cnt);
            sc->sc_overrun_cnt = 0;
            sc->sc_overrun_cnt_ignore = OHCI_OVERRUN_WARNING_SKIPS;
        }
        eintrs &= ~OHCI_SO;
    }
    if (eintrs & OHCI_WDH) 
    {
        /*
         * We block the interrupt below, and reenable it later from
         * ohci_softintr().
         */
        rc = ISR_CALL_SOFT_INTR;
    }
    if (eintrs & OHCI_RD)
    {
        DBG_I(DHCD_INTR, ("%s: resume detect\n", DEVNAME));
        sc->sc_flags |= OHCI_RESUME; 
        rc = ISR_CALL_SOFT_INTR;
    }

    if (eintrs & OHCI_UE) 
    {
        jprintf("%s: unrecoverable error, controller halted\n", DEVNAME);
        OWRITE4(sc, OHCI_CONTROL, OHCI_HCFS_RESET);
    }
    if (eintrs & OHCI_RHSC) 
    {
        /*
         * We block the interrupt below, and reenable it later from
         * a timeout.
         */
	    sc->sc_flags |= OHCI_ENB_INTR_ONLY; 
	    rc = ISR_CALL_SOFT_INTR;
	}

    sc->sc_bus.intr_context--;

    if (eintrs != 0) 
    {
        /* Block unprocessed interrupts. */
        OWRITE4(sc, OHCI_INTERRUPT_DISABLE, eintrs);
        sc->sc_eintrs &= ~eintrs;
	DBG_V(DHCD_INTR, ("%s: blocking intrs 0x%lx\n", DEVNAME, eintrs));
    }

    return rc;
}

#ifdef DEBUG
const char *ohci_cc_strs[] = {
    "NO_ERROR",
    "CRC",
    "BIT_STUFFING",
    "DATA_TOGGLE_MISMATCH",
    "STALL",
    "DEVICE_NOT_RESPONDING",
    "PID_CHECK_FAILURE",
    "UNEXPECTED_PID",
    "DATA_OVERRUN",
    "DATA_UNDERRUN",
    "BUFFER_OVERRUN",
    "BUFFER_UNDERRUN",
    "reserved",
    "reserved",
    "NOT_ACCESSED",
    "NOT_ACCESSED"
};
#endif

void ohci_softintr(void *v)
{
    ohci_softc_t *sc = (ohci_softc_t *)v;
    ohci_soft_itd_t *sitd, *sidone, *sitdnext;
    ohci_soft_td_t  *std,  *sdone,  *stdnext;
    usbd_xfer_handle xfer;
    struct ohci_pipe *opipe;
    int_t len, cc;
    int_t i, j, actlen, iframes, uedir;
    ohci_physaddr_t done;

    DBG_V(DHCD_INTR, ("ohci_softintr: enter\n"));

    if (sc->sc_flags & OHCI_RESUME)
    {
	sc->sc_flags &= ~OHCI_RESUME;

	/* Resume the controller */
	controller_usb_resume_self(sc->sc_bus.usb_wrap); 

	/* Notify root hub */
	root_hub_port_change(&(sc->sc_bus.rootsoftc));

	/* Nothing more, we were suspended after all.. */
	return;
    }

    if (sc->sc_suspended)
    {
	DBG_W(DHCD_POWER, ("OHCI: Strange, someone wanted processing "
	    "in suspend..\n"));
	return;
    }

    if (sc->sc_flags & OHCI_ENB_INTR_ONLY)
    {
        DBG_I(DHCD_INTR, ("OHCI: Root hub port change detected\n"));
	sc->sc_flags &= ~OHCI_ENB_INTR_ONLY;
	root_hub_port_change(&(sc->sc_bus.rootsoftc));
    }

    sc->sc_bus.intr_context++;

    done = le32toh(sc->sc_hcca->hcca_done_head) & ~OHCI_DONE_INTRS;
    sc->sc_hcca->hcca_done_head = 0;
    OWRITE4(sc, OHCI_INTERRUPT_STATUS, OHCI_WDH);
    sc->sc_eintrs |= OHCI_WDH;
    OWRITE4(sc, OHCI_INTERRUPT_ENABLE, OHCI_WDH);

    /* Reverse the done list. */
    for (sdone = NULL, sidone = NULL; done != 0; ) 
    {
        std = ohci_hash_find_td(sc, done);
        if (std != NULL) 
        {
            std->dnext = sdone;
            done = le32toh(std->td.td_nexttd);
            sdone = std;
            DBG_V(DHCD_INTR, ("add TD %p\n", std));
            continue;
        }
        sitd = ohci_hash_find_itd(sc, done);
        if (sitd != NULL) 
        {
            sitd->dnext = sidone;
            done = le32toh(sitd->itd.itd_nextitd);
            sidone = sitd;
            DBG_V(DHCD_INTR, ("add ITD %p\n", sitd));
            continue;
        }
        j_panic("ohci_softintr: addr 0x%08lx not found", (uint32_t)done);
    }

    DBG_X(DHCD_INTR, ("ohci_softintr: sdone=%p sidone=%p\n", sdone, sidone));

#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_INTR) >= DL_EX_VERBOSE) 
    {
        DBG_X(DHCD_INTR, ("ohci_process_done: TD done:\n"));
        ohci_dump_tds(sdone);
    }
#endif

    for (std = sdone; std; std = stdnext) 
    {
        xfer = std->xfer;
        stdnext = std->dnext;
        DBG_V(DHCD_INTR, ("ohci_process_done: std=%p xfer=%p hcpriv=%p\n",
            std, xfer, (xfer ? xfer->hcpriv : NULL)));
        if (xfer == NULL) 
        {
            /*
             * xfer == NULL: There seems to be no xfer associated
             * with this TD. It is tailp that happened to end up on
             * the done queue.
             * Shouldn't happen, but some chips are broken(?).
             */
            continue;
        }
        if (xfer->status == UWE_ABORTED ||
            xfer->status == UWE_TIMEDOUT ||
            xfer->pipe->aborting) 
        {
            DBG_I(DHCD_INTR, ("ohci_process_done: cancel/timeout %p\n", xfer));
            /* Handled by abort routine. */
            continue;
        }

        len = std->len;
        if (std->td.td_cbp != 0)
            len -= le32toh(std->td.td_be) - le32toh(std->td.td_cbp) + 1;
        DBG_X(DHCD_INTR, ("ohci_process_done: len=%d, flags=0x%x\n", len,
            std->flags));
        if (std->flags & OHCI_ADD_LEN)
            xfer->actlen += len;

        cc = OHCI_TD_GET_CC(le32toh(std->td.td_flags));
        if (cc == OHCI_CC_NO_ERROR) 
        {
	    xfer->hcpriv = std->nexttd;

            if (std->flags & OHCI_CALL_DONE) 
            {
                xfer->status = UWE_OK;
                /* Invalidate cache if needed */
                INVALIDATE_XFER_CACHE(xfer->hcd_buffer, xfer->length, 
                    (UE_GET_DIR(
                    xfer->pipe->endpoint->edesc->bEndpointAddress) ==
                    UE_DIR_IN)? 1 : 0);
                usb_transfer_complete(xfer);
            }

            ohci_free_std(sc, std);
        } 
        else
        {
            /*
             * Endpoint is halted.  First unlink all the TDs
             * belonging to the failed transfer, and then restart
             * the endpoint.
             */
            ohci_soft_td_t *p, *n;
            opipe = (struct ohci_pipe *)xfer->pipe;

            DBG_V(DHCD_INTR, 
                ("ohci_process_done: error cc=%ld (%s)\n",
                OHCI_TD_GET_CC(le32toh(std->td.td_flags)),
                ohci_cc_strs[OHCI_TD_GET_CC(le32toh(std->td.td_flags))]));

            /* remove TDs */
            for (p = std; p->xfer == xfer; p = n) 
            {
                n = p->nexttd;
                ohci_free_std(sc, p);
            }

            /* Clear halt, keep the last toggle */
            opipe->sed->ed.ed_headp &= OHCI_TOGGLECARRY;

            /* Set tail as the first TD */
            opipe->sed->ed.ed_headp |= (htole32(p->physaddr) & OHCI_HEADMASK);

            /* Let it rip ! */
            OWRITE4(sc, OHCI_COMMAND_STATUS, OHCI_CLF);

            if (cc == OHCI_CC_STALL)
            {
                xfer->status = UWE_STALLED;
            }
            else if (cc == OHCI_CC_DATA_UNDERRUN)
            {
                uint8_t type = xfer->pipe->endpoint->edesc->bmAttributes &
		            UE_XFERTYPE;

                if (type == UE_CONTROL)
                {
                    result_t err;

                    err = ohci_device_request(xfer, 0);

                   if (err == UWE_OK || err == UWE_INPROGRESS)
                        continue;

                    xfer->status = err;
                }
                else
                    xfer->status = UWE_OK;
	        }
            else
            {
                DBG_W(DHCD_TRANSFER, ("OHCI: TD done with CC = %x\n", cc));
                    xfer->status = UWE_IO;
            }
            usb_transfer_complete(xfer);
        }
    }

#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_INTR) >= DL_EX_VERBOSE)
    {
        DBG_E(DHCD_INTR, ("ohci_softintr: ITD done:\n"));
        ohci_dump_itds(sidone);
    }
#endif

    for (sitd = sidone; sitd != NULL; sitd = sitdnext) 
    {
        xfer = sitd->xfer;
        sitdnext = sitd->dnext;
        DBG_V(DHCD_INTR, ("ohci_process_done: sitd=%p xfer=%p hcpriv=%p\n",
            sitd, xfer, xfer ? xfer->hcpriv : 0));
        if (xfer == NULL)
            continue;
        if (xfer->status == UWE_ABORTED ||
            xfer->status == UWE_TIMEDOUT ||
            xfer->pipe->aborting) 
        {
            DBG_I(DHCD_INTR, ("ohci_process_done: cancel/timeout %p\n",
                xfer));
            /* Handled by abort routine. */
            continue;
        }
#ifdef DIAGNOSTIC
        if (sitd->isdone)
            jprintf("ohci_softintr: sitd=%p is done\n", sitd);
        sitd->isdone = 1;
#endif
        if (sitd->flags & OHCI_CALL_DONE) 
        {
            ohci_soft_itd_t *next;
	    struct iso *iso;
	    uint32_t curr;

            opipe = (struct ohci_pipe *)xfer->pipe;
	    iso = &opipe->u.iso;
	    iso->inuse -= xfer->nframes;
            uedir = UE_GET_DIR(xfer->pipe->endpoint->edesc->bEndpointAddress);
            xfer->status = UWE_OK;
            actlen = 0;
            for (i = 0, sitd = xfer->hcpriv;; sitd = next) 
            {
                next = sitd->nextitd;
                if (OHCI_ITD_GET_CC(le32toh(sitd->itd.itd_flags)) != 
                    OHCI_CC_NO_ERROR)
                {
		    xfer->status = UWE_IO;
                }
                /* For input, update frlengths with actual */
                if (uedir == UE_DIR_IN) 
                {
                    iframes = OHCI_ITD_GET_FC(le32toh(sitd->itd.itd_flags));
                    for (j = 0; j < iframes; i++, j++) 
                    {
                        uint8_t cc;
                        len = le16toh(sitd->itd.itd_offset[j]);
                        cc = OHCI_ITD_PSW_GET_CC(len) & OHCI_CC_MASK;
                        if (cc && cc != OHCI_CC_DATA_UNDERRUN)
                            len = 0;
                        else
                            len = OHCI_ITD_PSW_LENGTH(len);

                        xfer->frlengths[i] = (uint16_t)len;
                        actlen += len;
                    }
                }
                if (sitd->flags & OHCI_CALL_DONE)
                    break;
                ohci_free_sitd(sc, sitd);
            }

	    /* Re-calculate when our pending isoc chain starts */
	    curr = le32toh(sc->sc_hcca->hcca_frame_number);
	 
	    /* Are we still withing the iso active transfers window ? */
	    if (IS_IN_RANGE(curr, iso->start, iso->last + 5))
		iso->start = curr;
	    else
		iso->active = 0;

	    ohci_free_sitd(sc, sitd);
	    if (uedir == UE_DIR_IN && xfer->status == UWE_OK)
		xfer->actlen = actlen;
	    xfer->hcpriv = NULL;

            /* Invalidate cache if needed */
            INVALIDATE_XFER_CACHE(xfer->hcd_buffer, xfer->length, 
                (uedir == UE_DIR_IN) ? 1 : 0);

	    usb_transfer_complete(xfer);
	}
    }

    sc->sc_bus.intr_context--;
    DBG_V(DHCD_INTR,("ohci_softintr: done:\n"));
}

void ohci_device_ctrl_done(usbd_xfer_handle xfer)
{
    DBG_I(DHCD_TRANSFER, ("ohci_device_ctrl_done: xfer=%p\n", xfer));

#ifdef DIAGNOSTIC
    if (!(xfer->rqflags & URQ_REQUEST)) 
        j_panic("ohci_device_ctrl_done: not a request");
#endif
}

void ohci_device_intr_done(usbd_xfer_handle xfer)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)xfer->pipe;
    ohci_softc_t *sc = (ohci_softc_t *)opipe->pipe.device->bus;
    ohci_soft_ed_t *sed = opipe->sed;
    ohci_soft_td_t *data, *tail;
    int_t isread, endpt;

    DBG_I(DHCD_TRANSFER, ("ohci_device_intr_done: xfer=%p, actlen=%ld\n",
        xfer, xfer->actlen));

    if (xfer->pipe->repeat) 
    {
        data = opipe->tail.td;
        tail = ohci_alloc_std(sc); 
	endpt = xfer->pipe->endpoint->edesc->bEndpointAddress;
	isread = UE_GET_DIR(endpt) == UE_DIR_IN;
        if (tail == NULL) 
        {
            xfer->status = UWE_NOMEM;
            return;
        }
        tail->xfer = NULL;

        data->td.td_flags = htole32(
	    isread ? OHCI_TD_IN : OHCI_TD_OUT |
            OHCI_TD_NOCC |
            OHCI_TD_SET_DI(1) | OHCI_TD_TOGGLE_CARRY);
        data->td.td_flags |= htole32(OHCI_TD_R);
        data->td.td_cbp = htole32(xfer->hcd_buffer->paddr);
        data->nexttd = tail;
        data->td.td_nexttd = htole32(tail->physaddr);
        data->td.td_be = htole32(le32toh(data->td.td_cbp) + xfer->length - 1);
        data->len = (uint16_t)xfer->length;
        data->xfer = xfer;
        data->flags = OHCI_CALL_DONE | OHCI_ADD_LEN;
        xfer->hcpriv = data;
        xfer->actlen = 0;

        sed->ed.ed_tailp = htole32(tail->physaddr);
        opipe->tail.td = tail;
    }
}

void ohci_device_bulk_done(usbd_xfer_handle xfer)
{
    DBG_I(DHCD_TRANSFER ,("ohci_device_bulk_done: xfer=%p, actlen=%ld\n",
        xfer, xfer->actlen));
}

/*
 * Wait here until controller claims to have an interrupt.
 * Then call ohci_intr and return.  Use timeout to avoid waiting
 * too long.
 */
void ohci_waitintr(ohci_softc_t *sc, usbd_xfer_handle xfer)
{
    int_t timo;
    uint32_t intrs;

    xfer->status = UWE_INPROGRESS;
    for (timo = xfer->timeout; timo >= 0; timo--) 
    {
        jdelay_ms(2);
        if (sc->sc_dying)
            break;
        intrs = OREAD4(sc, OHCI_INTERRUPT_STATUS) & sc->sc_eintrs;
        DBG_X(DHCD_INTR, ("ohci_waitintr: 0x%04lx\n", intrs));
#ifdef USB_DEBUG
        if (DBG_GET_LEVEL(DHCD_INTR) >= DL_EX_VERBOSE)
            ohci_dumpregs(sc);
#endif
        if (intrs) 
        {
            ohci_intr1(sc);
            if (xfer->status != UWE_INPROGRESS)
                return;
        }
    }

    /* Timeout */
    DBG_W(DHCD_INTR, ("ohci_waitintr: timeout\n"));
    xfer->status = UWE_TIMEDOUT;
    usb_transfer_complete(xfer);
}

void ohci_poll(struct usbd_bus *bus)
{
    ohci_softc_t *sc = (ohci_softc_t *)bus;
#ifdef USB_DEBUG
    static int_t last;
    int_t new;
    new = OREAD4(sc, OHCI_INTERRUPT_STATUS);
    if (new != last) 
    {
        DBG_I(DHCD_INTR, ("ohci_poll: intrs=0x%04x\n", new));
        last = new;
    }
#endif

    if (OREAD4(sc, OHCI_INTERRUPT_STATUS) & sc->sc_eintrs)
        ohci_intr1(sc);
}

result_t ohci_device_request(usbd_xfer_handle xfer, bool_t full)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)xfer->pipe;
    usb_device_request_t *req = &xfer->request;
    usbd_device_handle dev = opipe->pipe.device;
    ohci_softc_t *sc = (ohci_softc_t *)dev->bus;
    int_t addr = dev->address;
    ohci_soft_td_t *setup, *stat, *next, *tail;
    ohci_soft_ed_t *sed;
    int_t isread;
    int_t len;
    result_t err;

    isread = req->bmRequestType & UT_READ;
    len = UGETW(req->wLength);

    DBG_I(DHCD_TRANSFER, ("ohci_device_control type=0x%02x, request=0x%02x, "
        "wValue=0x%04x, wIndex=0x%04x len=%d, addr=%d, endpt=%d\n",
        req->bmRequestType, req->bRequest, UGETW(req->wValue),
        UGETW(req->wIndex), len, addr,
        opipe->pipe.endpoint->edesc->bEndpointAddress));
    
    /* Flush cache if needed */    
    FLUSH_XFER_CACHE(xfer->hcd_buffer, len, isread);

    setup = opipe->tail.td;
	
    if (!full)
	stat = setup;
    else
    {
	stat = ohci_alloc_std(sc);
	if (stat == NULL) 
	{
	    err = UWE_NOMEM;
	    goto bad1;
	}
    }
    tail = ohci_alloc_std(sc);
    if (tail == NULL) 
    {
        err = UWE_NOMEM;
        goto bad2;
    }
    tail->xfer = NULL;

    sed = opipe->sed;
    opipe->u.ctl.length = len;

    /* Update device address and length since they may have changed
       during the setup of the control pipe in usbd_new_device(). */
    sed->ed.ed_flags = htole32(
        (le32toh(sed->ed.ed_flags) & ~(OHCI_ED_ADDRMASK | OHCI_ED_MAXPMASK)) |
        OHCI_ED_SET_FA(addr) |
        OHCI_ED_SET_MAXP(UGETW(opipe->pipe.endpoint->edesc->wMaxPacketSize)));

    next = stat;

    /* Set up data transaction */
    if (len != 0 && full) 
    {
        ohci_soft_td_t *std = stat;

        err = ohci_alloc_std_chain(opipe, sc, len, isread, xfer, std, &stat);
        stat = stat->nexttd; /* point at free TD */
        if (err)
            goto bad3;
        /* Start toggle at 1 and then use the carried toggle. */
        std->td.td_flags &= htole32(~OHCI_TD_TOGGLE_MASK);
        std->td.td_flags |= htole32(OHCI_TD_TOGGLE_1);
    }

    if (full)
    {
	j_memcpy(KERNADDR(&opipe->u.ctl.reqdma, 0), req, 
	    sizeof(usb_device_request_t));

	setup->td.td_flags = htole32(OHCI_TD_SETUP | OHCI_TD_NOCC |
	    OHCI_TD_TOGGLE_0);
	setup->td.td_cbp = htole32(DMAADDR(&opipe->u.ctl.reqdma, 0));
	setup->nexttd = next;
	setup->td.td_nexttd = htole32(next->physaddr);
	setup->td.td_be = htole32(le32toh(setup->td.td_cbp) + 
	    sizeof(usb_device_request_t) - 1);
	setup->len = 0;
	setup->xfer = xfer;
	setup->flags = 0;
    }

    xfer->hcpriv = setup;

    stat->td.td_flags = htole32(
        (isread ? OHCI_TD_OUT : OHCI_TD_IN) |
        OHCI_TD_NOCC | OHCI_TD_TOGGLE_1 | OHCI_TD_SET_DI(1));
    stat->td.td_cbp = 0;
    stat->nexttd = tail;
    stat->td.td_nexttd = htole32(tail->physaddr);
    stat->td.td_be = 0;
    stat->flags = OHCI_CALL_DONE;
    stat->len = 0;
    stat->xfer = xfer;

#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_TRANSFER) >= DL_EX_VERBOSE) 
    {
        DBG_V(DHCD_TRANSFER, ("ohci_device_request:\n"));
        ohci_dump_ed(sed);
        ohci_dump_tds(setup);
    }
#endif

    /* Insert ED in schedule */
    sed->ed.ed_tailp = htole32(tail->physaddr);
    opipe->tail.td = tail;
    OWRITE4(sc, OHCI_COMMAND_STATUS, OHCI_CLF);

#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_TRANSFER) > DL_EX_VERBOSE)
    {
        jdelay_us(10000);
        DBG_E(DHCD_TRANSFER, ("ohci_device_request: status=%lx\n",
            OREAD4(sc, OHCI_COMMAND_STATUS)));
        ohci_dumpregs(sc);
        jprintf("ctrl head:\n");
        ohci_dump_ed(sc->sc_ctrl_head);
        jprintf("sed:\n");
        ohci_dump_ed(sed);
        ohci_dump_tds(setup);
    }
#endif

    return UWE_OK;

bad3:
    ohci_free_std(sc, tail);
bad2:
    ohci_free_std(sc, stat);
bad1:
    return (err);
}

/*
 * Add an ED to the schedule.
 */
void ohci_add_ed(ohci_soft_ed_t *sed, ohci_soft_ed_t *head)
{
    DBG_V(DHCD_TRANSFER ,("ohci_add_ed: sed=%p head=%p\n", sed, head));

    sed->next = head->next;
    sed->ed.ed_nexted = head->ed.ed_nexted;
    head->next = sed;
    head->ed.ed_nexted = htole32(sed->physaddr);
}

/*
 * Remove an ED from the schedule.
 */
void ohci_rem_ed(ohci_soft_ed_t *sed, ohci_soft_ed_t *head)
{
    ohci_soft_ed_t *p;

    for (p = head; p != NULL && p->next != sed; p = p->next)
        ;
    if (p == NULL)
        j_panic("ohci_rem_ed: ED not found");
    p->next = sed->next;
    p->ed.ed_nexted = sed->ed.ed_nexted;
}

/*
 * When a transfer is completed the TD is added to the done queue by
 * the host controller.  This queue is the processed by software.
 * Unfortunately the queue contains the physical address of the TD
 * and we have no simple way to translate this back to a kernel address.
 * To make the translation possible (and fast) we use a hash table of
 * TDs currently in the schedule.  The physical address is used as the
 * hash value.
 */

#define HASH(a) (((a) >> 4) % OHCI_HASH_SIZE)
void ohci_hash_add_td(ohci_softc_t *sc, ohci_soft_td_t *std)
{
    int_t h = HASH(std->physaddr);

    LIST_INSERT_HEAD(&sc->sc_hash_tds[h], std, hnext);
}

void ohci_hash_rem_td(ohci_softc_t *sc, ohci_soft_td_t *std)
{
    LIST_REMOVE(std, hnext);
}

ohci_soft_td_t *ohci_hash_find_td(ohci_softc_t *sc, ohci_physaddr_t a)
{
    int_t h = HASH(a);
    ohci_soft_td_t *std;

    for (std = LIST_FIRST(&sc->sc_hash_tds[h]);
        std != NULL;
        std = LIST_NEXT(std, hnext))
    {
        if (std->physaddr == a)
            return (std);
    }
    return (NULL);
}

void ohci_hash_add_itd(ohci_softc_t *sc, ohci_soft_itd_t *sitd)
{
    int_t h = HASH(sitd->physaddr);

    DBG_X(DHCD_TRANSFER, ("ohci_hash_add_itd: sitd=%p physaddr=0x%08lx\n",
        sitd, (uint32_t)sitd->physaddr));

    LIST_INSERT_HEAD(&sc->sc_hash_itds[h], sitd, hnext);
}

void ohci_hash_rem_itd(ohci_softc_t *sc, ohci_soft_itd_t *sitd)
{
    DBG_X(DHCD_TRANSFER, ("ohci_hash_rem_itd: sitd=%p physaddr=0x%08lx\n",
        sitd, (uint32_t)sitd->physaddr));

    LIST_REMOVE(sitd, hnext);
}

ohci_soft_itd_t *ohci_hash_find_itd(ohci_softc_t *sc, ohci_physaddr_t a)
{
    int_t h = HASH(a);
    ohci_soft_itd_t *sitd;

    for (sitd = LIST_FIRST(&sc->sc_hash_itds[h]);
        sitd != NULL;
        sitd = LIST_NEXT(sitd, hnext))
    {
        if (sitd->physaddr == a)
            return (sitd);
    }
    return (NULL);
}

#ifdef USB_DEBUG
void ohci_dump_tds(ohci_soft_td_t *std)
{
    for (; std; std = std->nexttd)
        ohci_dump_td(std);
}

void ohci_dump_td(ohci_soft_td_t *std)
{
    jprintf("TD(%p) at %08lx: delay=%ld ec=%ld cc=%ld\ncbp=0x%08lx "
        "nexttd=0x%08lx be=0x%08lx\n",
        std, (uint32_t)std->physaddr,
        OHCI_TD_GET_DI(le32toh(std->td.td_flags)),
        OHCI_TD_GET_EC(le32toh(std->td.td_flags)),
        OHCI_TD_GET_CC(le32toh(std->td.td_flags)),
        (uint32_t)le32toh(std->td.td_cbp),
        (uint32_t)le32toh(std->td.td_nexttd),
        (uint32_t)le32toh(std->td.td_be));
}

void ohci_dump_itd(ohci_soft_itd_t *sitd)
{
    int_t i;

    jprintf("ITD(%p) at %08lx: sf=%ld di=%ld fc=%ld cc=%ld\n"
        "bp0=0x%08lx next=0x%08lx be=0x%08lx\n",
        sitd, (uint32_t)sitd->physaddr,
        OHCI_ITD_GET_SF(le32toh(sitd->itd.itd_flags)),
        OHCI_ITD_GET_DI(le32toh(sitd->itd.itd_flags)),
        OHCI_ITD_GET_FC(le32toh(sitd->itd.itd_flags)),
        OHCI_ITD_GET_CC(le32toh(sitd->itd.itd_flags)),
        (uint32_t)le32toh(sitd->itd.itd_bp0),
        (uint32_t)le32toh(sitd->itd.itd_nextitd),
        (uint32_t)le32toh(sitd->itd.itd_be));
    for (i = 0; i < OHCI_ITD_NOFFSET; i++)
    {
        jprintf("offs[%d]=0x%04x ", i,
            (uint16_t)le16toh(sitd->itd.itd_offset[i]));
    }
    jprintf("\n");
}

void ohci_dump_itds(ohci_soft_itd_t *sitd)
{
    for (; sitd; sitd = sitd->nextitd)
        ohci_dump_itd(sitd);
}

void ohci_dump_ed(ohci_soft_ed_t *sed)
{
    jprintf("ED(%p) at 0x%08lx: addr=%ld endpt=%ld maxp=%ld\ntailp=0x%08lx "
        "headp=0x%08lx nexted=0x%08lx\n",
        sed, (uint32_t)sed->physaddr,
        OHCI_ED_GET_FA(le32toh(sed->ed.ed_flags)),
        OHCI_ED_GET_EN(le32toh(sed->ed.ed_flags)),
        OHCI_ED_GET_MAXP(le32toh(sed->ed.ed_flags)),
        (uint32_t)le32toh(sed->ed.ed_tailp),
        (uint32_t)le32toh(sed->ed.ed_headp),
        (uint32_t)le32toh(sed->ed.ed_nexted));
}
#endif

result_t ohci_open(usbd_pipe_handle pipe)
{
    usbd_device_handle dev = pipe->device;
    ohci_softc_t *sc = (ohci_softc_t *)dev->bus;
    usb_endpoint_descriptor_t *ed = pipe->endpoint->edesc;
    struct ohci_pipe *opipe = (struct ohci_pipe *)pipe;
    uint8_t addr = dev->address;
    uint8_t xfertype = ed->bmAttributes & UE_XFERTYPE;
    ohci_soft_ed_t *sed;
    ohci_soft_td_t *std;
    ohci_soft_itd_t *sitd;
    ohci_physaddr_t tdphys;
    uint32_t fmt;
    result_t err;
    int_t ival;

    DBG_I(DHCD_TRANSFER, ("ohci_open: pipe=%p, addr=%d, endpt=%d (%d)\n",
        pipe, addr, ed->bEndpointAddress, sc->sc_addr));

    if (sc->sc_dying)
        return UWE_IO;

    std = NULL;
    sed = NULL;

    sed = ohci_alloc_sed(sc);
    if (sed == NULL)
        goto bad0;
    opipe->sed = sed;
    if (xfertype == UE_ISOCHRONOUS) 
    {
        sitd = ohci_alloc_sitd(sc);
        if (sitd == NULL)
            goto bad1;
        opipe->tail.itd = sitd;
        tdphys = sitd->physaddr;
        fmt = OHCI_ED_FORMAT_ISO;
        if (UE_GET_DIR(ed->bEndpointAddress) == UE_DIR_IN)
            fmt |= OHCI_ED_DIR_IN;
        else
            fmt |= OHCI_ED_DIR_OUT;
    }
    else 
    {
        std = ohci_alloc_std(sc);
        if (std == NULL)
            goto bad1;
        opipe->tail.td = std;
        tdphys = std->physaddr;
        fmt = OHCI_ED_FORMAT_GEN | OHCI_ED_DIR_TD;
    }
    sed->ed.ed_flags = htole32(
        OHCI_ED_SET_FA(addr) |
        OHCI_ED_SET_EN(UE_GET_ADDR(ed->bEndpointAddress)) |
        (dev->speed == USB_SPEED_LOW ? OHCI_ED_SPEED : 0) |
        fmt |
        OHCI_ED_SET_MAXP(UGETW(ed->wMaxPacketSize)));
    sed->ed.ed_headp = sed->ed.ed_tailp = htole32(tdphys);

    switch (xfertype) 
    {
    case UE_CONTROL:
        pipe->methods = &ohci_device_ctrl_methods;
        err = jdma_alloc(sizeof(usb_device_request_t), 0, 0, 0, 0,
            &opipe->u.ctl.reqdma);
        if (err)
            goto bad;
        ohci_add_ed(sed, sc->sc_ctrl_head);
        break;
    case UE_INTERRUPT:
        pipe->methods = &ohci_device_intr_methods;
        ival = pipe->interval;
        if (ival == USBD_DEFAULT_INTERVAL)
            ival = ed->bInterval;
        return (ohci_device_setintr(sc, opipe, ival));
    case UE_ISOCHRONOUS:
        pipe->methods = &ohci_device_isoc_methods;
        ival = pipe->interval;
        if (ival == USBD_DEFAULT_INTERVAL)
            ival = ed->bInterval;
        return (ohci_setup_isoc(pipe, ival));
    case UE_BULK:
        pipe->methods = &ohci_device_bulk_methods;
        ohci_add_ed(sed, sc->sc_bulk_head);
        break;
    }
    return UWE_OK;

bad:
    if (std != NULL)
        ohci_free_std(sc, std);
bad1:
    if (sed != NULL)
        ohci_free_sed(sc, sed);
bad0:
    return UWE_NOMEM;

}

/*
 * Close a reqular pipe.
 * Assumes that there are no pending transactions.
 */
void ohci_close_pipe(usbd_pipe_handle pipe, ohci_soft_ed_t *head)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)pipe;
    ohci_softc_t *sc = (ohci_softc_t *)pipe->device->bus;
    ohci_soft_ed_t *sed = opipe->sed;

#ifdef DIAGNOSTIC
    sed->ed.ed_flags |= htole32(OHCI_ED_SKIP);
    if ((le32toh(sed->ed.ed_tailp) & OHCI_HEADMASK) !=
        (le32toh(sed->ed.ed_headp) & OHCI_HEADMASK)) 
    {
        ohci_soft_td_t *std;
        std = ohci_hash_find_td(sc, le32toh(sed->ed.ed_headp));
        jprintf("ohci_close_pipe: pipe not empty sed=%p hd=0x%x "
            "tl=0x%x pipe=%p, std=%p\n", sed,
            (int_t)le32toh(sed->ed.ed_headp),
            (int_t)le32toh(sed->ed.ed_tailp),
            pipe, std);
#ifdef USB_DEBUG
        usbd_dump_pipe(&opipe->pipe);
#endif
#ifdef USB_DEBUG
        if (DBG_GET_LEVEL(DHCD_TRANSFER) >= DL_EX_VERBOSE)
            ohci_dump_ed(sed);
        if (std)
            ohci_dump_td(std);
#endif
        jdelay_ms(2);
        if ((le32toh(sed->ed.ed_tailp) & OHCI_HEADMASK) !=
            (le32toh(sed->ed.ed_headp) & OHCI_HEADMASK))
        {
            jprintf("ohci_close_pipe: pipe still not empty\n");
        }
    }
#endif
    ohci_rem_ed(sed, head);
    /* Make sure the host controller is not touching this ED */
    jdelay_ms(2);
    ohci_free_sed(sc, opipe->sed);

    /* Free the memory allocated for control pipes during open */ 
    if ((pipe->endpoint->edesc->bmAttributes & UE_XFERTYPE) == UE_CONTROL) 
        jdma_free(opipe->u.ctl.reqdma); 
}

/*
 * Abort a device request.
 * It's impossible to guarantee that the requested transfer will not
 * have happened since the hardware runs concurrently.
 * If the transaction has already happened we rely on the ordinary
 * interrupt processing to process it.
 */
void ohci_abort_xfer(usbd_xfer_handle xfer, result_t status)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)xfer->pipe;
    ohci_softc_t *sc = (ohci_softc_t *)opipe->pipe.device->bus;
    ohci_soft_ed_t *sed = opipe->sed;
    ohci_soft_td_t *p, *n;
    ohci_physaddr_t headp;
    int_t hit;
    int_t wake;

    DBG_I(DHCD_ABORT, ("ohci_abort_xfer: xfer=%p pipe=%p sed=%p\n", xfer, 
        opipe, sed));

    if (xfer->device->bus->intr_context)
        j_panic("ohci_abort_xfer: not in process context");

    /*
     * If an abort is already in progress then just wait for it to
     * complete and return.
     */
    if (xfer->hcflags & UXFER_ABORTING) 
    {
        DBG_W(DHCD_ABORT, ("ohci_abort_xfer: already aborting\n"));
#ifdef DIAGNOSTIC
        if (status == UWE_TIMEDOUT)
            jprintf("ohci_abort_xfer: TIMEOUT while aborting\n");
#endif
        /* Override the status which might be UWE_TIMEDOUT. */
        xfer->status = status;
        DBG_I(DHCD_ABORT, ("ohci_abort_xfer: waiting for abort to finish\n"));
        xfer->hcflags |= UXFER_ABORTWAIT;
        while (xfer->hcflags & UXFER_ABORTING)
            jmsleep(xfer->abort_sleep_h, 0);
        return;
    }
    xfer->hcflags |= UXFER_ABORTING;

    /*
     * Step 1: Make interrupt routine and hardware ignore xfer.
     */
    xfer->status = status;	/* make software ignore it */
    
    DBG_I(DHCD_ABORT, ("ohci_abort_xfer: stop ed=%p\n", sed));
    sed->ed.ed_flags |= htole32(OHCI_ED_SKIP); /* force hardware skip */

    /*
     * Step 2: Wait until we know hardware has finished any possible
     * use of the xfer.  Also make sure the soft interrupt routine
     * has run.
     */
    jdelay_ms(20); /* Hardware finishes in 1ms */
    ohci_softintr(sc);

    /*
     * Step 3: Remove any vestiges of the xfer from the hardware.
     * The complication here is that the hardware may have executed
     * beyond the xfer we're trying to abort.  So as we're scanning
     * the TDs of this xfer we check if the hardware points to
     * any of them.
     */
    p = xfer->hcpriv;
#ifdef DIAGNOSTIC
    if (p == NULL) 
    {
        xfer->hcflags &= ~UXFER_ABORTING;
        jprintf("ohci_abort_xfer: hcpriv is NULL\n");
        return;
    }
#endif
#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_ABORT) >= DL_EX_VERBOSE) 
    {
        DBG_E(DHCD_ABORT, ("ohci_abort_xfer: sed=\n"));
        ohci_dump_ed(sed);
        ohci_dump_tds(p);
    }
#endif
    headp = le32toh(sed->ed.ed_headp) & OHCI_HEADMASK;
    hit = 0;
    for (; p->xfer == xfer; p = n) 
    {
        hit |= (headp & OHCI_HEADMASK) == (p->physaddr & OHCI_HEADMASK);
        n = p->nexttd;
        ohci_free_std(sc, p);
    }
    /* Zap headp register if hardware pointed inside the xfer. */
    if (hit) 
    {
        DBG_V(DHCD_ABORT, ("ohci_abort_xfer: set hd=0x%08x, tl=0x%08x\n",
            (int_t)p->physaddr, (int_t)le32toh(sed->ed.ed_tailp)));
 
	/* Clear halt, keep the last toggle */
	sed->ed.ed_headp &= OHCI_TOGGLECARRY;

	/* Set tail as the first TD */
	sed->ed.ed_headp |= (htole32(p->physaddr) & OHCI_HEADMASK);
    }
    else
    {
        DBG_V(DHCD_ABORT, ("ohci_abort_xfer: no hit\n"));
    }

    /*
     * Step 4: Turn on hardware again.
     */
    sed->ed.ed_flags &= htole32(~OHCI_ED_SKIP); /* remove hardware skip */

    /*
     * Step 5: Execute callback.
     */
    wake = xfer->hcflags & UXFER_ABORTWAIT;
    xfer->hcflags &= ~(UXFER_ABORTING | UXFER_ABORTWAIT);
    usb_transfer_complete(xfer);
    if (wake)
        jwakeup(xfer->abort_sleep_h);
}

static result_t ohci_device_ctrl_start(usbd_xfer_handle xfer)
{
    ohci_softc_t *sc = (ohci_softc_t *)xfer->pipe->device->bus;
    result_t err;

    if (sc->sc_dying)
        return UWE_IO;

#ifdef DIAGNOSTIC
    if (!(xfer->rqflags & URQ_REQUEST)) 
    {
        jprintf("ohci_device_ctrl_transfer: not a request\n");
        return UWE_INVAL;
    }
#endif

    err = ohci_device_request(xfer, 1);
    if (err)
        return (err);

    if (sc->sc_bus.use_polling)
        ohci_waitintr(sc, xfer);
    return UWE_INPROGRESS;
}

/* Abort a device control request. */
static void ohci_device_ctrl_abort(usbd_xfer_handle xfer, result_t status)
{
    DBG_I(DHCD_ABORT, ("ohci_device_ctrl_abort: xfer=%p\n", xfer));
    ohci_abort_xfer(xfer, status);
}

/* Close a device control pipe. */
static void ohci_device_ctrl_close(usbd_pipe_handle pipe)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)pipe;
    ohci_softc_t *sc = (ohci_softc_t *)pipe->device->bus;

    DBG_I(DHCD_TRANSFER, ("ohci_device_ctrl_close: pipe=%p\n", pipe));
    ohci_close_pipe(pipe, sc->sc_ctrl_head);
    ohci_free_std(sc, opipe->tail.td);
}

static void ohci_device_clear_toggle(usbd_pipe_handle pipe)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)pipe;

    opipe->sed->ed.ed_headp &= htole32(~OHCI_TOGGLECARRY);
}

static void ohci_noop(usbd_pipe_handle pipe)
{
}

static result_t ohci_device_bulk_start(usbd_xfer_handle xfer)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)xfer->pipe;
    usbd_device_handle dev = opipe->pipe.device;
    ohci_softc_t *sc = (ohci_softc_t *)dev->bus;
    int_t addr = dev->address;
    ohci_soft_td_t *data, *tail, *tdp;
    ohci_soft_ed_t *sed;
    int_t len, isread, endpt;
    result_t err;

    if (sc->sc_dying)
        return UWE_IO;

#ifdef DIAGNOSTIC
    if (xfer->rqflags & URQ_REQUEST) 
    {
        jprintf("ohci_device_bulk_start: a request\n");
        return UWE_INVAL;
    }
#endif

    len = xfer->length;
    endpt = xfer->pipe->endpoint->edesc->bEndpointAddress;
    isread = UE_GET_DIR(endpt) == UE_DIR_IN;
    sed = opipe->sed;

    DBG_I(DHCD_TRANSFER, ("ohci_device_bulk_start: xfer=%p len=%d isread=%d "
        "flags=%d endpt=%d\n", xfer, len, isread, xfer->flags,
        endpt));

    /* Flush cache if needed */    
    FLUSH_XFER_CACHE(xfer->hcd_buffer, len, isread);

    opipe->u.bulk.isread = isread;
    opipe->u.bulk.length = len;

    /* Update device address */
    sed->ed.ed_flags = htole32(
        (le32toh(sed->ed.ed_flags) & ~OHCI_ED_ADDRMASK) |
        OHCI_ED_SET_FA(addr));

    /* Allocate a chain of new TDs (including a new tail). */
    data = opipe->tail.td;
    err = ohci_alloc_std_chain(opipe, sc, len, isread, xfer, data, &tail);

    /* We want interrupt at the end of the transfer. */
    tail->td.td_flags &= htole32(~OHCI_TD_INTR_MASK);
    tail->td.td_flags |= htole32(OHCI_TD_SET_DI(1));
    tail->td.td_flags |= htole32(OHCI_TD_R);
    tail->flags |= OHCI_CALL_DONE;
    tail = tail->nexttd;	/* point at sentinel */
    if (err)
        return (err);

    tail->xfer = NULL;
    xfer->hcpriv = data;

    DBG_V(DHCD_TRANSFER, ("ohci_device_bulk_start: ed_flags=0x%08lx "
        "td_flags=0x%08lx td_cbp=0x%08lx td_be=0x%08lx\n",
        (int32_t)le32toh(sed->ed.ed_flags),
        (int32_t)le32toh(data->td.td_flags),
        (int32_t)le32toh(data->td.td_cbp),
        (int32_t)le32toh(data->td.td_be)));

#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_TRANSFER) >= DL_EX_VERBOSE)
    {
        ohci_dump_ed(sed);
        ohci_dump_tds(data);
    }
#endif

    /* Insert ED in schedule */
    for (tdp = data; tdp != tail; tdp = tdp->nexttd) 
        tdp->xfer = xfer;

    sed->ed.ed_tailp = htole32(tail->physaddr);
    opipe->tail.td = tail;
    sed->ed.ed_flags &= htole32(~OHCI_ED_SKIP);
    OWRITE4(sc, OHCI_COMMAND_STATUS, OHCI_BLF);

    return UWE_INPROGRESS;
}

static void ohci_device_bulk_abort(usbd_xfer_handle xfer, result_t status)
{
    DBG_I(DHCD_ABORT, ("ohci_device_bulk_abort: xfer=%p\n", xfer));
    ohci_abort_xfer(xfer, status);
}

/*
 * Close a device bulk pipe.
 */
static void ohci_device_bulk_close(usbd_pipe_handle pipe)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)pipe;
    ohci_softc_t *sc = (ohci_softc_t *)pipe->device->bus;

    DBG_I(DHCD_TRANSFER, ("ohci_device_bulk_close: pipe=%p\n", pipe));
    ohci_close_pipe(pipe, sc->sc_bulk_head);
    ohci_free_std(sc, opipe->tail.td);
}

/************************/

static result_t ohci_device_intr_start(usbd_xfer_handle xfer)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)xfer->pipe;
    usbd_device_handle dev = opipe->pipe.device;
    ohci_softc_t *sc = (ohci_softc_t *)dev->bus;
    ohci_soft_ed_t *sed = opipe->sed;
    ohci_soft_td_t *data, *tail;
    int_t len, isread, endpt;

    if (sc->sc_dying)
        return UWE_IO;

    DBG_I(DHCD_TRANSFER, ("ohci_device_intr_transfer: xfer=%p len=%ld "
        "flags=%d priv=%p\n",
        xfer, xfer->length, xfer->flags, xfer->priv));

#ifdef DIAGNOSTIC
    if (xfer->rqflags & URQ_REQUEST)
        j_panic("ohci_device_intr_transfer: a request");
#endif

    len = xfer->length;
    endpt = xfer->pipe->endpoint->edesc->bEndpointAddress;
    isread = UE_GET_DIR(endpt) == UE_DIR_IN;
    
    /* Flush cache if needed */    
    FLUSH_XFER_CACHE(xfer->hcd_buffer, len, isread);

    data = opipe->tail.td;
    tail = ohci_alloc_std(sc);
    if (tail == NULL)
        return UWE_NOMEM;
    tail->xfer = NULL;

    data->td.td_flags = htole32(
        isread ? OHCI_TD_IN : OHCI_TD_OUT |
        OHCI_TD_NOCC |
        OHCI_TD_SET_DI(1) | OHCI_TD_TOGGLE_CARRY);
    data->td.td_flags |= htole32(OHCI_TD_R);
    data->td.td_cbp = htole32(xfer->hcd_buffer->paddr);
    data->nexttd = tail;
    data->td.td_nexttd = htole32(tail->physaddr);
    data->td.td_be = htole32(le32toh(data->td.td_cbp) + len - 1);
    data->len = (uint16_t)len;
    data->xfer = xfer;
    data->flags = OHCI_CALL_DONE | OHCI_ADD_LEN;
    xfer->hcpriv = data;

#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_TRANSFER) >= DL_EX_VERBOSE) 
    {
        DBG_E(DHCD_TRANSFER, ("ohci_device_intr_transfer:\n"));
        ohci_dump_ed(sed);
        ohci_dump_tds(data);
    }
#endif

    /* Insert ED in schedule */
    sed->ed.ed_tailp = htole32(tail->physaddr);
    opipe->tail.td = tail;
    sed->ed.ed_flags &= htole32(~OHCI_ED_SKIP);

    return UWE_INPROGRESS;
}

/* Abort a device control request. */
static void ohci_device_intr_abort(usbd_xfer_handle xfer, result_t status)
{
    if (xfer->pipe->intrxfer == xfer)
        DBG_I(DHCD_ABORT, ("ohci_device_intr_abort: remove\n"));

    ohci_abort_xfer(xfer, status);
}

/* Close a device interrupt pipe. */
static void ohci_device_intr_close(usbd_pipe_handle pipe)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)pipe;
    ohci_softc_t *sc = (ohci_softc_t *)pipe->device->bus;
    int_t nslots = opipe->u.intr.nslots;
    int_t pos = opipe->u.intr.pos;
    int_t j;
    ohci_soft_ed_t *p, *sed = opipe->sed;

    DBG_I(DHCD_TRANSFER, ("ohci_device_intr_close: pipe=%p nslots=%d pos=%d\n",
        pipe, nslots, pos));
    sed->ed.ed_flags |= htole32(OHCI_ED_SKIP);
    if ((le32toh(sed->ed.ed_tailp) & OHCI_HEADMASK) !=
        (le32toh(sed->ed.ed_headp) & OHCI_HEADMASK))
    {
        jdelay_ms(2);
    }

    for (p = sc->sc_eds[pos]; p && p->next != sed; p = p->next)
        ;
#ifdef DIAGNOSTIC
    if (p == NULL)
        j_panic("ohci_device_intr_close: ED not found");
#endif
    p->next = sed->next;
    p->ed.ed_nexted = sed->ed.ed_nexted;

    for (j = 0; j < nslots; j++)
        --sc->sc_bws[(pos * nslots + j) % OHCI_NO_INTRS];

    ohci_free_std(sc, opipe->tail.td);
    ohci_free_sed(sc, opipe->sed);
}

static result_t ohci_device_setintr(ohci_softc_t *sc, 
    struct ohci_pipe *opipe, int_t ival)
{
    int_t best;
    uint_t j, i, npoll, slow, shigh, nslots;
    uint_t bestbw, bw;
    ohci_soft_ed_t *hsed, *sed = opipe->sed;

    DBG_I(DHCD_TRANSFER, ("ohci_setintr: pipe=%p\n", opipe));
    if (ival == 0) 
    {
        jprintf("ohci_setintr: 0 interval\n");
        return UWE_INVAL;
    }

    npoll = OHCI_NO_INTRS;
    while ((int_t)npoll > ival)
        npoll /= 2;
    DBG_I(DHCD_TRANSFER, ("ohci_setintr: ival=%d npoll=%d\n", ival, npoll));

    /*
     * We now know which level in the tree the ED must go into.
     * Figure out which slot has most bandwidth left over.
     * Slots to examine:
     * npoll
     * 1	0
     * 2	1 2
     * 4	3 4 5 6
     * 8	7 8 9 10 11 12 13 14
     * N    (N-1) .. (N-1+N-1)
     */
    slow = npoll-1;
    shigh = slow + npoll;
    nslots = OHCI_NO_INTRS / npoll;
    for (best = i = slow, bestbw = ~0; i < shigh; i++) 
    {
        bw = 0;
        for (j = 0; j < nslots; j++)
            bw += sc->sc_bws[(i * nslots + j) % OHCI_NO_INTRS];
        if (bw < bestbw) 
        {
            best = i;
            bestbw = bw;
        }
    }
    DBG_I(DHCD_TRANSFER, ("ohci_setintr: best=%d(%d..%d) bestbw=%d\n",
        best, slow, shigh, bestbw));

    hsed = sc->sc_eds[best];
    sed->next = hsed->next;
    sed->ed.ed_nexted = hsed->ed.ed_nexted;
    hsed->next = sed;
    hsed->ed.ed_nexted = htole32(sed->physaddr);

    for (j = 0; j < nslots; j++)
        ++sc->sc_bws[(best * nslots + j) % OHCI_NO_INTRS];
    opipe->u.intr.nslots = nslots;
    opipe->u.intr.pos = best;

    DBG_V(DHCD_TRANSFER, ("ohci_setintr: returns %p\n", opipe));
    return UWE_OK;
}

result_t ohci_device_isoc_transfer(usbd_xfer_handle xfer)
{
    DBG_I(DHCD_TRANSFER,("ohci_device_isoc_transfer: xfer=%p\n", xfer));

    /* insert into schedule, */
    ohci_device_isoc_enter(xfer);

    return UWE_OK;
}

void ohci_device_isoc_enter(usbd_xfer_handle xfer)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)xfer->pipe;
    usbd_device_handle dev = opipe->pipe.device;
    ohci_softc_t *sc = (ohci_softc_t *)dev->bus;
    ohci_soft_ed_t *sed = opipe->sed;
    struct iso *iso = &opipe->u.iso;
    ohci_soft_itd_t *sitd, *nsitd;
    ohci_physaddr_t buf, bp0, curr_seg, next_seg = 0;
    int_t i, ncur, frame_curr, max_frames_per_itd;

    DBG_I(DHCD_TRANSFER, ("ohci_device_isoc_enter: used=%d next=%d xfer=%p "
	"nframes=%ld\n",
	iso->inuse, iso->last, xfer, xfer->nframes));

    if (sc->sc_dying)
	return;
    
    /* Flush cache if needed */    
    FLUSH_XFER_CACHE(xfer->hcd_buffer, xfer->length, 
        (UE_GET_DIR(xfer->pipe->endpoint->edesc->bEndpointAddress) ==
        UE_DIR_IN)? 1 : 0);

    /* Calculate when to schedule the packets */
    frame_curr = le32toh(sc->sc_hcca->hcca_frame_number);

    /* If the pipe wasn't running, 
     * or the we are out of the active transfers area,
     * start ASAP */
    if ((!iso->active) || !IS_IN_RANGE(frame_curr, iso->start, iso->last + 5)) 
    {
	iso->last   = frame_curr + 5;
	iso->start  = frame_curr;
	iso->active = 1;
    }
    
    sitd = xfer->hcpriv = opipe->tail.itd;
    next_seg = buf = xfer->hcd_buffer->paddr;
    i = 0;
	    
    /* For periods greated then 1 we must use different sitds */
    max_frames_per_itd = (iso->period != 1) ? 1 : OHCI_ITD_NOFFSET;

    do
    {
	bp0 = OHCI_PAGE(buf);
	curr_seg = buf;

	for (ncur = 0; 
	    i < xfer->nframes && ncur < max_frames_per_itd; 
	    ncur++, i++)
	{
	    next_seg = curr_seg + xfer->frlengths[i]; 

	    if (OHCI_PAGE(next_seg) > bp0 + OHCI_PAGE_SIZE)
	    {
		next_seg = curr_seg;
		break;
	    }

	    sitd->itd.itd_offset[ncur] = 
		htole16(OHCI_ITD_MK_OFFS(curr_seg, bp0));

	    curr_seg = next_seg;
	}

	/* Allocate next ITD */
	nsitd = ohci_alloc_sitd(sc);
	if (nsitd == NULL)
	{
	    jprintf("%s: isoc TD alloc failed\n",
		j_device_get_nameunit(sc->sc_bus.bdev));
	    return;
	}

	/* Fill current ITD */
	if (i == xfer->nframes)
	{
	    /* Special treatment for last ITD */
	    sitd->itd.itd_flags = htole32(
		OHCI_ITD_NOCC |
		OHCI_ITD_SET_SF(iso->last) |
		OHCI_ITD_SET_DI(0) | /* delay intr a little */
		OHCI_ITD_SET_FC(ncur));
	    sitd->flags = OHCI_CALL_DONE;
	}
	else
	{
	    sitd->itd.itd_flags = htole32(
		OHCI_ITD_NOCC |
		OHCI_ITD_SET_SF(iso->last) |
		OHCI_ITD_SET_DI(6) | /* delay intr a little */
		OHCI_ITD_SET_FC(ncur));
	    sitd->flags = 0;
	}

	sitd->itd.itd_bp0 = htole32(bp0);
	sitd->nextitd = nsitd;
	sitd->itd.itd_nextitd = htole32(nsitd->physaddr);
	sitd->itd.itd_be = htole32(next_seg - 1);
	sitd->xfer = xfer;

	/* Increment variables */
	sitd = nsitd;

	/* Increment by (ncur * interval) */
	iso->last = ((uint32_t)iso->last + ncur * iso->period) % 
	    OHCI_FRAME_COUNT;

	buf = next_seg;
    } while (i < xfer->nframes);

    iso->inuse += xfer->nframes;

    xfer->actlen = next_seg - xfer->hcd_buffer->paddr;
    xfer->status = UWE_INPROGRESS;

#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_TRANSFER) >= DL_EX_VERBOSE) 
    {
	DBG_E(DHCD_TRANSFER, ("ohci_device_isoc_enter: frame=%ld\n",
	    le32toh(sc->sc_hcca->hcca_frame_number)));
	ohci_dump_itds(xfer->hcpriv);
	ohci_dump_ed(sed);
    }
#endif

    sed->ed.ed_tailp = htole32(nsitd->physaddr);
    opipe->tail.itd = nsitd;
    sed->ed.ed_flags &= htole32(~OHCI_ED_SKIP);

#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHCD_TRANSFER) >= DL_EX_VERBOSE) 
    {
	jdelay_us(150000);
	DBG_I(DHCD_TRANSFER, ("ohci_device_isoc_enter: after frame=%ld\n",
	    le32toh(sc->sc_hcca->hcca_frame_number)));
	ohci_dump_itds(xfer->hcpriv);
	ohci_dump_ed(sed);
    }
#endif
}

result_t ohci_device_isoc_start(usbd_xfer_handle xfer)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)xfer->pipe;
    ohci_softc_t *sc = (ohci_softc_t *)opipe->pipe.device->bus;

    DBG_I(DHCD_TRANSFER, ("ohci_device_isoc_start: xfer=%p\n", xfer));

    if (sc->sc_dying)
	return UWE_IO;

#ifdef DIAGNOSTIC
    if (xfer->status != UWE_INPROGRESS)
	jprintf("ohci_device_isoc_start: not in progress %p\n", xfer);
#endif

    return UWE_INPROGRESS;
}

void ohci_device_isoc_abort(usbd_xfer_handle xfer, result_t status)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)xfer->pipe;
    ohci_soft_ed_t *sed;
    ohci_soft_itd_t *sitd;

    DBG_I(DHCD_ABORT, ("ohci_device_isoc_abort: xfer=%p\n", xfer));

    /* Transfer is already done. */
    if (xfer->status != UWE_NOTSTARTED &&
	xfer->status != UWE_INPROGRESS) 
    {
	jprintf("ohci_device_isoc_abort: early return\n");
	return;
    }

    /* Give xfer the requested abort code. */
    xfer->status = status;

    sed = opipe->sed;
    sed->ed.ed_flags |= htole32(OHCI_ED_SKIP); /* force hardware skip */

    sitd = xfer->hcpriv;
#ifdef DIAGNOSTIC
    if (sitd == NULL) 
    {
	jprintf("ohci_device_isoc_abort: hcpriv==0\n");
	return;
    }
#endif
    for (; sitd && sitd->xfer == xfer; sitd = sitd->nextitd) 
    {
#ifdef DIAGNOSTIC
        DBG_I(DHCD_ABORT, ("abort sets done sitd=%p\n", sitd));
        sitd->isdone = 1;
#endif
    }
    if (!sitd)
	j_panic("ohci_device_isoc_abort: can't find cancelled xfer\n");
    
    jdelay_ms(OHCI_ITD_NOFFSET);

    /* Run callback. */
    usb_transfer_complete(xfer);

    sed->ed.ed_headp = htole32(sitd->physaddr); /* unlink TDs */
    sed->ed.ed_flags &= htole32(~OHCI_ED_SKIP); /* remove hardware skip */
}

void ohci_device_isoc_done(usbd_xfer_handle xfer)
{
    DBG_I(DHCD_TRANSFER, ("ohci_device_isoc_done: xfer=%p\n", xfer));
}

result_t ohci_setup_isoc(usbd_pipe_handle pipe, int_t ival)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)pipe;
    ohci_softc_t *sc = (ohci_softc_t *)pipe->device->bus;
    struct iso *iso = &opipe->u.iso;

    iso->active = 0;
    iso->inuse = 0;

    /* Must be 1 - 16 */
    if (ival > 16 || ival == 0)
    {
	jprintf("%s: Invalid interval for isochronous pipe %d\n", DEVNAME, ival);
	iso->period = 1;
    }
    else
    {
	/* Period = 2^(ival-1) */
	iso->period = 1 << (ival - 1);
    }

    ohci_add_ed(opipe->sed, sc->sc_isoc_head);

    return UWE_OK;
}

void ohci_device_isoc_close(usbd_pipe_handle pipe)
{
    struct ohci_pipe *opipe = (struct ohci_pipe *)pipe;
    ohci_softc_t *sc = (ohci_softc_t *)pipe->device->bus;

    DBG_I(DHCD_TRANSFER, ("ohci_device_isoc_close: pipe=%p\n", pipe));
    ohci_close_pipe(pipe, sc->sc_isoc_head);
#ifdef DIAGNOSTIC
    opipe->tail.itd->isdone = 1;
#endif
    ohci_free_sitd(sc, opipe->tail.itd);
}

/*
 * Simulate a hardware hub by handling all the necessary requests.
 */
result_t ohci_do_port_change(void *context, uint8_t index, int_t value, 
    bool_t set)
{
    ohci_softc_t *sc = (ohci_softc_t *)context;
    int_t port, i;
    result_t err = UWE_OK;

    if (index < 1 || index > sc->sc_noport) 
        return UWE_IO;

    port = OHCI_RH_PORT_STATUS(index);

#ifdef CONFIG_JTRANSCEIVER
    trcv_host_port_set(sc->trcv, index, value, set);
#endif
    if (set)
    {
        switch(value) 
        {
        case UHF_PORT_ENABLE:
            OWRITE4(sc, port, UPS_PORT_ENABLED);
            break;
        case UHF_PORT_SUSPEND:
            DBG_I(DHCD_POWER, ("OHCI: Suspend port %d\n", index));
            OWRITE4(sc, port, UPS_SUSPEND);
            break;
        case UHF_PORT_RESET:
            DBG_V(DHCD_HUB, ("ohci_root_ctrl_transfer: reset port %d\n",
                index));
            OWRITE4(sc, port, UPS_RESET);
            for (i = 0; i < 5; i++) 
            {
                jdelay_ms(USB_PORT_ROOT_RESET_DELAY);
                if (sc->sc_dying) 
                {
                    err = UWE_IO;
                    goto ret;
                }
                if ((OREAD4(sc, port) & UPS_RESET) == 0)
                    break;
            }
            DBG_V(DHCD_HUB, ("ohci port %d reset, status = 0x%04lx\n",
                index, OREAD4(sc, port)));
            break;
        case UHF_PORT_POWER:
            DBG_I(DHCD_HUB, ("ohci_root_ctrl_transfer: set port power "
                "%d\n", index));
            OWRITE4(sc, port, UPS_PORT_POWER);
            break;
        }
    }
    else
    {
        switch(value) 
        {
        case UHF_PORT_ENABLE:
            OWRITE4(sc, port, UPS_CURRENT_CONNECT_STATUS);
            break;
        case UHF_PORT_SUSPEND:
            DBG_I(DHCD_POWER, ("OHCI: Resume port %d\n", index));
            OWRITE4(sc, port, UPS_OVERCURRENT_INDICATOR);
            break;
        case UHF_PORT_POWER:
            /* Yes, writing to the LOW_SPEED bit clears power. */
            OWRITE4(sc, port, UPS_LOW_SPEED);
            break;
        case UHF_PORT_TEST:
            DBG_I(DHCD_HUB, ("ohci_root_ctrl_transfer: clear port test "
                "%d\n", index));
            break;
        case UHF_PORT_INDICATOR:
            DBG_I(DHCD_HUB, ("ohci_root_ctrl_transfer: clear port ind "
                "%d\n", index));
            break;
        case UHF_C_PORT_CONNECTION:
            OWRITE4(sc, port, UPS_C_CONNECT_STATUS << 16);
            break;
        case UHF_C_PORT_ENABLE:
            OWRITE4(sc, port, UPS_C_PORT_ENABLED << 16);
            break;
        case UHF_C_PORT_SUSPEND:
            DBG_I(DHCD_POWER, ("OHCI: Clear suspend change %d\n", index));
            OWRITE4(sc, port, UPS_C_SUSPEND << 16);
            break;
        case UHF_C_PORT_OVER_CURRENT:
            OWRITE4(sc, port, UPS_C_OVERCURRENT_INDICATOR << 16);
            break;
        case UHF_C_PORT_RESET:
            OWRITE4(sc, port, UPS_C_PORT_RESET << 16);
            break;
        default:
            err = UWE_IO;
            goto ret;
        }
    }

ret:
    return err;
}

static uint16_t ohci_get_port_status(void *context, uint8_t index)
{
    ohci_softc_t *sc = (ohci_softc_t *)context;
    uint16_t v;

    if (index < 1 || index > sc->sc_noport)
        return UWE_IO;

    v = (uint16_t)OREAD4(sc, OHCI_RH_PORT_STATUS(index));

#ifdef CONFIG_JTRANSCEIVER
    /* transceiver driver will update only relevant bits */
    trcv_host_port_status_get(sc->trcv, index, &v);
#endif

    DBG_V(DHCD_HUB, ("ohci_root_ctrl_transfer: port status=0x%04x\n", v));

    return v;
}

static uint16_t ohci_get_port_change(void *context, uint8_t index)
{
    ohci_softc_t *sc = (ohci_softc_t *)context;
    uint16_t v;

    if (index < 1 || index > sc->sc_noport)
        return UWE_IO;

    v = (uint16_t)(OREAD4(sc, OHCI_RH_PORT_STATUS(index)) >> 16);

#ifdef CONFIG_JTRANSCEIVER
    /* transceiver driver will update only relevant bits */
    trcv_host_port_change_get(sc->trcv, index, &v);
#endif

    DBG_V(DHCD_HUB, ("ohci_root_ctrl_transfer: port chage=0x%04x\n", v));

    return v;
}

static void ohci_port_interrupt_set(void *context, bool_t enable)
{
    ohci_softc_t *sc = (ohci_softc_t *)context;

    if (enable)
    {
        sc->sc_eintrs |= OHCI_RHSC;
        OWRITE4(sc, OHCI_INTERRUPT_ENABLE, OHCI_RHSC);
    }
}

result_t ohci_ioctl(jdevice_t self, drv_ioctl_t ioctl, void *arg)
{
    ohci_softc_t *sc;
    result_t rc = UWE_OK;
    DECLARE_FNAME("ohci_ioctl");

    if (!self)
	goto Exit;
    
    sc = (ohci_softc_t *)j_device_get_softc(self);
    if (!sc)
        goto Exit;

    switch (ioctl)
    {
#ifdef CONFIG_JTRANSCEIVER
    case DRV_IOCTL_HOST_PORT_CHANGE:
        DBG_I(DHCD_INTR, ("OHCI: Root hub port change detected\n"));
        root_hub_port_change(&(sc->sc_bus.rootsoftc));
        break;
#endif

    default:
        DBG_E(DHCD_TRANSFER, ("%s: Trying to invoke an unknown ioctl\n", 
            fname));
        goto Exit;
    }
Exit:
    return rc;
}

