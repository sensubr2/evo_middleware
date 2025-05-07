/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include "qmi_internal.h"

#define INIT_QMUX       (1 << 0)
#define INIT_CTL        (1 << 1)
#define INIT_WDS        (1 << 2)
#define INIT_DMS        (1 << 3)
#define INIT_NAS        (1 << 4)
#define INIT_LINK       (1 << 5)

qmi_link_list_t qmi_link_list;
qmi_la_list_t   qmi_la_list;

static int_t    qmi_init_stage = 0;
static int_t    qmi_init_count = 0;

result_t qmi_init(void)
{
    result_t err = UWE_OK;

    /* TODO: should be atomic */
    if (qmi_init_count++ > 0)
        goto Exit;

    LIST_INIT(&qmi_link_list);
    LIST_INIT(&qmi_la_list);

    if ((err = qmi_link_init()) != UWE_OK)
        goto Exit;

    qmi_init_stage |= INIT_LINK;

    if ((err = qmux_init()) != UWE_OK)
        goto Exit;

    qmi_init_stage |= INIT_QMUX;

    if ((err = qmi_ctl_init()) != UWE_OK)
        goto Exit;

    qmi_init_stage |= INIT_CTL;

    if ((err = qmi_wds_init()) != UWE_OK)
        goto Exit;

    qmi_init_stage |= INIT_WDS;

#ifdef CONFIG_QMI_DMS
    if ((err = qmi_dms_init()) != UWE_OK)
        goto Exit;

    qmi_init_stage |= INIT_DMS;
#endif

#ifdef CONFIG_QMI_NAS
    if ((err = qmi_nas_init()) != UWE_OK)
        goto Exit;

    qmi_init_stage |= INIT_NAS;
#endif
Exit:
    if (err)
        qmi_uninit();

    return err;
}

void qmi_uninit(void)
{
    DECLARE_FNAME("qmi_uninit");

    if ((qmi_init_count == 0) || (qmi_init_count-- > 1))
        return;

    if (!LIST_EMPTY(&qmi_la_list))
    {
        KASSERT(0, ("%s: some application handles are open\n", fname));
        return;
    }

    if (!LIST_EMPTY(&qmi_link_list))
    {
        KASSERT(0, ("%s: qmi_link_list is not empty\n", fname));
        return;
    }

    if (qmi_init_stage & INIT_LINK)
        qmi_link_uninit();

#ifdef CONFIG_QMI_NAS
    if (qmi_init_stage & INIT_NAS)
        qmi_nas_uninit();
#endif

#ifdef CONFIG_QMI_DMS
    if (qmi_init_stage & INIT_DMS)
        qmi_dms_uninit();
#endif

    if (qmi_init_stage & INIT_WDS)
        qmi_wds_uninit();

    if (qmi_init_stage & INIT_CTL)
        qmi_ctl_uninit();

    if (qmi_init_stage & INIT_QMUX)
        qmux_uninit();

    qmi_init_stage = 0;
}

