/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include "umass.h"
#include "jms_transport.h"

#define MAGIC_STATUS 0xBABA
struct transfer_ctx
{
    uint16_t    status;
    uint32_t    data_len;
    uint32_t    actual_data_len;
    uint32_t    residue;
    jmsleep_h   sleep_handle;
};

void jms_transport_complete(void *context, uint32_t residue, uint16_t status)
{
    struct transfer_ctx *tc = (struct transfer_ctx *) context;

    tc->status = (uint16_t)status;

    /* This should never happen, status is 0/1/2/3 as defined in umass.h */
    if (status == MAGIC_STATUS)
        j_panic("TRANS: Status is equal to Magic !\n");

    tc->actual_data_len = tc->data_len - residue;

    tc->residue = residue;

    jwakeup(tc->sleep_handle);
}

result_t jms_transfer(void *dev_h, uint8_t lun, uint8_t *cmd, 
    int_t cmdlen, int_t is_read, uint32_t timeout, mem_desc_h data, 
    uint32_t data_len, uint8_t flags, uint32_t *actual_data_len)
{
    struct transfer_ctx tc;
    result_t rc;
    int_t trans_rc;

    tc.status   = MAGIC_STATUS;
    tc.data_len = data_len;
    tc.sleep_handle = NULL;
    rc = jmsleep_init(&tc.sleep_handle);
    if (rc)
    {
        rc = UWE_NOMEM;
        goto Exit;
    }

    trans_rc = umass_transfer(dev_h, lun, cmd, cmdlen, is_read,
        timeout, data, data_len, flags, actual_data_len, (void *)&tc);
    if (trans_rc == STATUS_CMD_UNKNOWN)
    {
        rc = UWE_INVAL;
        goto Exit;
    }
    else if (trans_rc)
    {
        rc = UWE_NXIO;
        goto Exit;
    }

    /* Sleep until transport complete callback */
    if (tc.status == MAGIC_STATUS)
        jmsleep(tc.sleep_handle, 0);

    *actual_data_len = tc.actual_data_len;

    switch (tc.status)
    {
    case STATUS_CMD_OK:
        rc = UWE_OK;
        break;

    case STATUS_CMD_UNKNOWN:
        rc = UWE_BUSY;
        break;

    case STATUS_CMD_FAILED:
        rc = UWE_IO;
        break;

    case STATUS_WIRE_FAILED:
        rc = UWE_NXIO;
        break;

    case MAGIC_STATUS:
        /* This means transport callback never got called */
        j_panic("TRANS: No callback on command completion !\n");
        rc = UWE_NXIO;
        break;

    default:
        rc = UWE_INVAL;
    }

    if (tc.residue && !rc)
    {
        DBG_W(DMASS_SCSI, ("TRANS: Command completed with residue %ld "
            "[%ld:%ld]\n", tc.residue, tc.actual_data_len, tc.data_len));
    }

Exit:
    if (tc.sleep_handle)
        jmsleep_uninit(tc.sleep_handle);
    return rc;
}

result_t jms_transport_attach(void *sc, void *usbd_dev,uint8_t maxlun, 
    uint8_t subclass, void *user_ctx)
{
    return jms_devmgr_attach(sc, usbd_dev, maxlun, subclass, user_ctx);
}

void jms_transport_detach(void *user_ctx)
{
    jms_devmgr_detach(user_ctx);
}

result_t jms_transport_suspend(void *user_ctx)
{
    return jms_devmgr_suspend(user_ctx); 
}

void jms_transport_resume(void *user_ctx)
{
    jms_devmgr_resume(user_ctx);
}

result_t jms_transport_suspend_self(void *dev_h)
{
    return umass_suspend_self(dev_h);
}

result_t jms_transport_resume_self(void *dev_h)
{
    return umass_resume_self(dev_h);
}

