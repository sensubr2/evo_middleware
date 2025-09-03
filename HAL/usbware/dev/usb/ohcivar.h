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

#ifndef __OHCI_VAR_H__
#define __OHCI_VAR_H__

#ifdef CONFIG_JTRANSCEIVER
#include <transceiver_host.h>
#endif

typedef struct ohci_soft_ed {
    ohci_ed_t ed;
    struct ohci_soft_ed *next;
    ohci_physaddr_t physaddr;
} ohci_soft_ed_t;
#define OHCI_SED_SIZE ((sizeof (struct ohci_soft_ed) + OHCI_ED_ALIGN - 1) / OHCI_ED_ALIGN * OHCI_ED_ALIGN)
#define OHCI_SED_CHUNK 128


typedef struct ohci_soft_td {
    ohci_td_t td;
    struct ohci_soft_td *nexttd; /* mirrors nexttd in TD */
    struct ohci_soft_td *dnext; /* next in done list */
    ohci_physaddr_t physaddr;
    LIST_ENTRY(ohci_soft_td) hnext;
    usbd_xfer_handle xfer;
    uint16_t len;
    uint16_t flags;
#define OHCI_CALL_DONE	0x0001
#define OHCI_ADD_LEN	0x0002
#define OHCI_NEED_FREE	0x0004
#define OHCI_DONE_TD	0x0008
#define OHCI_FREE	0x0010
} ohci_soft_td_t;
#define OHCI_STD_SIZE \
    ((sizeof (struct ohci_soft_td) + OHCI_TD_ALIGN - 1) / \
    OHCI_TD_ALIGN * OHCI_TD_ALIGN)
#define OHCI_STD_CHUNK 128


typedef struct ohci_soft_itd {
    ohci_itd_t itd;
    struct ohci_soft_itd *nextitd; /* mirrors nexttd in ITD */
    struct ohci_soft_itd *dnext; /* next in done list */
    ohci_physaddr_t physaddr;
    LIST_ENTRY(ohci_soft_itd) hnext;
    usbd_xfer_handle xfer;
    uint16_t flags;
#ifdef DIAGNOSTIC
    char isdone;
#endif
} ohci_soft_itd_t;
#define OHCI_SITD_SIZE ((sizeof (struct ohci_soft_itd) + OHCI_ITD_ALIGN - 1) / OHCI_ITD_ALIGN * OHCI_ITD_ALIGN)
#define OHCI_SITD_CHUNK 64


#define OHCI_NO_EDS (2*OHCI_NO_INTRS-1)

#define OHCI_HASH_SIZE 128

#define OHCI_SCFLG_DONEINIT	0x0001	/* ohci_init() done. */

typedef struct ohci_dma_allocs {
    LIST_ENTRY(ohci_dma_allocs) list;
    jdma_handle	dma;
} ohci_dma_allocs_t;

typedef struct ohci_softc {
    struct usbd_bus sc_bus;		/* base device */
#define OHCI_DYING 		0x01
#define OHCI_DONEINIT		0x02
#define OHCI_SUSPENDED		0x04
#define OHCI_ENB_INTR_ONLY	0x08
#define OHCI_RESUME		0x10
    int_t sc_flags;

    jbus_resource_h io_res;
    jbus_resource_h irq_res;
    void *interrupt_h;

#ifdef CONFIG_JTRANSCEIVER
    trcv_ctx_h trcv;
#endif

    jdma_handle sc_hccadma;
    struct ohci_hcca *sc_hcca;
    ohci_soft_ed_t *sc_eds[OHCI_NO_EDS];
    uint_t sc_bws[OHCI_NO_INTRS];

    uint32_t sc_eintrs;		/* enabled interrupts */

    ohci_soft_ed_t *sc_isoc_head;
    ohci_soft_ed_t *sc_ctrl_head;
    ohci_soft_ed_t *sc_bulk_head;

    LIST_HEAD(ohci_sc_hash_tds, ohci_soft_td)  sc_hash_tds[OHCI_HASH_SIZE];
    LIST_HEAD(ohci_sc_hash_itds, ohci_soft_itd) sc_hash_itds[OHCI_HASH_SIZE];

    LIST_HEAD(ohci_sc_dma_allocs, ohci_dma_allocs) sc_dma_allocs;

    uint8_t sc_noport;
    uint8_t sc_addr;		/* device address */
    uint8_t sc_conf;		/* device configuration */

    ohci_soft_ed_t *sc_freeeds;
    ohci_soft_td_t *sc_freetds;
    ohci_soft_itd_t *sc_freeitds;

    usbd_xfer_handle sc_intrxfer;

    ohci_soft_itd_t *sc_sidone;
    ohci_soft_td_t  *sc_sdone;

    char sc_vendor[16];
    int_t sc_id_vendor;

    uint32_t sc_intre;		/* Preserved during suspend/standby */

    uint_t sc_overrun_cnt;
    uint_t sc_overrun_cnt_ignore;

    jtask_h sc_tmo_rhsc;

    jdevice_t sc_child;
    char sc_dying;
    bool_t sc_suspended;

#if (defined(CONFIG_OMAPV1030) || defined(CONFIG_OMAPV2420) || \
    defined(CONFIG_OMAPV331))
    jbus_resource_h otg_res;
#endif
} ohci_softc_t;

struct ohci_xfer {
    struct usbd_xfer xfer;
};

result_t  	ohci_init(ohci_softc_t *sc);
int_t		ohci_intr(void *v);
void		ohci_softintr(void *v);
void		ohci_freemem(ohci_softc_t *sc);
int_t		ohci_uninit(struct ohci_softc *sc, int_t flags);
result_t        ohci_ioctl(jdevice_t self, drv_ioctl_t ioctl, void *arg);

#endif
