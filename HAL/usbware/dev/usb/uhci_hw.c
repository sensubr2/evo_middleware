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

/*
 * USB Universal Host Controller driver.
 * Handles e.g. PIIX3 and PIIX4.
 *
 * UHCI spec: http://developer.intel.com/design/USB/UHCI11D.htm
 * USB spec: http://www.usb.org/developers/docs/usbspec.zip
 * PIIXn spec: ftp://download.intel.com/design/intarch/datashts/29055002.pdf
 *             ftp://download.intel.com/design/intarch/datashts/29056201.pdf
 */
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usb_quirks.h>
#include <dev/usb/root_hub.h>

#include <dev/usb/uhcireg.h>
#include <dev/usb/uhcivar.h>

/*
 * The UHCI controller is little endian, so on big endian machines
 * the data strored in memory needs to be swapped.
 */

struct uhci_pipe {
    struct usbd_pipe pipe;
    int_t nexttoggle;

    uint8_t aborting;
    usbd_xfer_handle abortstart, abortend;

    /* Info needed for different pipe kinds. */
    union {
        /* Control pipe */
        struct {
            uhci_soft_qh_t *sqh;
            jdma_handle reqdma;
            uhci_soft_td_t *setup, *stat;
            uint_t length;
        } ctl;
        /* Interrupt pipe */
        struct {
            int_t npoll;
            int_t isread;
            uhci_soft_qh_t **qhs;
        } intr;
        /* Bulk pipe */
        struct {
            uhci_soft_qh_t *sqh;
            uint_t length;
            int_t isread;
        } bulk;
        /* Iso pipe */
        struct iso {
            uhci_soft_td_t **stds;
            int_t next, inuse;
        } iso;
    } u;
};

static void             uhci_globalreset(uhci_softc_t *sc);
static result_t         uhci_portreset(uhci_softc_t *sc, int_t index);
static void             uhci_reset(uhci_softc_t *sc);
static result_t         uhci_run(uhci_softc_t *sc, int_t run);
static uhci_soft_td_t  *uhci_alloc_std(uhci_softc_t *sc);
static void             uhci_free_std(uhci_softc_t *sc, uhci_soft_td_t *std);
static uhci_soft_qh_t  *uhci_alloc_sqh(uhci_softc_t *sc);
static void             uhci_free_sqh(uhci_softc_t *sc, uhci_soft_qh_t *sqh);

static void             uhci_free_std_chain(uhci_softc_t *sc,
    uhci_soft_td_t *std, uhci_soft_td_t *stdend);
static result_t         uhci_alloc_std_chain(struct uhci_pipe *upipe,
    uhci_softc_t *sc, uint32_t len, int_t rd, uint16_t flags, phys_addr paddr,
    uhci_soft_td_t **sp, uhci_soft_td_t **ep);

static void             uhci_free_all_dma(uhci_softc_t *sc);
static void             uhci_poll_hub(void *addr);
static void             uhci_check_intr(uhci_softc_t *sc, uhci_intr_info_t *ii);
static void             uhci_idone(uhci_intr_info_t *ii);

static void             uhci_abort_xfer(usbd_xfer_handle xfer, 
    result_t status);

static void             uhci_add_ls_ctrl(uhci_softc_t *sc, uhci_soft_qh_t *sqh);
static void             uhci_add_hs_ctrl(uhci_softc_t *sc, uhci_soft_qh_t *sqh);
static void             uhci_add_bulk(uhci_softc_t *sc, uhci_soft_qh_t *sqh);
static void             uhci_remove_ls_ctrl(uhci_softc_t *sc,
    uhci_soft_qh_t *sqh);
static void             uhci_remove_hs_ctrl(uhci_softc_t *sc,
    uhci_soft_qh_t *sqh);
static void             uhci_remove_bulk(uhci_softc_t *sc, uhci_soft_qh_t *sqh);
static void             uhci_add_loop(uhci_softc_t *sc);
static void             uhci_rem_loop(uhci_softc_t *sc);

static result_t         uhci_setup_isoc(usbd_pipe_handle pipe);
static void             uhci_device_isoc_enter(usbd_xfer_handle xfer);

static result_t         uhci_allocm(struct usbd_bus *bus, jdma_handle *dma,
    uint32_t size);
static void             uhci_freem(struct usbd_bus *bus, jdma_handle *dma);

static usbd_xfer_handle uhci_allocx(struct usbd_bus *bus);
static void             uhci_freex(struct usbd_bus *bus, usbd_xfer_handle xfer);
static bool_t           uhci_is_active(struct usbd_bus *bus);
static result_t         uhci_suspend(usbd_bus_handle bus);
static result_t         uhci_resume(usbd_bus_handle bus);

static result_t         uhci_device_ctrl_start(usbd_xfer_handle xfer);
static void             uhci_device_ctrl_abort(usbd_xfer_handle, result_t);
static void             uhci_device_ctrl_close(usbd_pipe_handle pipe);
static void             uhci_device_ctrl_done(usbd_xfer_handle xfer);

static result_t         uhci_device_intr_start(usbd_xfer_handle xfer);
static void             uhci_device_intr_abort(usbd_xfer_handle, result_t);
static void             uhci_device_intr_close(usbd_pipe_handle pipe);
static void             uhci_device_intr_done(usbd_xfer_handle xfer);

static result_t         uhci_device_bulk_start(usbd_xfer_handle xfer);
static void             uhci_device_bulk_abort(usbd_xfer_handle, result_t);
static void             uhci_device_bulk_close(usbd_pipe_handle pipe);
static void             uhci_device_bulk_done(usbd_xfer_handle xfer);

static result_t         uhci_device_isoc_transfer(usbd_xfer_handle xfer);
static result_t         uhci_device_isoc_start(usbd_xfer_handle xfer);
static void             uhci_device_isoc_abort(usbd_xfer_handle, result_t);
static void             uhci_device_isoc_close(usbd_pipe_handle pipe);
static void             uhci_device_isoc_done(usbd_xfer_handle xfer);

static result_t         uhci_open(usbd_pipe_handle pipe);
static void             uhci_poll(struct usbd_bus *bus);

static result_t         uhci_device_request(usbd_xfer_handle xfer);

static void             uhci_add_intr(uhci_softc_t *sc, uhci_soft_qh_t *sqh);
static void             uhci_remove_intr(uhci_softc_t *sc, uhci_soft_qh_t *sqh);
static result_t         uhci_device_setintr(uhci_softc_t *sc,
    struct uhci_pipe *upipe, int_t ival);

static void             uhci_device_clear_toggle(usbd_pipe_handle pipe);
static void             uhci_noop(usbd_pipe_handle pipe);

static result_t         uhci_do_port_change(void *context, uint8_t index, 
    int_t value, bool_t set);
static uint16_t         uhci_get_port_status(void *context, uint8_t index);
static uint16_t         uhci_get_port_change(void *context, uint8_t index);
static void             uhci_port_interrupt_set(void *context, bool_t enable);

static __INLINE__ uhci_soft_qh_t *uhci_find_prev_qh(uhci_soft_qh_t *pqh,
    uhci_soft_qh_t *sqh);

#ifdef DEBUG
static void             uhci_dumpregs(uhci_softc_t *sc);
static void             uhci_dump_qhs(uhci_soft_qh_t *sqh);
static void             uhci_dump_qh(uhci_soft_qh_t *sqh);
static void             uhci_dump_tds(uhci_soft_td_t *std);
static void             uhci_dump_td(uhci_soft_td_t *std);
static void             uhci_dump_ii(uhci_intr_info_t *ii);
#endif

#define UWRITE1(sc, r, x) \
    do { \
        j_bus_space_write_1((sc)->io_res, (r), (x)); \
    } while (/*CONSTCOND*/0)

#define UWRITE2(sc, r, x) \
    do { \
        j_bus_space_write_2((sc)->io_res, (r), (x)); \
    } while (/*CONSTCOND*/0)

#define UWRITE4(sc, r, x) \
    do { \
        j_bus_space_write_4((sc)->io_res, (r), (x)); \
    } while (/*CONSTCOND*/0)

#define UREAD1(sc, r) (j_bus_space_read_1((sc)->io_res, (r)))
#define UREAD2(sc, r) (j_bus_space_read_2((sc)->io_res, (r)))
#define UREAD4(sc, r) (j_bus_space_read_4((sc)->io_res, (r)))

#define UHCICMD(sc, cmd) UWRITE2(sc, UHCI_CMD, cmd)
#define UHCISTS(sc) UREAD2(sc, UHCI_STS)

#define UHCI_RESET_TIMEOUT 100  /* ms, reset timeout */

#define UHCI_CURFRAME(sc) (UREAD2(sc, UHCI_FRNUM) & UHCI_FRNUM_MASK)

#define UHCI_INTR_ENDPT 1

struct usbd_bus_methods uhci_bus_methods = {
    uhci_open,
    uhci_poll,
    uhci_allocm,
    uhci_freem,
    uhci_allocx,
    uhci_freex,
    uhci_is_active,
    uhci_suspend,
    uhci_resume,
    NULL  /* get_frame_number */
};

struct usbd_pipe_methods uhci_device_ctrl_methods = {
    NULL,
    uhci_device_ctrl_start,
    uhci_device_ctrl_abort,
    uhci_device_ctrl_close,
    uhci_noop,
    uhci_device_ctrl_done,
};

struct usbd_pipe_methods uhci_device_intr_methods = {
    NULL,
    uhci_device_intr_start,
    uhci_device_intr_abort,
    uhci_device_intr_close,
    uhci_device_clear_toggle,
    uhci_device_intr_done,
};

struct usbd_pipe_methods uhci_device_bulk_methods = {
    NULL,
    uhci_device_bulk_start,
    uhci_device_bulk_abort,
    uhci_device_bulk_close,
    uhci_device_clear_toggle,
    uhci_device_bulk_done,
};

struct usbd_pipe_methods uhci_device_isoc_methods = {
    uhci_device_isoc_transfer,
    uhci_device_isoc_start,
    uhci_device_isoc_abort,
    uhci_device_isoc_close,
    uhci_noop,
    uhci_device_isoc_done,
};

static struct root_hub_methods uhci_root_hub_methods = {
    uhci_do_port_change,
    uhci_get_port_status,
    uhci_get_port_change,
    uhci_port_interrupt_set
};

#define uhci_add_intr_info(sc, ii) \
    LIST_INSERT_HEAD(&(sc)->sc_intrhead, (ii), list)
#define uhci_del_intr_info(ii) \
    do { \
        LIST_REMOVE((ii), list); \
        (ii)->list.le_prev = NULL; \
    } while (0)
#define uhci_active_intr_info(ii) ((ii)->list.le_prev != NULL)

static __INLINE__ uhci_soft_qh_t *uhci_find_prev_qh(uhci_soft_qh_t *pqh,
    uhci_soft_qh_t *sqh)
{
    DBG_X(DHCD_TRANSFER, ("uhci_find_prev_qh: pqh=%p sqh=%p\n", pqh, sqh));

    for (; pqh->hlink != sqh; pqh = pqh->hlink) 
    {
#if defined(DEBUG)
        if (le32toh(pqh->qh.qh_hlink) & UHCI_PTR_T) 
        {
            jprintf("uhci_find_prev_qh: QH not found\n");
            return (NULL);
        }
#endif
    }
    return (pqh);
}

void uhci_globalreset(uhci_softc_t *sc)
{
    UHCICMD(sc, UHCI_CMD_GRESET);       /* global reset */
    jdelay_ms(USB_BUS_RESET_DELAY);     /* wait a little */
    UHCICMD(sc, 0);                     /* do nothing */
}

result_t uhci_hw_init(uhci_softc_t *sc)
{
    result_t rc;
    int_t i, j;
    uhci_soft_qh_t *clsqh, *chsqh, *bsqh, *sqh, *lsqh;
    uhci_soft_td_t *std;
    root_hub_desc_t *root_desc;

    DBG_I(DHCD_INTR,("uhci_hw_init: start\n"));

    DBG_RUN(DHCD_INTR, DL_EX_VERBOSE, uhci_dumpregs(sc));

    LIST_INIT(&sc->sc_dma_allocs);

    UWRITE2(sc, UHCI_INTR, 0);          /* disable interrupts */
    uhci_globalreset(sc);                       /* reset the controller */
    uhci_reset(sc);

    /* Allocate and initialize real frame array. */
    rc = jdma_alloc(UHCI_FRAMELIST_COUNT * sizeof(uhci_physaddr_t),
        UHCI_FRAMELIST_ALIGN, 0, 0, 0, &sc->sc_dma);
    if (rc)
        return rc;

    sc->sc_pframes = KERNADDR(&sc->sc_dma, 0);
    UWRITE2(sc, UHCI_FRNUM, 0);         /* set frame number to 0 */
    UWRITE4(sc, UHCI_FLBASEADDR, DMAADDR(&sc->sc_dma, 0)); /* set frame list*/

    /*
     * Allocate a TD, inactive, that hangs from the last QH.
     * This is to avoid a bug in the PIIX that makes it run berserk
     * otherwise.
     */
    std = uhci_alloc_std(sc);
    if (std == NULL)
        return UWE_NOMEM;
    std->link.std = NULL;
    std->td.td_link = htole32(UHCI_PTR_T);
    std->td.td_status = htole32(0); /* inactive */
    std->td.td_token = htole32(0);
    std->td.td_buffer = htole32(0);

    /* Allocate the dummy QH marking the end and used for looping the QHs.*/
    lsqh = uhci_alloc_sqh(sc);
    if (lsqh == NULL)
        return UWE_NOMEM;
    lsqh->hlink = NULL;
    lsqh->qh.qh_hlink = htole32(UHCI_PTR_T);    /* end of QH chain */
    lsqh->elink = std;
    lsqh->qh.qh_elink = htole32(std->physaddr | UHCI_PTR_TD);
    sc->sc_last_qh = lsqh;

    /* Allocate the dummy QH where bulk traffic will be queued. */
    bsqh = uhci_alloc_sqh(sc);
    if (bsqh == NULL)
        return UWE_NOMEM;
    bsqh->hlink = lsqh;
    bsqh->qh.qh_hlink = htole32(lsqh->physaddr | UHCI_PTR_QH);
    bsqh->elink = NULL;
    bsqh->qh.qh_elink = htole32(UHCI_PTR_T);
    sc->sc_bulk_start = sc->sc_bulk_end = bsqh;

    /* Allocate dummy QH where high speed control traffic will be queued. */
    chsqh = uhci_alloc_sqh(sc);
    if (chsqh == NULL)
        return UWE_NOMEM;
    chsqh->hlink = bsqh;
    chsqh->qh.qh_hlink = htole32(bsqh->physaddr | UHCI_PTR_QH);
    chsqh->elink = NULL;
    chsqh->qh.qh_elink = htole32(UHCI_PTR_T);
    sc->sc_hctl_start = sc->sc_hctl_end = chsqh;

    /* Allocate dummy QH where control traffic will be queued. */
    clsqh = uhci_alloc_sqh(sc);
    if (clsqh == NULL)
        return UWE_NOMEM;
    clsqh->hlink = chsqh;
    clsqh->qh.qh_hlink = htole32(chsqh->physaddr | UHCI_PTR_QH);
    clsqh->elink = NULL;
    clsqh->qh.qh_elink = htole32(UHCI_PTR_T);
    sc->sc_lctl_start = sc->sc_lctl_end = clsqh;

    /*
     * Make all (virtual) frame list pointers point to the interrupt
     * queue heads and the interrupt queue heads at the control
     * queue head and point the physical frame list to the virtual.
     */
    for(i = 0; i < UHCI_VFRAMELIST_COUNT; i++) 
    {
        std = uhci_alloc_std(sc);
        sqh = uhci_alloc_sqh(sc);
        if (std == NULL || sqh == NULL)
            return UWE_NOMEM;
        std->link.sqh = sqh;
        std->td.td_link = htole32(sqh->physaddr | UHCI_PTR_QH);
        std->td.td_status = htole32(UHCI_TD_IOS); /* iso, inactive */
        std->td.td_token = htole32(0);
        std->td.td_buffer = htole32(0);
        sqh->hlink = clsqh;
        sqh->qh.qh_hlink = htole32(clsqh->physaddr | UHCI_PTR_QH);
        sqh->elink = NULL;
        sqh->qh.qh_elink = htole32(UHCI_PTR_T);
        sc->sc_vframes[i].htd = std;
        sc->sc_vframes[i].etd = std;
        sc->sc_vframes[i].hqh = sqh;
        sc->sc_vframes[i].eqh = sqh;
        for (j = i;
            j < UHCI_FRAMELIST_COUNT;
            j += UHCI_VFRAMELIST_COUNT)
        {
            sc->sc_pframes[j] = htole32(std->physaddr);
        }
    }

    LIST_INIT(&sc->sc_intrhead);

    /* Init root hub descriptor */
    root_desc = &sc->sc_bus.root_desc;
    root_desc->noport   = 2;
    root_desc->speed    = USB_SPEED_FULL;
    root_desc->self_powered = 1;
    root_desc->pwr_on_2_pwr_good = 200;

    /* Init the root hub */
    root_hub_init(&(sc->sc_bus.rootsoftc), &uhci_root_hub_methods,
        root_desc, sc); 

    if (jtask_init(&sc->sc_poll_handle, TASK_CONTROLLER))
        return UWE_NOMEM;

    /* Set up the bus struct. */
    sc->sc_bus.methods = &uhci_bus_methods;
    sc->sc_bus.pipe_size = sizeof(struct uhci_pipe);

    /* UHCI driver supports only a single physical buffer transfer */
    sc->sc_bus.support_map |= HCD_DATA_PHYS;
    
    DBG_V(DHCD_INTR, ("uhci_hw_init: enabling\n"));
    UWRITE2(sc, UHCI_INTR, UHCI_INTR_TOCRCIE | UHCI_INTR_RIE |
        UHCI_INTR_IOCE | UHCI_INTR_SPIE);       /* enable interrupts */

    UHCICMD(sc, UHCI_CMD_MAXP); /* Assume 64 byte packets at frame end */

    rc = uhci_run(sc, 1);
    if (rc)
        return rc;

    /* Start periodic port polling */
    jtask_schedule(sc->sc_poll_handle, 255, uhci_poll_hub, sc);

    return UWE_OK;
}

result_t uhci_hw_uninit(struct uhci_softc *sc, int_t flags)
{
    result_t rv = UWE_OK;

    sc->sc_dying = 1;

    UWRITE2(sc, UHCI_INTR, 0);          /* disable interrupts */
    uhci_run(sc, 0);
    
    jtask_stop(sc->sc_poll_handle);
    jtask_uninit(sc->sc_poll_handle);

    /* UnInit the Root-Hub */
    root_hub_uninit(&(sc->sc_bus.rootsoftc));
    return (rv);
}

void uhci_freemem(uhci_softc_t *sc)
{
    uhci_free_all_dma(sc);
    jdma_free(sc->sc_dma);
}

result_t uhci_allocm(struct usbd_bus *bus, jdma_handle *dma, uint32_t size)
{
    result_t rc;
    rc = jdma_alloc(size, 0, 0, 0, M_CACHABLE, dma);
#ifdef DEBUG
    if (rc)
        DBG_W(DHCD_TRANSFER, ("ehci_allocm: jdma_alloc()=%d\n", rc));
#endif
    return (rc ? UWE_NOMEM : UWE_OK);
}

void uhci_freem(struct usbd_bus *bus, jdma_handle *dma)
{
    jdma_free(*dma);
}

usbd_xfer_handle uhci_allocx(struct usbd_bus *bus)
{
    struct uhci_softc *sc = (struct uhci_softc *)bus;
    usbd_xfer_handle xfer;

    xfer = jmalloc(sizeof(struct uhci_xfer), M_ZERO);
    if (!xfer)
        return NULL;

    UXFER(xfer)->iinfo.sc = sc;
    
    return xfer;
}

void uhci_freex(struct usbd_bus *bus, usbd_xfer_handle xfer)
{
    jfree(xfer);
}

bool_t uhci_is_active(struct usbd_bus *bus)
{
    struct uhci_softc *sc = (struct uhci_softc *)bus;
    return (!sc->sc_dying);
}

/*
 * Shut down the controller when the system is going down.
 */
void uhci_shutdown(void *v)
{
    uhci_softc_t *sc = v;

    DBG_E(DHCD_INTR, ("uhci_shutdown: stopping the HC\n"));
    uhci_run(sc, 0); /* stop the controller */
}

/*
 * Handle suspend/resume.
 *
 * We need to switch to polling mode here, because this routine is
 * called from an interrupt context.  This is all right since we
 * are almost suspended anyway.
 */
static result_t uhci_suspend(usbd_bus_handle bus)
{
    struct uhci_softc *sc = (struct uhci_softc *)bus;
    int_t cmd;

    cmd = UREAD2(sc, UHCI_CMD);

    DBG_I(DHCD_POWER, ("uhci_suspend: sc=%p, (was %s), cmd=0x%x\n",
        sc, sc->sc_suspend ? "suspended" : "resumed", cmd));

        if (sc->sc_poll_handle != NULL)
            jtask_stop(sc->sc_poll_handle);

    /* stop the controller */
    uhci_run(sc, 0); 

        /* save some state if BIOS doesn't */
        sc->sc_saved_frnum = UREAD2(sc, UHCI_FRNUM);
        sc->sc_saved_sof = UREAD1(sc, UHCI_SOF);

    /* Disable intrs except resume */
    UWRITE2(sc, UHCI_INTR, UHCI_INTR_RIE); 

        UHCICMD(sc, cmd | UHCI_CMD_EGSM); /* enter global suspend */
        jdelay_ms(USB_RESUME_WAIT);
    sc->sc_suspend = 1;
    DBG_I(DHCD_POWER, ("uhci_suspend: cmd=0x%x\n", UREAD2(sc, UHCI_CMD)));
    return 0;
}

static result_t uhci_resume(usbd_bus_handle bus)
{
    struct uhci_softc *sc = (struct uhci_softc *)bus;
    int_t cmd;

    cmd = UREAD2(sc, UHCI_CMD);

    DBG_I(DHCD_POWER, ("uhci_resume: sc=%p, (was %s), cmd=0x%x\n",
        sc, sc->sc_suspend ? "suspended" : "resumed", cmd));

#ifdef DEBUG
    if (!sc->sc_suspend)
        DBG_E(DHCD_POWER, ("uhci_resume: weird, resume without suspend.\n"));
#endif

    sc->sc_suspend = 0;

    /* restore saved state */
    UWRITE4(sc, UHCI_FLBASEADDR, DMAADDR(&sc->sc_dma, 0));
    UWRITE2(sc, UHCI_FRNUM, sc->sc_saved_frnum);
    UWRITE1(sc, UHCI_SOF, sc->sc_saved_sof);

    UHCICMD(sc, cmd | UHCI_CMD_FGR); /* force global resume */
    jdelay_ms(USB_RESUME_DELAY);
    UHCICMD(sc, cmd & ~UHCI_CMD_EGSM); /* back to normal */
    UWRITE2(sc, UHCI_INTR, UHCI_INTR_TOCRCIE | UHCI_INTR_RIE |
        UHCI_INTR_IOCE | UHCI_INTR_SPIE); /* re-enable intrs */

    UHCICMD(sc, UHCI_CMD_MAXP);
    uhci_run(sc, 1); /* and start traffic again */
    jdelay_ms(USB_RESUME_RECOVERY);

    if (sc->sc_poll_handle != NULL)
        jtask_schedule(sc->sc_poll_handle, 255, uhci_poll_hub, sc);

    return 0;
}

#ifdef DEBUG
static void uhci_dumpregs(uhci_softc_t *sc)
{
    DBG_E(DHCD_TRANSFER, ("%s regs: cmd=%04x, sts=%04x, intr=%04x, frnum=%04x, "
        "flbase=%08lx, sof=%04x, portsc1=%04x, portsc2=%04x\n",
        j_device_get_nameunit(sc->sc_bus.bdev),
        UREAD2(sc, UHCI_CMD), UREAD2(sc, UHCI_STS),
        UREAD2(sc, UHCI_INTR), UREAD2(sc, UHCI_FRNUM),
        UREAD4(sc, UHCI_FLBASEADDR), UREAD1(sc, UHCI_SOF),
        UREAD2(sc, UHCI_PORTSC1), UREAD2(sc, UHCI_PORTSC2)));
}

void uhci_dump_td(uhci_soft_td_t *p)
{
    DBG_E(DHCD_TRANSFER, ("TD(%p) at %08lx = link=0x%08lx status=0x%08lx "
        "token=0x%08lx buffer=0x%08lx\n",
        p, (long)p->physaddr,
        (long)le32toh(p->td.td_link),
        (long)le32toh(p->td.td_status),
        (long)le32toh(p->td.td_token),
        (long)le32toh(p->td.td_buffer)));

    DBG_E(DHCD_TRANSFER, ("  errcnt=%ld,actlen=%ld pid=%02lx,addr=%ld,"
        "endpt=%ld,D=%ld,maxlen=%ld [%s%s%s%s%s%s%s%s%s]\n",
        UHCI_TD_GET_ERRCNT(le32toh(p->td.td_status)),
        UHCI_TD_GET_ACTLEN(le32toh(p->td.td_status)),
        UHCI_TD_GET_PID(le32toh(p->td.td_token)),
        UHCI_TD_GET_DEVADDR(le32toh(p->td.td_token)),
        UHCI_TD_GET_ENDPT(le32toh(p->td.td_token)),
        UHCI_TD_GET_DT(le32toh(p->td.td_token)),
        UHCI_TD_GET_MAXLEN(le32toh(p->td.td_token)),
	le32toh(p->td.td_status) & UHCI_TD_BITSTUFF ? "BitStuff " : "",
	le32toh(p->td.td_status) & UHCI_TD_CRCTO ? "CRTO " : "",
	le32toh(p->td.td_status) & UHCI_TD_NAK ? "Nak " : "",
	le32toh(p->td.td_status) & UHCI_TD_BABBLE ? "Babble " : "",
	le32toh(p->td.td_status) & UHCI_TD_DBUFFER ? "DBuffer " : "",
	le32toh(p->td.td_status) & UHCI_TD_STALLED ? "Stalled " : "",
	le32toh(p->td.td_status) & UHCI_TD_ACTIVE ? "Active " : "",
	le32toh(p->td.td_status) & UHCI_TD_IOC ? "IOC " : "",
	le32toh(p->td.td_status) & UHCI_TD_IOS ? "IOS " : "",
	le32toh(p->td.td_status) & UHCI_TD_LS ? "LowSpeed " : ""));
}

void uhci_dump_qh(uhci_soft_qh_t *sqh)
{
    if (!sqh)
        return;
    DBG_E(DHCD_TRANSFER, ("QH(%p) at %08x: hlink=%08lx elink=%08lx\n", sqh,
        (int_t)sqh->physaddr, le32toh(sqh->qh.qh_hlink),
        le32toh(sqh->qh.qh_elink)));
}

void uhci_dump_qhs(uhci_soft_qh_t *sqh)
{
    uhci_dump_qh(sqh);

    /* uhci_dump_qhs displays all the QHs and TDs from the given QH onwards
     * Traverses sideways first, then down.
     *
     * QH1
     * QH2
     * No QH
     * TD2.1
     * TD2.2
     * TD1.1
     * etc.
     *
     * TD2.x being the TDs queued at QH2 and QH1 being referenced from QH1.
     */


    if (sqh->hlink != NULL && !(le32toh(sqh->qh.qh_hlink) & UHCI_PTR_T))
        uhci_dump_qhs(sqh->hlink);
    else
        DBG_E(DHCD_TRANSFER, ("No QH\n"));

    if (sqh->elink != NULL && !(le32toh(sqh->qh.qh_elink) & UHCI_PTR_T))
        uhci_dump_tds(sqh->elink);
    else
        DBG_E(DHCD_TRANSFER, ("No TD\n"));
}

void uhci_dump_tds(uhci_soft_td_t *std)
{
    uhci_soft_td_t *td;

    for(td = std; td != NULL; td = td->link.std) 
    {
        uhci_dump_td(td);

        /* Check whether the link pointer in this TD marks
         * the link pointer as end of queue. This avoids
         * printing the free list in case the queue/TD has
         * already been moved there (seatbelt).
         */
        if (le32toh(td->td.td_link) & UHCI_PTR_T ||
            le32toh(td->td.td_link) == 0)
            break;
    }
}

static void uhci_dump_ii(uhci_intr_info_t *ii)
{
    usbd_pipe_handle pipe;
    usb_endpoint_descriptor_t *ed;
    usbd_device_handle dev;

#ifdef DEBUG 
#define DONE ii->isdone
#else
#define DONE 0
#endif
    if (ii == NULL) 
    {
        jprintf("ii NULL\n");
        return;
    }
    if (ii->xfer == NULL) 
    {
        jprintf("ii %p: done=%d xfer=NULL\n",
            ii, DONE);
        return;
    }
    pipe = ii->xfer->pipe;
    if (pipe == NULL) 
    {
        jprintf("ii %p: done=%d xfer=%p pipe=NULL\n",
            ii, DONE, ii->xfer);
        return;
    }
    if (pipe->endpoint == NULL) 
    {
        jprintf("ii %p: done=%d xfer=%p pipe=%p pipe->endpoint=NULL\n",
            ii, DONE, ii->xfer, pipe);
        return;
    }
    if (pipe->device == NULL) 
    {
        jprintf("ii %p: done=%d xfer=%p pipe=%p pipe->device=NULL\n",
            ii, DONE, ii->xfer, pipe);
        return;
    }
    ed = pipe->endpoint->edesc;
    dev = pipe->device;
    jprintf("ii %p: done=%d xfer=%p dev=%p vid=0x%04x pid=0x%04x addr=%d "
        "pipe=%p ep=0x%02x attr=0x%02x\n",
        ii, DONE, ii->xfer, dev,
        UGETW(dev->ddesc.idVendor),
        UGETW(dev->ddesc.idProduct),
        dev->address, pipe,
        ed->bEndpointAddress, ed->bmAttributes);
#undef DONE
}

void uhci_dump_iis(struct uhci_softc *sc)
{
    uhci_intr_info_t *ii;

    jprintf("intr_info list:\n");
    for (ii = LIST_FIRST(&sc->sc_intrhead); ii; ii = LIST_NEXT(ii, list))
        uhci_dump_ii(ii);
}

#endif

/*
 * This routine is executed periodically and simulates interrupts
 * from the root controller interrupt pipe for port status change.
 */
void uhci_poll_hub(void *addr)
{
    uhci_softc_t *sc = (uhci_softc_t *)addr;

    DBG_X(DHCD_HUB, ("UHCI: Polling root hub ports\n"));

    /* Check if there was any change */
    if ((UREAD2(sc, UHCI_PORTSC1) & (UHCI_PORTSC_CSC|UHCI_PORTSC_OCIC)) ||
        (UREAD2(sc, UHCI_PORTSC2) & (UHCI_PORTSC_CSC|UHCI_PORTSC_OCIC)))
    {
        DBG_I(DHCD_HUB, ("UHCI: Port change detected (portsc1: 0x%x, portsc2: "
            "0x%x)\n", UREAD2(sc, UHCI_PORTSC1), UREAD2(sc, UHCI_PORTSC2)));
        root_hub_port_change(&(sc->sc_bus.rootsoftc));
    }

    /* Continue polling */
    jtask_schedule(sc->sc_poll_handle, 255, uhci_poll_hub, sc);
}

/*
 * Let the last QH loop back to the high speed control transfer QH.
 * This is what intel calls "bandwidth reclamation" and improves
 * USB performance a lot for some devices.
 * If we are already looping, just count it.
 */
void uhci_add_loop(uhci_softc_t *sc) 
{
    if (++sc->sc_loops == 1) 
    {
        DBG_V(DHCD_TRANSFER ,("uhci_start_loop: add\n"));
        /* Note, we don't loop back the soft pointer. */
        sc->sc_last_qh->qh.qh_hlink =
            htole32(sc->sc_hctl_start->physaddr | UHCI_PTR_QH);
    }
}

void uhci_rem_loop(uhci_softc_t *sc) 
{
    if (--sc->sc_loops == 0) 
    {
        DBG_V(DHCD_TRANSFER, ("uhci_end_loop: remove\n"));
        sc->sc_last_qh->qh.qh_hlink = htole32(UHCI_PTR_T);
    }
}

/* Add high speed control QH */
void uhci_add_hs_ctrl(uhci_softc_t *sc, uhci_soft_qh_t *sqh)
{
    uhci_soft_qh_t *eqh;

    DBG_V(DHCD_TRANSFER, ("uhci_add_ctrl: sqh=%p\n", sqh));
    eqh = sc->sc_hctl_end;
    sqh->hlink       = eqh->hlink;
    sqh->qh.qh_hlink = eqh->qh.qh_hlink;
    eqh->hlink       = sqh;
    eqh->qh.qh_hlink = htole32(sqh->physaddr | UHCI_PTR_QH);
    sc->sc_hctl_end = sqh;
#ifdef UHCI_CTL_LOOP
    uhci_add_loop(sc);
#endif
}

/* Remove high speed control QH */
void uhci_remove_hs_ctrl(uhci_softc_t *sc, uhci_soft_qh_t *sqh)
{
    uhci_soft_qh_t *pqh;

    DBG_V(DHCD_TRANSFER, ("uhci_remove_hs_ctrl: sqh=%p\n", sqh));
#ifdef UHCI_CTL_LOOP
    uhci_rem_loop(sc);
#endif
    /*
     * The T bit should be set in the elink of the QH so that the HC
     * doesn't follow the pointer.  This condition may fail if the
     * the transferred packet was short so that the QH still points
     * at the last used TD.
     * In this case we set the T bit and wait a little for the HC
     * to stop looking at the TD.
     */
    if (!(sqh->qh.qh_elink & htole32(UHCI_PTR_T))) 
    {    
        sqh->qh.qh_elink = htole32(UHCI_PTR_T);
        jdelay_us(UHCI_QH_REMOVE_DELAY);
    }

    pqh = uhci_find_prev_qh(sc->sc_hctl_start, sqh);
    pqh->hlink = sqh->hlink;
    pqh->qh.qh_hlink = sqh->qh.qh_hlink;
    jdelay_us(UHCI_QH_REMOVE_DELAY);
    if (sc->sc_hctl_end == sqh)
        sc->sc_hctl_end = pqh;
}

/* Add low speed control QH. */
void uhci_add_ls_ctrl(uhci_softc_t *sc, uhci_soft_qh_t *sqh)
{
    uhci_soft_qh_t *eqh;

    DBG_V(DHCD_TRANSFER, ("uhci_add_ls_ctrl: sqh=%p\n", sqh));
    eqh = sc->sc_lctl_end;
    sqh->hlink = eqh->hlink;
    sqh->qh.qh_hlink = eqh->qh.qh_hlink;
    eqh->hlink = sqh;
    eqh->qh.qh_hlink = htole32(sqh->physaddr | UHCI_PTR_QH);
    sc->sc_lctl_end = sqh;
}

/* Remove low speed control QH. */
void uhci_remove_ls_ctrl(uhci_softc_t *sc, uhci_soft_qh_t *sqh)
{
    uhci_soft_qh_t *pqh;

    DBG_V(DHCD_TRANSFER, ("uhci_remove_ls_ctrl: sqh=%p\n", sqh));
    /* See comment in uhci_remove_hs_ctrl() */
    if (!(sqh->qh.qh_elink & htole32(UHCI_PTR_T))) 
    {
        sqh->qh.qh_elink = htole32(UHCI_PTR_T);
        jdelay_us(UHCI_QH_REMOVE_DELAY);
    }
    pqh = uhci_find_prev_qh(sc->sc_lctl_start, sqh);
    pqh->hlink = sqh->hlink;
    pqh->qh.qh_hlink = sqh->qh.qh_hlink;
    jdelay_us(UHCI_QH_REMOVE_DELAY);
    if (sc->sc_lctl_end == sqh)
        sc->sc_lctl_end = pqh;
}

/* Add bulk QH. */
void uhci_add_bulk(uhci_softc_t *sc, uhci_soft_qh_t *sqh)
{
    uhci_soft_qh_t *eqh;

    DBG_V(DHCD_TRANSFER, ("uhci_add_bulk: sqh=%p\n", sqh));
    eqh = sc->sc_bulk_end;
    sqh->hlink = eqh->hlink;
    sqh->qh.qh_hlink = eqh->qh.qh_hlink;
    eqh->hlink = sqh;
    eqh->qh.qh_hlink = htole32(sqh->physaddr | UHCI_PTR_QH);
    sc->sc_bulk_end = sqh;
    uhci_add_loop(sc);
}

/* Remove bulk QH */
void uhci_remove_bulk(uhci_softc_t *sc, uhci_soft_qh_t *sqh)
{
    uhci_soft_qh_t *pqh;

    DBG_V(DHCD_TRANSFER, ("uhci_remove_bulk: sqh=%p\n", sqh));
    uhci_rem_loop(sc);
    /* See comment in uhci_remove_hs_ctrl() */
    if (!(sqh->qh.qh_elink & htole32(UHCI_PTR_T))) 
    {
        sqh->qh.qh_elink = htole32(UHCI_PTR_T);
        jdelay_us(UHCI_QH_REMOVE_DELAY);
    }
    pqh = uhci_find_prev_qh(sc->sc_bulk_start, sqh);
    pqh->hlink       = sqh->hlink;
    pqh->qh.qh_hlink = sqh->qh.qh_hlink;
    jdelay_us(UHCI_QH_REMOVE_DELAY);
    if (sc->sc_bulk_end == sqh)
        sc->sc_bulk_end = pqh;
}

static int_t uhci_intr1(uhci_softc_t *);

int_t uhci_intr(void *arg)
{
    uhci_softc_t *sc = arg;
    int_t rc = ISR_DONT_CALL_SOFT_INTR;

    if (sc->sc_dying)
        goto Exit;

    DBG_I(DHCD_INTR, ("uhci_intr: real interrupt\n"));

    rc = uhci_intr1(sc);
Exit:
    return rc;
}

int_t uhci_intr1(uhci_softc_t *sc)
{
    uint16_t status, ack;
    int_t rc = ISR_DONT_CALL_SOFT_INTR;

    /*
     * It can happen that an interrupt will be delivered to
     * us before the device has been fully attached and the
     * softc struct has been configured. Usually this happens
     * when kldloading the USB support as a module after the
     * system has been booted. If we detect this condition,
     * we need to squelch the unwanted interrupts until we're
     * ready for them.
     */
    if (sc->sc_bus.bdev == NULL) 
    {
        UWRITE2(sc, UHCI_STS, 0xFFFF);  /* ack pending interrupts */
        uhci_run(sc, 0);                /* stop the controller */
        UWRITE2(sc, UHCI_INTR, 0);      /* disable interrupts */
        rc = ISR_NOT_RECOGNIZED;
        goto Exit;
    }

    DBG_RUN(DHCD_INTR, DL_EX_VERBOSE, uhci_dumpregs(sc));

    status = UREAD2(sc, UHCI_STS) & UHCI_STS_ALLINTRS;
    if (status == 0)    /* The interrupt was not for us. */
    {
        rc = ISR_NOT_RECOGNIZED;
        goto Exit;
    }

    if (sc->sc_suspend) 
    {
        /* We only accept remote wakeup interrupts in suspend */
        if (status & UHCI_STS_RD) 
    {
            UWRITE2(sc, UHCI_STS, UHCI_STS_RD);
            jprintf("%s: resume detected\n", 
                j_device_get_nameunit(sc->sc_bus.bdev));
            sc->sc_flags |= UHCI_SCFLG_RUN_RESUME;
            return ISR_CALL_SOFT_INTR;
        }

        jprintf("%s: interrupt while not operating ignored\n",
            j_device_get_nameunit(sc->sc_bus.bdev));
        UWRITE2(sc, UHCI_STS, status); /* acknowledge the ints */
        goto Exit;
    }

    ack = 0;
    if (status & UHCI_STS_USBINT)
        ack |= UHCI_STS_USBINT;
    if (status & UHCI_STS_USBEI)
        ack |= UHCI_STS_USBEI;
    if (status & UHCI_STS_RD) 
    {
        ack |= UHCI_STS_RD;
#ifdef DEBUG
        jprintf("%s: resume detect\n", j_device_get_nameunit(sc->sc_bus.bdev));
#endif
    }
    if (status & UHCI_STS_HSE) 
    {
        ack |= UHCI_STS_HSE;
        jprintf("%s: host system error\n",
            j_device_get_nameunit(sc->sc_bus.bdev));
    }
    if (status & UHCI_STS_HCPE) 
    {
        ack |= UHCI_STS_HCPE;
        jprintf("%s: host controller process error\n",
            j_device_get_nameunit(sc->sc_bus.bdev));
    }
    if (status & UHCI_STS_HCH) 
    {
        /* no acknowledge needed */
        if (!sc->sc_dying) 
        {
            jprintf("%s: host controller halted\n",
                j_device_get_nameunit(sc->sc_bus.bdev));
        }
        sc->sc_dying = 1;
    }

    if (!ack)
        goto Exit;
    UWRITE2(sc, UHCI_STS, ack); /* acknowledge the ints */

    sc->sc_bus.no_intrs++;


    DBG_V(DHCD_INTR, ("%s: uhci_intr: exit\n",
        j_device_get_nameunit(sc->sc_bus.bdev)));

    rc = ISR_CALL_SOFT_INTR;
Exit:
    return rc;
}

/* Calls uhci interrupt from normal context */
static void uhci_intr1dsr(void *arg)
{
    if (uhci_intr1(arg) == ISR_CALL_SOFT_INTR)
        uhci_softintr(arg);
}

void uhci_softintr(void *v)
{
    uhci_softc_t *sc = v;
    uhci_intr_info_t *ii, *nextii;

    DBG_I(DHCD_INTR,("%s: uhci_softintr (%ld)\n", 
        j_device_get_nameunit(sc->sc_bus.bdev), sc->sc_bus.intr_context));

    sc->sc_bus.intr_context++;
    if (sc->sc_suspend && (sc->sc_flags & UHCI_SCFLG_RUN_RESUME))
    {
        jprintf("Uhci detected resume\n");
        sc->sc_bus.intr_context--;
        controller_usb_resume(sc->sc_bus.usb_wrap);
        sc->sc_flags &= ~UHCI_SCFLG_RUN_RESUME;
        return;
    }

    /*
     * Interrupts on UHCI really suck.  When the host controller
     * interrupts because a transfer is completed there is no
     * way of knowing which transfer it was.  You can scan down
     * the TDs and QHs of the previous frame to limit the search,
     * but that assumes that the interrupt was not delayed by more
     * than 1 ms, which may not always be true (e.g. after debug
     * output on a slow console).
     * We scan all interrupt descriptors to see if any have
     * completed.
     */
    LIST_FOREACH_SAFE(ii, &sc->sc_intrhead, list, nextii)
        uhci_check_intr(sc, ii);

    sc->sc_bus.intr_context--;
}

static void uhci_set_qh_and_start_ctrl_xfer(uhci_softc_t *sc,
    struct uhci_pipe *pipe, uhci_soft_td_t *first_td, uint8_t speed) 
{ 
    uhci_soft_qh_t *sqh = pipe->u.ctl.sqh; 

    sqh->elink = first_td; 
    sqh->qh.qh_elink = htole32(first_td->physaddr | UHCI_PTR_TD); 

    if (speed == USB_SPEED_LOW) 
        uhci_add_ls_ctrl(sc, sqh); 
    else 
        uhci_add_hs_ctrl(sc, sqh); 
} 

/* Check for an interrupt. */
void uhci_check_intr(uhci_softc_t *sc, uhci_intr_info_t *ii)
{
    uhci_soft_td_t *std, *lstd;
    uint32_t status;

    DBG_V(DHCD_INTR, ("uhci_check_intr: ii=%p\n", ii));
#ifdef DEBUG
    if (ii == NULL) 
    {
        jprintf("uhci_check_intr: no ii? %p\n", ii);
        return;
    }
#endif
    if (ii->xfer->status == UWE_ABORTED ||
        ii->xfer->status == UWE_TIMEDOUT) 
    {
        DBG_I(DHCD_INTR, ("uhci_check_intr: aborted xfer=%p\n", ii->xfer));
        return;
    }

    if (ii->stdstart == NULL)
        return;
    lstd = ii->stdend;
#ifdef DEBUG 
    if (lstd == NULL) 
    {
        jprintf("uhci_check_intr: std==0\n");
        return;
    }
#endif
    /*
     * If the last TD is still active we need to check whether there
     * is an error somewhere in the middle, or whether there was a
     * short packet (SPD and not ACTIVE).
     */
    if (le32toh(lstd->td.td_status) & UHCI_TD_ACTIVE) 
    {
        DBG_X(DHCD_INTR, ("uhci_check_intr: active ii=%p\n", ii));
        for (std = ii->stdstart; std != lstd; std = std->link.std) 
        {
            status = le32toh(std->td.td_status);
            /* If there's an active TD the xfer isn't done. */
            if (status & UHCI_TD_ACTIVE)
                break;
            /* Any kind of error makes the xfer done. */
            if (status & UHCI_TD_STALLED)
                goto done;
            /* We want short packets, and it is short: it's done */
            if ((status & UHCI_TD_SPD) && UHCI_TD_GET_ACTLEN(status) <
                UHCI_TD_GET_MAXLEN(le32toh(std->td.td_token)))
            {
                if ((ii->xfer->pipe->endpoint->edesc->bmAttributes & 
                    UE_XFERTYPE) == UE_CONTROL) 
                { 
                    /* We need to send the last td again */ 
                    struct uhci_pipe *upipe = (struct uhci_pipe *) 
                        ii->xfer->pipe; 
                    uhci_soft_qh_t *sqh = upipe->u.ctl.sqh; 

                    sqh->elink = lstd; 
                    sqh->qh.qh_elink = htole32(lstd->physaddr | UHCI_PTR_TD); 
                } 
                else
                    goto done;
            }
        }
        DBG_X(DHCD_INTR, ("uhci_check_intr: ii=%p std=%p still active\n",
            ii, ii->stdstart));
        return;
    }
done:
    DBG_V(DHCD_INTR, ("uhci_check_intr: ii=%p done\n", ii));

    uhci_idone(ii);
}

void uhci_idone(uhci_intr_info_t *ii)
{
    usbd_xfer_handle xfer = ii->xfer;
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;
    uhci_soft_td_t *std;
    uint32_t status = 0, nstatus;
    uint32_t actlen;

    DBG_V(DHCD_TRANSFER, ("uhci_idone: ii=%p\n", ii));

#ifdef DEBUG
    if (ii->isdone) 
    {
        DBG_X(DHCD_TRANSFER, ("uhci_idone: ii is done!\n"));
        DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_ii(ii));
        return;
    }
    ii->isdone = 1;
#endif

    if (xfer->nframes != 0) 
    {
        /* Isoc transfer, do things differently. */
        uhci_soft_td_t **stds = upipe->u.iso.stds;
        int_t n;
        uint16_t len;
        uint32_t nframes, i;

        DBG_I(DHCD_TRANSFER,("uhci_idone: ii=%p isoc ready\n", ii));

        nframes = xfer->nframes;
        actlen = 0;
        n = UXFER(xfer)->curframe;
        for (i = 0; i < nframes; i++) 
        {
            std = stds[n];
            
            DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_td(std));

            if (++n >= UHCI_VFRAMELIST_COUNT)
                n = 0;
            status = le32toh(std->td.td_status);
            len = (uint16_t)UHCI_TD_GET_ACTLEN(status);
            xfer->frlengths[i] = len;
            actlen += len;
        }
        upipe->u.iso.inuse -= nframes;
        xfer->actlen = actlen;
        xfer->status = UWE_OK;
        goto end;
    }

    DBG_V(DHCD_TRANSFER, ("uhci_idone: ii=%p, xfer=%p, pipe=%p ready\n", 
        ii, xfer, upipe));
    DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_tds(ii->stdstart));

    /* The transfer is done, compute actual length and status. */
    actlen = 0;
    for (std = ii->stdstart; std != NULL; std = std->link.std) 
    {
        nstatus = le32toh(std->td.td_status);
        if (nstatus & UHCI_TD_ACTIVE)
            break;

        status = nstatus;
        if (UHCI_TD_GET_PID(le32toh(std->td.td_token)) != UHCI_TD_PID_SETUP)
            actlen += UHCI_TD_GET_ACTLEN(status);
        else 
        {
            /*
             * UHCI will report CRCTO in addition to a STALL or NAK
             * for a SETUP transaction.  See section 3.2.2, 
             * "TD CONTROL AND STATUS".
             */
            if (status & (UHCI_TD_STALLED | UHCI_TD_NAK))
                status &= ~UHCI_TD_CRCTO;
        }
    }
    /* If there are left over TDs we need to update the toggle. */
    if (std != NULL)
        upipe->nexttoggle = UHCI_TD_GET_DT(le32toh(std->td.td_token));

    status &= UHCI_TD_ERROR;
    DBG_I(DHCD_TRANSFER, ("uhci_idone: actlen=%ld, status=0x%lx\n", 
        actlen, status));
    xfer->actlen = actlen;
    if (status != 0) 
    {
        DBG_W(DHCD_TRANSFER, ("uhci_idone: error, addr=%d, endpt=0x%02x, "
            "status 0x%08lx\n",
            xfer->pipe->device->address,
            xfer->pipe->endpoint->edesc->bEndpointAddress,
            status));

        if (status == UHCI_TD_STALLED)
            xfer->status = UWE_STALLED;
        else
            xfer->status = UWE_IO; /* more info XXX */
    }
    else 
        xfer->status = UWE_OK;

end:
    usb_transfer_complete(xfer);
    DBG_X(DHCD_TRANSFER, ("uhci_idone: ii=%p done\n", ii));
}

void uhci_poll(struct usbd_bus *bus)
{
    uhci_softc_t *sc = (uhci_softc_t *)bus;

    if (UREAD2(sc, UHCI_STS) & UHCI_STS_USBINT)
        uhci_intr1dsr(sc);
}

void uhci_reset(uhci_softc_t *sc)
{
    int_t n;

    UHCICMD(sc, UHCI_CMD_HCRESET);
    /* The reset bit goes low when the controller is done. */
    for (n = 0; 
        n < UHCI_RESET_TIMEOUT && (UREAD2(sc, UHCI_CMD) & UHCI_CMD_HCRESET);
        n++)
    {
        jdelay_ms(2);
    }
    if (n >= UHCI_RESET_TIMEOUT)
    {
        jprintf("%s: controller did not reset\n", 
            j_device_get_nameunit(sc->sc_bus.bdev));
    }
}

result_t uhci_run(uhci_softc_t *sc, int_t run)
{
    int_t n;
    uint16_t running, cmd;

    run = run != 0;
    DBG_I(DHCD_INTR, ("uhci_run: setting run=%d\n", run));
    cmd = UREAD2(sc, UHCI_CMD);
    if (run)
        cmd |= UHCI_CMD_RS;
    else
        cmd &= ~UHCI_CMD_RS;
    UHCICMD(sc, cmd);
    for(n = 0; n < 10; n++) 
    {
        running = !(UREAD2(sc, UHCI_STS) & UHCI_STS_HCH);
        /* return when we've entered the state we want */
        if (run == running) 
        {
            DBG_I(DHCD_TRANSFER, ("uhci_run: done cmd=0x%x sts=0x%x\n",
                UREAD2(sc, UHCI_CMD), UREAD2(sc, UHCI_STS)));
            return UWE_OK;
        }
        jdelay_ms(2);
    }
    jprintf("%s: cannot %s\n", j_device_get_nameunit(sc->sc_bus.bdev),
        run ? "start" : "stop");
    return UWE_IO;
}

/*
 * Memory management routines.
 *  uhci_alloc_std allocates TDs
 *  uhci_alloc_sqh allocates QHs
 * These two routines do their own free list management,
 * partly for speed, partly because allocating DMAable memory
 * has page size granularaity so much memory would be wasted if
 * only one TD/QH (32 bytes) was placed in each allocated chunk.
 */
uhci_soft_td_t *uhci_alloc_std(uhci_softc_t *sc)
{
    uhci_soft_td_t *std;
    result_t rc;
    int_t i, offs;
    uhci_dma_allocs_t *dmaw;

    if (sc->sc_freetds == NULL) 
    {
        DBG_V(DHCD_TRANSFER, ("uhci_alloc_std: allocating chunk\n"));

        dmaw = jmalloc(sizeof(uhci_dma_allocs_t), 0);
        if (!dmaw)
            return (0);

        rc = jdma_alloc(UHCI_STD_SIZE * UHCI_STD_CHUNK, UHCI_TD_ALIGN,
            0, 0, 0, &dmaw->dma);
        if (rc)
            return NULL;

        LIST_INSERT_HEAD(&(sc->sc_dma_allocs), (dmaw), list);

        for(i = 0; i < UHCI_STD_CHUNK; i++) 
        {
            offs = i * UHCI_STD_SIZE;
            std = KERNADDR(&dmaw->dma, offs);
            std->physaddr = DMAADDR(&dmaw->dma, offs);
            std->link.std = sc->sc_freetds;
            sc->sc_freetds = std;
        }
    }
    std = sc->sc_freetds;
    sc->sc_freetds = std->link.std;
    j_memset(&std->td, 0, sizeof(uhci_td_t));
    return std;
}

void uhci_free_std(uhci_softc_t *sc, uhci_soft_td_t *std)
{
#ifdef DEBUG
#define TD_IS_FREE 0x12345678
    if (le32toh(std->td.td_token) == TD_IS_FREE) 
    {
        jprintf("uhci_free_std: freeing free TD %p\n", std);
        return;
    }
    std->td.td_token = htole32(TD_IS_FREE);
#endif

    std->link.std = sc->sc_freetds;
    sc->sc_freetds = std;
}

static void uhci_free_all_dma(uhci_softc_t *sc)
{
    uhci_dma_allocs_t *p;

    while ((p = LIST_FIRST(&(sc->sc_dma_allocs))) != NULL)
    {
        LIST_REMOVE(p, list);
        jdma_free(p->dma);
        jfree(p);
    }
}

uhci_soft_qh_t *uhci_alloc_sqh(uhci_softc_t *sc)
{
    uhci_soft_qh_t *sqh;
    result_t rc;
    int_t i, offs;
    uhci_dma_allocs_t *dmaw;

    if (sc->sc_freeqhs == NULL) 
    {
        DBG_V(DHCD_TRANSFER, ("uhci_alloc_sqh: allocating chunk\n"));

        dmaw = jmalloc(sizeof(uhci_dma_allocs_t), 0);
        if (!dmaw)
            return (0);

        rc = jdma_alloc(UHCI_SQH_SIZE * UHCI_SQH_CHUNK, UHCI_QH_ALIGN, 0, 0, 0,
            &dmaw->dma);
	if (rc)
	    return NULL;

        LIST_INSERT_HEAD(&(sc->sc_dma_allocs), (dmaw), list);

        for(i = 0; i < UHCI_SQH_CHUNK; i++) 
        {
            offs = i * UHCI_SQH_SIZE;
            sqh = KERNADDR(&dmaw->dma, offs);
            sqh->physaddr = DMAADDR(&dmaw->dma, offs);
            sqh->hlink = sc->sc_freeqhs;
            sc->sc_freeqhs = sqh;
        }
    }
    sqh = sc->sc_freeqhs;
    sc->sc_freeqhs = sqh->hlink;
    j_memset(&sqh->qh, 0, sizeof(uhci_qh_t));
    return (sqh);
}

void uhci_free_sqh(uhci_softc_t *sc, uhci_soft_qh_t *sqh)
{
    sqh->hlink = sc->sc_freeqhs;
    sc->sc_freeqhs = sqh;
}

void uhci_free_std_chain(uhci_softc_t *sc, uhci_soft_td_t *std,
    uhci_soft_td_t *stdend)
{
    uhci_soft_td_t *p;

    for (; std != stdend; std = p) 
    {
        p = std->link.std;
        uhci_free_std(sc, std);
    }
}

result_t uhci_alloc_std_chain(struct uhci_pipe *upipe, uhci_softc_t *sc, 
    uint32_t len, int_t rd, uint16_t flags, phys_addr paddr,
    uhci_soft_td_t **sp, uhci_soft_td_t **ep)
{
    uhci_soft_td_t *p, *lastp;
    uhci_physaddr_t lastlink;
    int_t i, tog;
    uint16_t maxp, l;
    uint32_t status, ntd;
    uint8_t addr = upipe->pipe.device->address;
    uint8_t endpt = upipe->pipe.endpoint->edesc->bEndpointAddress;

    DBG_X(DHCD_TRANSFER, ("uhci_alloc_std_chain: addr=%d endpt=%d "
        "len=%ld speed=%d flags=0x%x\n", addr, UE_GET_ADDR(endpt), len,
        upipe->pipe.device->speed, flags));
    maxp = UGETW(upipe->pipe.endpoint->edesc->wMaxPacketSize);
    if (maxp == 0) 
    {
        jprintf("uhci_alloc_std_chain: maxp=0\n");
        return UWE_INVAL;
    }
    ntd = (len + maxp - 1) / maxp;
    if ((!len) || ((flags & USBD_FORCE_SHORT_XFER) && (len % maxp == 0)))
        ntd++;
    DBG_X(DHCD_TRANSFER, ("uhci_alloc_std_chain: maxp=%d ntd=%ld\n", 
        maxp, ntd));
    if (ntd == 0) 
    {
        *sp = *ep = 0;
        DBG_E(DHCD_TRANSFER, ("uhci_alloc_std_chain: ntd=0\n"));
        return UWE_OK;
    }
    tog = upipe->nexttoggle;
    if (ntd % 2 == 0)
        tog ^= 1;
    upipe->nexttoggle = tog ^ 1;
    lastp = NULL;
    lastlink = UHCI_PTR_T;
    ntd--;
    status = UHCI_TD_ZERO_ACTLEN(UHCI_TD_SET_ERRCNT(3) | UHCI_TD_ACTIVE);
    if (upipe->pipe.device->speed == USB_SPEED_LOW)
        status |= UHCI_TD_LS;
    if (rd)
        status |= UHCI_TD_SPD;
    for (i = ntd; i >= 0; i--) 
    {
        p = uhci_alloc_std(sc);
        if (p == NULL) 
        {
            uhci_free_std_chain(sc, lastp, NULL);
            return UWE_NOMEM;
        }
        p->link.std = lastp;
        p->td.td_link = htole32(lastlink | UHCI_PTR_VF | UHCI_PTR_TD);
        lastp = p;
        lastlink = p->physaddr;
        p->td.td_status = htole32(status);
        if (i == ntd) 
        {
            /* last TD */
            l = (uint16_t)(len % maxp);
            if (l == 0 && !(flags & USBD_FORCE_SHORT_XFER))
                l = maxp;
            *ep = p;
        } 
        else
            l = maxp;
        p->td.td_token = htole32(rd ? UHCI_TD_IN (l, endpt, addr, tog) :
                UHCI_TD_OUT(l, endpt, addr, tog));
        p->td.td_buffer = htole32(len ? (paddr + i * maxp) : 0);
        tog ^= 1;
    }
    *sp = lastp;
    DBG_X(DHCD_TRANSFER, ("uhci_alloc_std_chain: nexttog=%d\n",
        upipe->nexttoggle));
    return UWE_OK;
}

void uhci_device_clear_toggle(usbd_pipe_handle pipe)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)pipe;
    upipe->nexttoggle = 0;
}

void uhci_noop(usbd_pipe_handle pipe)
{
}

result_t uhci_device_bulk_start(usbd_xfer_handle xfer)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;
    usbd_device_handle dev = upipe->pipe.device;
    uhci_softc_t *sc = (uhci_softc_t *)dev->bus;
    uhci_intr_info_t *ii = &UXFER(xfer)->iinfo;
    uhci_soft_td_t *data, *dataend;
    uhci_soft_qh_t *sqh;
    result_t err;
    int_t isread;
    uint32_t len;
    uint8_t endpt;

    DBG_I(DHCD_TRANSFER, ("uhci_device_bulk_start: xfer=%p len=%ld "
        "flags=%d ii=%p\n", xfer, xfer->length, xfer->flags, ii));

    if (sc->sc_dying)
        return UWE_IO;

#ifdef DEBUG
    if (xfer->rqflags & URQ_REQUEST)
        j_panic("uhci_device_bulk_transfer: a request");
#endif

    len = xfer->length;
    endpt = upipe->pipe.endpoint->edesc->bEndpointAddress;
    isread = UE_GET_DIR(endpt) == UE_DIR_IN;
    sqh = upipe->u.bulk.sqh;

    upipe->u.bulk.isread = isread;
    upipe->u.bulk.length = len;

    err = uhci_alloc_std_chain(upipe, sc, len, isread, xfer->flags,
        xfer->hcd_buffer->paddr, &data, &dataend);
    if (err)
        return (err);
    dataend->td.td_status |= htole32(UHCI_TD_IOC);

    DBG_X(DHCD_TRANSFER, ("uhci_device_bulk_transfer: data(1)\n"));
    DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_tds(data));

    /* Set up interrupt info. */
    ii->xfer = xfer;
    ii->stdstart = data;
    ii->stdend = dataend;

#ifdef DEBUG
    if (!ii->isdone)
    {
        DBG_X(DHCD_TRANSFER, ("uhci_device_bulk_transfer: not done, ii=%p\n",
	    ii));
    }
    ii->isdone = 0;
#endif

    sqh->elink = data;
    sqh->qh.qh_elink = htole32(data->physaddr | UHCI_PTR_TD);

    xfer->status = UWE_INPROGRESS;
    uhci_add_bulk(sc, sqh);
    uhci_add_intr_info(sc, ii);

    DBG_X(DHCD_TRANSFER, ("uhci_device_bulk_transfer: data(2)\n"));
    DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_tds(data));

    return UWE_INPROGRESS;
}

/* Abort a device bulk request. */
void uhci_device_bulk_abort(usbd_xfer_handle xfer, result_t status)
{
    DBG_I(DHCD_ABORT, ("uhci_device_bulk_abort:\n"));
    uhci_abort_xfer(xfer, status);
}

/*
 * Abort a device request.
 * It's impossible to guarantee that the requested transfer will not
 * have happened since the hardware runs concurrently.
 * If the transaction has already happened we rely on the ordinary
 * interrupt processing to process it.
 */
void uhci_abort_xfer(usbd_xfer_handle xfer, result_t status)
{
    uhci_intr_info_t *ii = &UXFER(xfer)->iinfo;
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;
    uhci_softc_t *sc = (uhci_softc_t *)upipe->pipe.device->bus;
    uhci_soft_td_t *std;

    DBG_I(DHCD_ABORT, ("uhci_abort_xfer: xfer=%p, status=%d\n", xfer, status));

    if (sc->sc_dying) 
    {
        /* If we're dying, just do the software part. */
        xfer->status = status;  /* make software ignore it */
        usb_transfer_complete(xfer);
        return;
    }

    if (xfer->device->bus->intr_context)
        j_panic("uhci_abort_xfer: not in process context");

    /*
     * Step 1: Make interrupt routine and hardware ignore xfer.
     */
    xfer->status = status;      /* make software ignore it */

    DBG_X(DHCD_ABORT, ("uhci_abort_xfer: stop ii=%p\n", ii));
    for (std = ii->stdstart; std != NULL; std = std->link.std)
        std->td.td_status &= htole32(~(UHCI_TD_ACTIVE | UHCI_TD_IOC));

    /*
     * Step 2: Wait until we know hardware has finished any possible
     * use of the xfer.  Also make sure the soft interrupt routine
     * has run.
     */
    jdelay_ms(2); /* Hardware finishes in 1ms */
    
    uhci_softintr(sc);

    /*
     * Step 3: Execute callback.
     */
    DBG_X(DHCD_ABORT, ("uhci_abort_xfer: callback\n"));
    
#ifdef DEBUG
    ii->isdone = 1;
#endif

    usb_transfer_complete(xfer);
}

/* Close a device bulk pipe. */
void uhci_device_bulk_close(usbd_pipe_handle pipe)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)pipe;
    usbd_device_handle dev = upipe->pipe.device;
    uhci_softc_t *sc = (uhci_softc_t *)dev->bus;

    uhci_free_sqh(sc, upipe->u.bulk.sqh);
}

result_t uhci_device_ctrl_start(usbd_xfer_handle xfer)
{
    uhci_softc_t *sc = (uhci_softc_t *)xfer->pipe->device->bus;
    result_t err;

    if (sc->sc_dying)
        return UWE_IO;

    KASSERT((xfer->rqflags & URQ_REQUEST), 
            ("uhci_device_ctrl_transfer: not a request"));

    err = uhci_device_request(xfer);
    if (err)
        return (err);

    return UWE_INPROGRESS;
}

result_t uhci_device_intr_start(usbd_xfer_handle xfer)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;
    usbd_device_handle dev = upipe->pipe.device;
    uhci_softc_t *sc = (uhci_softc_t *)dev->bus;
    uhci_intr_info_t *ii = &UXFER(xfer)->iinfo;
    uhci_soft_td_t *data, *dataend;
    uhci_soft_qh_t *sqh = NULL;
    result_t err;
    int_t isread, i;
    uint8_t endpt;

    if (sc->sc_dying)
        return UWE_IO;

    DBG_I(DHCD_TRANSFER, ("uhci_device_intr_transfer: xfer=%p len=%ld "
        "flags=%d\n", xfer, xfer->length, xfer->flags));

    KASSERT(!(xfer->rqflags & URQ_REQUEST),
        ("uhci_device_intr_transfer: a request"));

    endpt = upipe->pipe.endpoint->edesc->bEndpointAddress;
    isread = UE_GET_DIR(endpt) == UE_DIR_IN;
    upipe->u.intr.isread = isread;

    err = uhci_alloc_std_chain(upipe, sc, xfer->length, isread,
        xfer->flags, xfer->hcd_buffer->paddr, &data, &dataend);
    if (err)
        return (err);
    dataend->td.td_status |= htole32(UHCI_TD_IOC);

    DBG_V(DHCD_TRANSFER, ("uhci_device_intr_transfer: data(1)\n"));
    DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_tds(data));
    DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_qh(upipe->u.intr.qhs[0]));

    /* Set up interrupt info. */
    ii->xfer = xfer;
    ii->stdstart = data;
    ii->stdend = dataend;
    
#ifdef DEBUG
    if (!ii->isdone)
    {
        DBG_X(DHCD_TRANSFER, ("uhci_device_intr_transfer: not done, ii=%p\n",
            ii));
    }
    ii->isdone = 0;
#endif

    xfer->status = UWE_INPROGRESS;

    DBG_V(DHCD_TRANSFER, ("uhci_device_intr_transfer: qhs[0]=%p\n",
        upipe->u.intr.qhs[0]));
    for (i = 0; i < upipe->u.intr.npoll; i++) 
    {
        sqh = upipe->u.intr.qhs[i];
        sqh->elink = data;
        sqh->qh.qh_elink = htole32(data->physaddr | UHCI_PTR_TD);
    }
    uhci_add_intr_info(sc, ii);

    DBG_V(DHCD_TRANSFER, ("uhci_device_intr_transfer: data(2)\n"));
    DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_tds(data));
    DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_qh(upipe->u.intr.qhs[0]));

    return UWE_INPROGRESS;
}

/* Abort a device control request. */
void uhci_device_ctrl_abort(usbd_xfer_handle xfer, result_t status)
{
    DBG_I(DHCD_ABORT, ("uhci_device_ctrl_abort:\n"));
    uhci_abort_xfer(xfer, status);
}

/* Close a device control pipe. */
void uhci_device_ctrl_close(usbd_pipe_handle pipe)
{
    /* Free the memory allocated for control pipes during open */ 
    jdma_free(((struct uhci_pipe *)pipe)->u.ctl.reqdma); 
}

/* Abort a device interrupt request. */
void uhci_device_intr_abort(usbd_xfer_handle xfer, result_t status)
{
    DBG_I(DHCD_ABORT, ("uhci_device_intr_abort: xfer=%p\n", xfer));
    if (xfer->pipe->intrxfer == xfer) 
    {
        DBG_I(DHCD_ABORT, ("uhci_device_intr_abort: remove\n"));
        /* This cleanup is done by close_pipe (uhub->usbdi)
           xfer->pipe->intrxfer = NULL; */
    }
    uhci_abort_xfer(xfer, status);
}

/* Close a device interrupt pipe. */
void uhci_device_intr_close(usbd_pipe_handle pipe)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)pipe;
    uhci_softc_t *sc = (uhci_softc_t *)pipe->device->bus;
    int_t i, npoll;

    /* Unlink descriptors from controller data structures. */
    npoll = upipe->u.intr.npoll;
    for (i = 0; i < npoll; i++)
        uhci_remove_intr(sc, upipe->u.intr.qhs[i]);

    /*
     * We now have to wait for any activity on the physical
     * descriptors to stop.
     */
    jdelay_ms(2);

    for(i = 0; i < npoll; i++)
        uhci_free_sqh(sc, upipe->u.intr.qhs[i]);
    jfree(upipe->u.intr.qhs);

    /* XXX free other resources */
}

result_t uhci_device_request(usbd_xfer_handle xfer)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;
    usb_device_request_t *req = &xfer->request;
    usbd_device_handle dev = upipe->pipe.device;
    uhci_softc_t *sc = (uhci_softc_t *)dev->bus;
    uint8_t addr = dev->address;
    uint8_t endpt = upipe->pipe.endpoint->edesc->bEndpointAddress;
    uhci_intr_info_t *ii = &UXFER(xfer)->iinfo;
    uhci_soft_td_t *setup, *data, *stat, *next, *dataend;
    uint32_t ls, len;
    result_t err;
    int_t isread;

    DBG_I(DHCD_TRANSFER, ("uhci_device_control type=0x%02x, request=0x%02x, "
        "wValue=0x%04x, wIndex=0x%04x len=%d, addr=%d, endpt=%d\n",
        req->bmRequestType, req->bRequest, UGETW(req->wValue),
        UGETW(req->wIndex), UGETW(req->wLength),
        addr, endpt));

    ls = dev->speed == USB_SPEED_LOW ? UHCI_TD_LS : 0;
    isread = req->bmRequestType & UT_READ;
    len = UGETW(req->wLength);

    setup = upipe->u.ctl.setup;
    stat = upipe->u.ctl.stat;

    /* Set up data transaction */
    if (len != 0) 
    {
        upipe->nexttoggle = 1;
        err = uhci_alloc_std_chain(upipe, sc, len, isread, xfer->flags,
            xfer->hcd_buffer->paddr, &data, &dataend);
        if (err)
            return (err);
        next = data;
        dataend->link.std = stat;
        dataend->td.td_link = 
            htole32(stat->physaddr | UHCI_PTR_VF | UHCI_PTR_TD);
    } 
    else
        next = stat;
    upipe->u.ctl.length = len;

    j_memcpy(KERNADDR(&upipe->u.ctl.reqdma, 0), req, 
        sizeof(usb_device_request_t));

    setup->link.std = next;
    setup->td.td_link = htole32(next->physaddr | UHCI_PTR_VF | UHCI_PTR_TD);
    setup->td.td_status = htole32(UHCI_TD_SET_ERRCNT(3) | ls |
        UHCI_TD_ACTIVE);
    setup->td.td_token = htole32(UHCI_TD_SETUP(sizeof(usb_device_request_t),
        endpt, addr));
    setup->td.td_buffer = htole32(DMAADDR(&upipe->u.ctl.reqdma, 0));

    stat->link.std = NULL;
    stat->td.td_link = htole32(UHCI_PTR_T);
    stat->td.td_status = htole32(UHCI_TD_SET_ERRCNT(3) | ls |
        UHCI_TD_ACTIVE | UHCI_TD_IOC);
    stat->td.td_token =
        htole32(isread ? UHCI_TD_OUT(0, endpt, addr, 1) :
            UHCI_TD_IN (0, endpt, addr, 1));
    stat->td.td_buffer = htole32(0);

    DBG_V(DHCD_TRANSFER, ("uhci_device_request: before transfer\n"));
    DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_tds(setup));

    /* Set up interrupt info. */
    ii->xfer = xfer;
    ii->stdstart = setup;
    ii->stdend = stat;
    
#ifdef DEBUG
    if (!ii->isdone)
        DBG_X(DHCD_TRANSFER, ("uhci_device_request: not done, ii=%p\n", ii));
    ii->isdone = 0;
#endif

    xfer->status = UWE_INPROGRESS;

    uhci_set_qh_and_start_ctrl_xfer(sc, upipe, setup, dev->speed);

    uhci_add_intr_info(sc, ii);

    DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, 
    {
        uhci_soft_td_t *std;
        uhci_soft_qh_t *xqh;
        uhci_soft_qh_t *sxqh;
        uhci_soft_qh_t *sqh = upipe->u.ctl.sqh;
        int_t maxqh = 0;
        uhci_physaddr_t link;
        DBG_E(DHCD_TRANSFER, ("uhci_enter_ctl_q: follow from [0]\n"));
        for (std = sc->sc_vframes[0].htd, link = 0;
            (link & UHCI_PTR_QH) == 0;
            std = std->link.std) 
        {
            link = le32toh(std->td.td_link);
            uhci_dump_td(std);
        }
        sxqh = (uhci_soft_qh_t *)std;
        uhci_dump_qh(sxqh);
        for (xqh = sxqh;
            xqh != NULL;
            xqh = (maxqh++ == 5 || xqh->hlink == sxqh ||
            xqh->hlink == xqh ? NULL : xqh->hlink)) 
        {
            uhci_dump_qh(xqh);
        }
        DBG_E(DHCD_TRANSFER, ("Enqueued QH:\n"));
        uhci_dump_qh(sqh);
        uhci_dump_tds(sqh->elink);
    });

    return UWE_OK;
}

result_t uhci_device_isoc_transfer(usbd_xfer_handle xfer)
{
    DBG_I(DHCD_TRANSFER, ("uhci_device_isoc_transfer: xfer=%p\n", xfer));

    /* insert into schedule, */
    uhci_device_isoc_enter(xfer);

    return UWE_OK;
}

void uhci_device_isoc_enter(usbd_xfer_handle xfer)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;
    usbd_device_handle dev = upipe->pipe.device;
    uhci_softc_t *sc = (uhci_softc_t *)dev->bus;
    struct iso *iso = &upipe->u.iso;
    uhci_soft_td_t *std;
    uint32_t buf, len, status, nframes, i;
    int_t next;

    DBG_I(DHCD_TRANSFER, ("uhci_device_isoc_enter: used=%d next=%d xfer=%p "
        "nframes=%ld\n",
        iso->inuse, iso->next, xfer, xfer->nframes));

    if (sc->sc_dying)
        return;

    if (xfer->status == UWE_INPROGRESS) 
    {
        /* This request has already been entered into the frame list */
        jprintf("uhci_device_isoc_enter: xfer=%p in frame list\n", xfer);
        /* XXX */
    }

#ifdef DEBUG
    if (iso->inuse >= UHCI_VFRAMELIST_COUNT)
        jprintf("uhci_device_isoc_enter: overflow!\n");
#endif

    next = iso->next;
    if (next == -1) 
    {
        /* Not in use yet, schedule it a few frames ahead. */
        next = (UREAD2(sc, UHCI_FRNUM) + 3) % UHCI_VFRAMELIST_COUNT;
        DBG_V(DHCD_TRANSFER, ("uhci_device_isoc_enter: start next=%d\n", next));
    }

    xfer->status = UWE_INPROGRESS;
    UXFER(xfer)->curframe = next;

    buf = xfer->hcd_buffer->paddr;
    status = UHCI_TD_ZERO_ACTLEN(UHCI_TD_SET_ERRCNT(0) |
        UHCI_TD_ACTIVE |
        UHCI_TD_IOS);
    nframes = xfer->nframes;
    for (i = 0; i < nframes; i++) 
    {
        std = iso->stds[next];
        if (++next >= UHCI_VFRAMELIST_COUNT)
            next = 0;
        len = xfer->frlengths[i];
        std->td.td_buffer = htole32(buf);
        if (i == nframes - 1)
            status |= UHCI_TD_IOC;
        std->td.td_status = htole32(status);
        std->td.td_token &= htole32(~UHCI_TD_MAXLEN_MASK);
        std->td.td_token |= htole32(UHCI_TD_SET_MAXLEN(len));
        
        DBG_X(DHCD_TRANSFER, ("uhci_device_isoc_enter: TD %ld\n", i));
        DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_td(std));
        
        buf += len;
    }
    iso->next = next;
    iso->inuse += xfer->nframes;
}

result_t uhci_device_isoc_start(usbd_xfer_handle xfer)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;
    uhci_softc_t *sc = (uhci_softc_t *)upipe->pipe.device->bus;
    uhci_intr_info_t *ii = &UXFER(xfer)->iinfo;
    uhci_soft_td_t *end;
    int_t i;

    DBG_I(DHCD_TRANSFER, ("uhci_device_isoc_start: xfer=%p\n", xfer));

    if (sc->sc_dying)
        return UWE_IO;

#ifdef DEBUG
    if (xfer->status != UWE_INPROGRESS)
        jprintf("uhci_device_isoc_start: not in progress %p\n", xfer);
#endif

    /* Find the last TD */
    i = UXFER(xfer)->curframe + xfer->nframes;
    if (i >= UHCI_VFRAMELIST_COUNT)
        i -= UHCI_VFRAMELIST_COUNT;
    end = upipe->u.iso.stds[i];

#ifdef DEBUG
    if (end == NULL) 
    {
        jprintf("uhci_device_isoc_start: end == NULL\n");
        return UWE_INVAL;
    }
#endif

    /* Set up interrupt info. */
    ii->xfer = xfer;
    ii->stdstart = end;
    ii->stdend = end;
    
#ifdef DEBUG
    if (!ii->isdone)
        DBG_X(DHCD_TRANSFER, ("uhci_device_isoc_start: not done, ii=%p\n", ii));
    ii->isdone = 0;
#endif

    uhci_add_intr_info(sc, ii);

    return UWE_INPROGRESS;
}

void uhci_device_isoc_abort(usbd_xfer_handle xfer, result_t status)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;
    uhci_soft_td_t **stds = upipe->u.iso.stds;
    uhci_soft_td_t *std;
    int_t n;
    uint32_t maxlen, len, nframes, i;

    /* Transfer is already done. */
    if (xfer->status != UWE_NOTSTARTED &&
        xfer->status != UWE_INPROGRESS) 
    {
        return;
    }

    /* Give xfer the requested abort code. */
    xfer->status = status;

    /* make hardware ignore it, */
    nframes = xfer->nframes;
    n = UXFER(xfer)->curframe;
    maxlen = 0;
    for (i = 0; i < nframes; i++) 
    {
        std = stds[n];
        std->td.td_status &= htole32(~(UHCI_TD_ACTIVE | UHCI_TD_IOC));
        len = UHCI_TD_GET_MAXLEN(le32toh(std->td.td_token));
        if (len > maxlen)
            maxlen = len;
        if (++n >= UHCI_VFRAMELIST_COUNT)
            n = 0;
    }

    /* and wait until we are sure the hardware has finished. */
    jdelay_us(maxlen);

#ifdef DEBUG
    UXFER(xfer)->iinfo.isdone = 1;
#endif

    /* Run callback and remove from interrupt list. */
    usb_transfer_complete(xfer);
}

void uhci_device_isoc_close(usbd_pipe_handle pipe)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)pipe;
    usbd_device_handle dev = upipe->pipe.device;
    uhci_softc_t *sc = (uhci_softc_t *)dev->bus;
    uhci_soft_td_t *std, *vstd;
    struct iso *iso;
    int_t i;

    /*
     * Make sure all TDs are marked as inactive.
     * Wait for completion.
     * Unschedule.
     * Deallocate.
     */
    iso = &upipe->u.iso;

    for (i = 0; i < UHCI_VFRAMELIST_COUNT; i++)
        iso->stds[i]->td.td_status &= htole32(~UHCI_TD_ACTIVE);
    jdelay_ms(2); /* wait for completion */

    for (i = 0; i < UHCI_VFRAMELIST_COUNT; i++) 
    {
        std = iso->stds[i];
        for (vstd = sc->sc_vframes[i].htd;
            vstd != NULL && vstd->link.std != std;
            vstd = vstd->link.std)
            ;
        if (vstd == NULL) 
        {
            /*panic*/
            jprintf("uhci_device_isoc_close: %p not found\n", std);
            return;
        }
        vstd->link = std->link;
        vstd->td.td_link = std->td.td_link;
        uhci_free_std(sc, std);
    }

    jfree(iso->stds);
}

result_t uhci_setup_isoc(usbd_pipe_handle pipe)
{
    struct uhci_pipe *upipe = (struct uhci_pipe *)pipe;
    usbd_device_handle dev = upipe->pipe.device;
    uhci_softc_t *sc = (uhci_softc_t *)dev->bus;
    uint8_t addr = upipe->pipe.device->address;
    uint8_t endpt = upipe->pipe.endpoint->edesc->bEndpointAddress;
    int_t rd = UE_GET_DIR(endpt) == UE_DIR_IN;
    uhci_soft_td_t *std, *vstd;
    uint32_t token;
    struct iso *iso;
    int_t i;

    iso = &upipe->u.iso;
    iso->stds = jmalloc(UHCI_VFRAMELIST_COUNT * sizeof(uhci_soft_td_t *), 0);

    token = rd ? UHCI_TD_IN (0, endpt, addr, 0) :UHCI_TD_OUT(0, endpt, addr, 0);

    /* Allocate the TDs and mark as inactive; */
    for (i = 0; i < UHCI_VFRAMELIST_COUNT; i++)
    {
        std = uhci_alloc_std(sc);
        if (std == 0)
            goto bad;
        std->td.td_status = htole32(UHCI_TD_IOS); /* iso, inactive */
        std->td.td_token = htole32(token);
        iso->stds[i] = std;
    }

    /* Insert TDs into schedule. */
    for (i = 0; i < UHCI_VFRAMELIST_COUNT; i++) 
    {
        std = iso->stds[i];
        vstd = sc->sc_vframes[i].htd;
        std->link = vstd->link;
        std->td.td_link = vstd->td.td_link;
        vstd->link.std = std;
        vstd->td.td_link = htole32(std->physaddr | UHCI_PTR_TD);
    }

    iso->next = -1;
    iso->inuse = 0;

    return UWE_OK;

bad:
    while (--i >= 0)
        uhci_free_std(sc, iso->stds[i]);
    jfree(iso->stds);
    return UWE_NOMEM;
}

void uhci_device_isoc_done(usbd_xfer_handle xfer)
{
    uhci_intr_info_t *ii = &UXFER(xfer)->iinfo;

    DBG_I(DHCD_TRANSFER, ("uhci_isoc_done: length=%ld\n", xfer->actlen));

    if (ii->xfer != xfer)
        /* Not on interrupt list, ignore it. */
        return;

    if (!uhci_active_intr_info(ii))
        return;

#ifdef DEBUG
    if (ii->stdend == NULL) 
    {
        jprintf("uhci_device_isoc_done: xfer=%p stdend==NULL\n", xfer);
        uhci_dump_ii(ii);
        return;
    }
#endif

    /* Turn off the interrupt since it is active even if the TD is not. */
    ii->stdend->td.td_status &= htole32(~UHCI_TD_IOC);

    uhci_del_intr_info(ii);     /* remove from active list */

#ifdef DEBUG
    if (ii->stdend == NULL) 
    {
        jprintf("uhci_device_isoc_done: xfer=%p stdend==NULL\n", xfer);
        uhci_dump_ii(ii);
        return;
    }
#endif
}

void uhci_device_intr_done(usbd_xfer_handle xfer)
{
    uhci_intr_info_t *ii = &UXFER(xfer)->iinfo;
    uhci_softc_t *sc = ii->sc;
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;
    uhci_soft_qh_t *sqh;
    int_t i, npoll;

    DBG_I(DHCD_TRANSFER, ("uhci_device_intr_done: length=%ld\n", xfer->actlen));

    npoll = upipe->u.intr.npoll;
    for(i = 0; i < npoll; i++) 
    {
        sqh = upipe->u.intr.qhs[i];
        sqh->elink = NULL;
        sqh->qh.qh_elink = htole32(UHCI_PTR_T);
    }
    uhci_free_std_chain(sc, ii->stdstart, NULL);

    /* XXX Wasteful. */
    if (xfer->pipe->repeat) 
    {
        uhci_soft_td_t *data, *dataend;

        DBG_I(DHCD_TRANSFER, ("uhci_device_intr_done: requeing\n"));

        /* This alloc cannot fail since we freed the chain above. */
        uhci_alloc_std_chain(upipe, sc, xfer->length,
            upipe->u.intr.isread, xfer->flags,
            xfer->hcd_buffer->paddr, &data, &dataend);
        dataend->td.td_status |= htole32(UHCI_TD_IOC);

        DBG_V(DHCD_TRANSFER, ("uhci_device_intr_done: data(1)\n"));
        DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, uhci_dump_tds(data));
        DBG_RUN(DHCD_TRANSFER, DL_EX_VERBOSE, 
            uhci_dump_qh(upipe->u.intr.qhs[0]));

        ii->stdstart = data;
        ii->stdend = dataend;
        
#ifdef DEBUG
        if (!ii->isdone)
            DBG_X(DHCD_TRANSFER, ("uhci_device_intr_done: not done, ii=%p\n",
		ii));
 
        ii->isdone = 0;
#endif

        for (i = 0; i < npoll; i++) 
        {
            sqh = upipe->u.intr.qhs[i];
            sqh->elink = data;
            sqh->qh.qh_elink = htole32(data->physaddr | UHCI_PTR_TD);
        }
        xfer->status = UWE_INPROGRESS;
        /* The ii is already on the examined list, just leave it. */
    }
    else 
    {
        DBG_V(DHCD_TRANSFER, ("uhci_device_intr_done: removing\n"));
        if (uhci_active_intr_info(ii))
            uhci_del_intr_info(ii);
    }
}

/* Deallocate request data structures */
void uhci_device_ctrl_done(usbd_xfer_handle xfer)
{
    uhci_intr_info_t *ii = &UXFER(xfer)->iinfo;
    uhci_softc_t *sc = ii->sc;
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;

    KASSERT(xfer->rqflags & URQ_REQUEST,
        ("uhci_device_ctrl_done: not a request"));

    if (!uhci_active_intr_info(ii))
        return;

    uhci_del_intr_info(ii);     /* remove from active list */

    if (upipe->pipe.device->speed == USB_SPEED_LOW)
        uhci_remove_ls_ctrl(sc, upipe->u.ctl.sqh);
    else
        uhci_remove_hs_ctrl(sc, upipe->u.ctl.sqh);

    if (upipe->u.ctl.length != 0)
        uhci_free_std_chain(sc, ii->stdstart->link.std, ii->stdend);

    DBG_V(DHCD_TRANSFER, ("uhci_device_ctrl_done: length=%ld\n", xfer->actlen));
}

/* Deallocate request data structures */
void uhci_device_bulk_done(usbd_xfer_handle xfer)
{
    uhci_intr_info_t *ii = &UXFER(xfer)->iinfo;
    uhci_softc_t *sc = ii->sc;
    struct uhci_pipe *upipe = (struct uhci_pipe *)xfer->pipe;

    DBG_I(DHCD_TRANSFER, ("uhci_device_bulk_done: xfer=%p ii=%p sc=%p "
        "upipe=%p\n", xfer, ii, sc, upipe));

    if (!uhci_active_intr_info(ii))
        return;

    uhci_del_intr_info(ii);     /* remove from active list */

    uhci_remove_bulk(sc, upipe->u.bulk.sqh);

    uhci_free_std_chain(sc, ii->stdstart, NULL);

    DBG_V(DHCD_TRANSFER, ("uhci_device_bulk_done: length=%ld\n", xfer->actlen));
}

/* Add interrupt QH, called with vflock. */
void uhci_add_intr(uhci_softc_t *sc, uhci_soft_qh_t *sqh)
{
    struct uhci_vframe *vf = &sc->sc_vframes[sqh->pos];
    uhci_soft_qh_t *eqh;

    DBG_X(DHCD_TRANSFER, ("uhci_add_intr: n=%d sqh=%p\n", sqh->pos, sqh));

    eqh = vf->eqh;
    sqh->hlink       = eqh->hlink;
    sqh->qh.qh_hlink = eqh->qh.qh_hlink;
    eqh->hlink       = sqh;
    eqh->qh.qh_hlink = htole32(sqh->physaddr | UHCI_PTR_QH);
    vf->eqh = sqh;
    vf->bandwidth++;
}

/* Remove interrupt QH. */
void uhci_remove_intr(uhci_softc_t *sc, uhci_soft_qh_t *sqh)
{
    struct uhci_vframe *vf = &sc->sc_vframes[sqh->pos];
    uhci_soft_qh_t *pqh;

    DBG_X(DHCD_TRANSFER, ("uhci_remove_intr: n=%d sqh=%p\n", sqh->pos, sqh));

    /* See comment in uhci_remove_ctrl() */
    if (!(sqh->qh.qh_elink & htole32(UHCI_PTR_T))) 
    {
        sqh->qh.qh_elink = htole32(UHCI_PTR_T);
        jdelay_us(UHCI_QH_REMOVE_DELAY);
    }

    pqh = uhci_find_prev_qh(vf->hqh, sqh);
    pqh->hlink       = sqh->hlink;
    pqh->qh.qh_hlink = sqh->qh.qh_hlink;
    jdelay_us(UHCI_QH_REMOVE_DELAY);
    if (vf->eqh == sqh)
        vf->eqh = pqh;
    vf->bandwidth--;
}

result_t uhci_device_setintr(uhci_softc_t *sc, struct uhci_pipe *upipe, 
    int_t ival)
{
    uhci_soft_qh_t *sqh;
    int_t i, npoll;
    int_t bestbw, bw, bestoffs, offs;

    DBG_I(DHCD_TRANSFER, ("uhci_device_setintr: pipe=%p\n", upipe));
    if (ival == 0) 
    {
        jprintf("uhci_setintr: 0 interval\n");
        return UWE_INVAL;
    }

    if (ival > UHCI_VFRAMELIST_COUNT)
        ival = UHCI_VFRAMELIST_COUNT;
    npoll = (UHCI_VFRAMELIST_COUNT + ival - 1) / ival;
    DBG_I(DHCD_TRANSFER, ("uhci_device_setintr: ival=%d npoll=%d\n", 
        ival, npoll));

    upipe->u.intr.npoll = npoll;
    upipe->u.intr.qhs = jmalloc(npoll * sizeof(uhci_soft_qh_t *), 0);

    /*
     * Figure out which offset in the schedule that has most
     * bandwidth left over.
     */
#define MOD(i) ((i) & (UHCI_VFRAMELIST_COUNT-1))
    for (bestoffs = offs = 0, bestbw = ~0; offs < ival; offs++) 
    {
        for (bw = i = 0; i < npoll; i++)
            bw += sc->sc_vframes[MOD(i * ival + offs)].bandwidth;
        if (bw < bestbw) 
        {
            bestbw = bw;
            bestoffs = offs;
        }
    }
    DBG_V(DHCD_TRANSFER, ("uhci_device_setintr: bw=%d offs=%d\n", 
        bestbw, bestoffs));

    for(i = 0; i < npoll; i++) 
    {
        upipe->u.intr.qhs[i] = sqh = uhci_alloc_sqh(sc);
        sqh->elink = NULL;
        sqh->qh.qh_elink = htole32(UHCI_PTR_T);
        sqh->pos = MOD(i * ival + bestoffs);
    }
#undef MOD

    /* Enter QHs into the controller data structures. */
    for(i = 0; i < npoll; i++)
        uhci_add_intr(sc, upipe->u.intr.qhs[i]);

    DBG_X(DHCD_TRANSFER, ("uhci_device_setintr: returns %p\n", upipe));
    return UWE_OK;
}

/* Open a new pipe. */
result_t uhci_open(usbd_pipe_handle pipe)
{
    uhci_softc_t *sc = (uhci_softc_t *)pipe->device->bus;
    struct uhci_pipe *upipe = (struct uhci_pipe *)pipe;
    usb_endpoint_descriptor_t *ed = pipe->endpoint->edesc;
    result_t rc;
    int_t ival;

    DBG_I(DHCD_TRANSFER, ("uhci_open: pipe=%p, addr=%d, endpt=%d (%d)\n",
        pipe, pipe->device->address, ed->bEndpointAddress, sc->sc_addr));

    upipe->aborting = 0;
    upipe->nexttoggle = 0;

    switch (ed->bmAttributes & UE_XFERTYPE) 
    {
    case UE_CONTROL:
        pipe->methods = &uhci_device_ctrl_methods;
        upipe->u.ctl.sqh = uhci_alloc_sqh(sc);
        if (upipe->u.ctl.sqh == NULL)
            goto bad;
        upipe->u.ctl.setup = uhci_alloc_std(sc);
        if (upipe->u.ctl.setup == NULL) 
        {
            uhci_free_sqh(sc, upipe->u.ctl.sqh);
            goto bad;
        }
        upipe->u.ctl.stat = uhci_alloc_std(sc);
        if (upipe->u.ctl.stat == NULL) 
        {
            uhci_free_sqh(sc, upipe->u.ctl.sqh);
            uhci_free_std(sc, upipe->u.ctl.setup);
            goto bad;
        }
        rc = jdma_alloc(sizeof(usb_device_request_t),0, 0, 0, 0,
            &upipe->u.ctl.reqdma);
        if (rc) 
        {
            uhci_free_sqh(sc, upipe->u.ctl.sqh);
            uhci_free_std(sc, upipe->u.ctl.setup);
            uhci_free_std(sc, upipe->u.ctl.stat);
            goto bad;
        }
        break;
    case UE_INTERRUPT:
        pipe->methods = &uhci_device_intr_methods;
        ival = pipe->interval;
        if (ival == USBD_DEFAULT_INTERVAL)
            ival = ed->bInterval;
        return (uhci_device_setintr(sc, upipe, ival));
    case UE_ISOCHRONOUS:
        pipe->methods = &uhci_device_isoc_methods;
        return (uhci_setup_isoc(pipe));
    case UE_BULK:
        pipe->methods = &uhci_device_bulk_methods;
        upipe->u.bulk.sqh = uhci_alloc_sqh(sc);
        if (upipe->u.bulk.sqh == NULL)
            goto bad;
        break;
    }
    return UWE_OK;

bad:
    return UWE_NOMEM;
}

static result_t uhci_portreset(uhci_softc_t *sc, int_t index)
{
    int_t lim;
    uint16_t port, x;

    if (index == 1)
        port = UHCI_PORTSC1;
    else if (index == 2)
        port = UHCI_PORTSC2;
    else
        return UWE_IO;

    x = URWMASK(UREAD2(sc, port));
    UWRITE2(sc, port, x | UHCI_PORTSC_PR);

    jdelay_ms(USB_PORT_ROOT_RESET_DELAY);

    DBG_I(DHCD_HUB, ("uhci port %d reset, status0 = 0x%04x\n",
        index, UREAD2(sc, port)));

    x = URWMASK(UREAD2(sc, port));
    UWRITE2(sc, port, x & ~UHCI_PORTSC_PR);

    jdelay_us(100);

    DBG_I(DHCD_HUB,("uhci port %d reset, status1 = 0x%04x\n",
        index, UREAD2(sc, port)));

    x = URWMASK(UREAD2(sc, port));
    UWRITE2(sc, port, x  | UHCI_PORTSC_PE);

    for (lim = 10; --lim > 0;) 
    {
        jdelay_ms(USB_PORT_RESET_DELAY);

        x = UREAD2(sc, port);

        DBG_V(DHCD_HUB, ("uhci port %d iteration %u, status = 0x%04x\n",
            index, lim, x));

        if (!(x & UHCI_PORTSC_CCS)) 
        {
            /*
             * No device is connected (or was disconnected
             * during reset).  Consider the port reset.
             * The delay must be long enough to ensure on
             * the initial iteration that the device
             * connection will have been registered.  50ms
             * appears to be sufficient, but 20ms is not.
             */
            DBG_I(DHCD_HUB, ("uhci port %d loop %u, device detached\n",
                index, lim));
            break;
        }

        if (x & (UHCI_PORTSC_POEDC | UHCI_PORTSC_CSC)) 
        {
            /*
             * Port enabled changed and/or connection
             * status changed were set.  Reset either or
             * both raised flags (by writing a 1 to that
             * bit), and wait again for state to settle.
             */
            UWRITE2(sc, port, URWMASK(x) |
                (x & (UHCI_PORTSC_POEDC | UHCI_PORTSC_CSC)));
            continue;
        }

        if (x & UHCI_PORTSC_PE)
        {
            /* Port is enabled */
            break;
        }
        UWRITE2(sc, port, URWMASK(x) | UHCI_PORTSC_PE);
    }

    DBG_I(DHCD_HUB, ("uhci port %d reset, status2 = 0x%04x\n",
        index, UREAD2(sc, port)));

    if (lim <= 0) 
    {
        DBG_E(DHCD_HUB, ("uhci port %d reset timed out\n", index));
        return UWE_TIMEDOUT;
    }

    sc->sc_isreset = 1;
    return UWE_OK;
}

result_t uhci_do_port_change(void *context, uint8_t index, int_t value,
    bool_t set)
{
    uhci_softc_t *sc = (uhci_softc_t *)context;
    uint16_t port;
    result_t err = UWE_OK;
    uint16_t x;

    if (index == 1)
        port = UHCI_PORTSC1;
    else if (index == 2)
        port = UHCI_PORTSC2;
    else 
        return UWE_IO;

    if (set)
    {
        switch(value) 
        {
        case UHF_PORT_ENABLE:
            x = URWMASK(UREAD2(sc, port));
            UWRITE2(sc, port, x | UHCI_PORTSC_PE);
            break;
        case UHF_PORT_SUSPEND:
            x = URWMASK(UREAD2(sc, port));
            UWRITE2(sc, port, x | UHCI_PORTSC_SUSP);
            break;
        case UHF_PORT_RESET:
            err = uhci_portreset(sc, index);
            break;
        }
    }
    else
    {
        switch(value) 
        {
        case UHF_PORT_ENABLE:
            x = URWMASK(UREAD2(sc, port));
            UWRITE2(sc, port, x & ~UHCI_PORTSC_PE);
            break;
        case UHF_PORT_SUSPEND:
            x = URWMASK(UREAD2(sc, port));
            UWRITE2(sc, port, x & ~UHCI_PORTSC_SUSP);
            break;
        case UHF_PORT_RESET:
            x = URWMASK(UREAD2(sc, port));
            UWRITE2(sc, port, x & ~UHCI_PORTSC_PR);
            break;
        case UHF_PORT_POWER:
            /* Pretend we turned on power */
            break;
        case UHF_PORT_TEST:
            DBG_V(DHCD_HUB, ("UHCI: Clear port test %d\n", index));
            break;
        case UHF_PORT_INDICATOR:
            DBG_V(DHCD_HUB, ("UHCI: Clear port indicator %d\n", index));
            break;
        case UHF_C_PORT_CONNECTION:
            x = URWMASK(UREAD2(sc, port));
            UWRITE2(sc, port, x | UHCI_PORTSC_CSC);
            break;
        case UHF_C_PORT_ENABLE:
            x = URWMASK(UREAD2(sc, port));
            UWRITE2(sc, port, x | UHCI_PORTSC_POEDC);
            break;
        case UHF_C_PORT_SUSPEND:
            err = UWE_IO;
            break;
        case UHF_C_PORT_OVER_CURRENT:
            x = URWMASK(UREAD2(sc, port));
            UWRITE2(sc, port, x | UHCI_PORTSC_OCIC);
            break;
        case UHF_C_PORT_RESET:
            sc->sc_isreset = 0;
            break;
        default:
            err = UWE_IO;
        }
    }

    return err;
}

static uint16_t uhci_get_port_status(void *context, uint8_t index)
{
    uhci_softc_t *sc = (uhci_softc_t *)context;
    uint16_t status = 0;
    uint16_t port, x;

    if (index == 1)
        port = UHCI_PORTSC1;
    else if (index == 2)
        port = UHCI_PORTSC2;
    else
        return 0;

    x = UREAD2(sc, port);
#ifdef CONFIG_UHCI_VIA
    /* In VIA controlers OverCurrent bit polarity is reversed:    */
    /* 0-OverCurrent, 1-No OverCurrent. So we reverse the OCI bit */
    x ^= UHCI_PORTSC_OCI;
#endif

    if (x & UHCI_PORTSC_CCS)    status |= UPS_CURRENT_CONNECT_STATUS;
    if (x & UHCI_PORTSC_PE)     status |= UPS_PORT_ENABLED;
    if (x & UHCI_PORTSC_SUSP)   status |= UPS_SUSPEND;
    if (x & UHCI_PORTSC_OCI)    status |= UPS_OVERCURRENT_INDICATOR;
    if (x & UHCI_PORTSC_LSDA)   status |= UPS_LOW_SPEED;
    status |= UPS_PORT_POWER;

    DBG_V(DHCD_HUB, ("UHCI: Port %d status 0x%x\n", index, status));
    return status;
}

static uint16_t uhci_get_port_change(void *context, uint8_t index)
{
    uhci_softc_t *sc = (uhci_softc_t *)context;
    uint16_t change = 0;
    uint16_t port, x;

    if (index == 1)
        port = UHCI_PORTSC1;
    else if (index == 2)
        port = UHCI_PORTSC2;
    else
        return 0;

    x = UREAD2(sc, port);

    if (x & UHCI_PORTSC_CSC)    change |= UPS_C_CONNECT_STATUS;
    if (x & UHCI_PORTSC_POEDC)  change |= UPS_C_PORT_ENABLED;
    if (x & UHCI_PORTSC_OCIC)   change |= UPS_C_OVERCURRENT_INDICATOR;
    if (sc->sc_isreset)         change |= UPS_C_PORT_RESET;

    DBG_V(DHCD_HUB, ("UHCI: Port %d change 0x%x\n", index, change));
    return change;
}

static void uhci_port_interrupt_set(void *context, bool_t enable)
{
    /* UHCI has a periodic task responsible for port change detection */
}
