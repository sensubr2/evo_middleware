/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JCDC_ACM_H_
#define _JCDC_ACM_H_

/* ACM Notification Buffer Size */
#define ACM_MAX_NOTIFICATION_SIZE       16

struct baudrate_table {
    uint32_t entries;
    uint32_t *rates;
};

typedef struct jcdc_acm_softc {
    jcdc_dev_softc_t            cdc_sc;
    /* ACM-specific contents */
    uint8_t                     *notif_buf;
    uint16_t                    notif_buf_size;
    mem_desc_t                  notif_membuf;
    uint32_t                    uq_flags;
    uint8_t                     capabilities;
    uint16_t			quirks;
    result_t			(*vendor_init)(struct jcdc_acm_softc *sc);
    result_t            (*vendor_check_baudrate)(struct jcdc_acm_softc *sc,
                            uint32_t rate);

    struct baudrate_table       baudrates;
} jcdc_acm_softc_t;

#endif

