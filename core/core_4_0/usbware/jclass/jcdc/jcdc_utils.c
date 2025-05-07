/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

/********************************************
 * CDC Class Driver Utilities
 ********************************************/

#include "jcdc_general.h"

typedef enum {
    data_in = 0,
    data_out
} cdc_utils_dir;

typedef struct cdc_xfer_desc_s {
    cdc_general_data_cb_t               callback;
    uwh_cdc_dev_h                       dev_ctx;
    uwh_cdc_app_h                       app_ctx;
    void                               *cb_priv;
    mem_desc_h                          buffer; 
    uint32_t                            size;
    cdc_utils_dir                       xfer_dir;
    bool_t                              valid;
} cdc_xfer_desc_t;

/* Static array for storing incoming xfer requests */
static cdc_xfer_desc_t xfer_array[CONFIG_CDC_MAX_DATA_XFERS];
static int_t total_xfers = 0;   /* Number of received xfer requests */
static int_t cur_xfer = 0;      /* The index of the next xfer to send */

static jtask_h xfer_task_h = NULL;
static uint16_t usage = 0;      /* Driver counter, needed for executing 
                                   init/uninit process only once */

result_t cdc_utils_init(void)
{
    result_t rc = UWE_OK;
    DECLARE_FNAME("jcdc_utils_init");

    usage++;
    DBG_V(DHOST_CDC_UTILS, ("%s: Entered [usage %d]\n", fname, usage));

    /* This function can be called several times (once for each CDC driver) -
     * do initialization only when called for the first time and keep track of 
     * number of drivers */
    if (usage > 1)
        goto Exit;
        
    /* Init xfer list */
    if (CONFIG_CDC_MAX_DATA_XFERS <= 0)
    {
        DBG_E(DHOST_CDC_UTILS, ("%s: Invalid MAX_DATA_XFERS [%d]\n", fname,
            CONFIG_CDC_MAX_DATA_XFERS));
        rc = UWE_INVAL;
        goto Exit;
    }

    /* Init the xfer task handle */
    rc = jtask_init(&xfer_task_h, TASK_CLASS_DRIVER);
    if (rc)
    {
        DBG_E(DHOST_CDC_UTILS, ("%s: Failed initializing xfer_task_h\n", 
            fname));
        goto Exit;
    }
    
    DBG_V(DHOST_CDC_UTILS, ("%s: Finished\n", fname));

Exit:
    return rc;
}

void cdc_utils_uninit(void)
{
    DECLARE_FNAME("cdc_utils_uninit");
    
    DBG_V(DHOST_CDC_UTILS, ("%s: Entered [usage %d]\n", fname, usage));
    
    KASSERT(usage, ("%s: Called without init\n", fname));

    usage--;

    /* If still has drivers registered - do nothing */
    if (usage)
        return;

    /* TODO - Check waiting xfers, print warning and apply callbacks with
     * CANCEL status */

    if (xfer_task_h)
    {
        jtask_uninit(xfer_task_h);
        xfer_task_h = NULL;
    }
}

void cdc_utils_abort(uwh_cdc_dev_h dev_ctx)
{
    int_t xfers, i;
    
    jcritical_enter();
    xfers = total_xfers;
    for (i = cur_xfer; xfers; xfers--, i = (i + 1) % CONFIG_CDC_MAX_DATA_XFERS)
    {
        if (xfer_array[i].dev_ctx == dev_ctx)
            xfer_array[i].valid = 0;
    }
    jcritical_leave();
}

static void cdc_util_xfer_handler(void *arg)
{
    result_t rc;
    int_t xfers_left, xfers2send, xfer_index;

    DECLARE_FNAME("cdc_util_xfer_handler");

    /* Go over list and send all waiting xfers */
    jcritical_enter();
    xfers_left = xfers2send = total_xfers;
    xfer_index = cur_xfer;
    jcritical_leave();
    
    while (xfers_left)
    {
        DBG_X(DHOST_CDC_UTILS, ("%s: sending xfer %d\n", fname, cur_xfer));

        if (!(xfer_array[xfer_index].valid))
        {
            xfers_left--;
            xfer_index = (xfer_index + 1) % CONFIG_CDC_MAX_DATA_XFERS;
            continue;
        }

        /* Send the request using CDC general lib function */
        if (xfer_array[xfer_index].xfer_dir == data_out)
        {
            rc = cdc_data_send(xfer_array[xfer_index].dev_ctx, 
                xfer_array[xfer_index].buffer, xfer_array[xfer_index].size,
                xfer_array[xfer_index].callback, 
                xfer_array[xfer_index].app_ctx,
                xfer_array[xfer_index].cb_priv);
        }
        else if (xfer_array[xfer_index].xfer_dir == data_in)
        {
            rc = cdc_data_get(xfer_array[xfer_index].dev_ctx, 
                xfer_array[xfer_index].buffer, xfer_array[xfer_index].size,
                xfer_array[xfer_index].callback, 
                xfer_array[xfer_index].app_ctx,
                xfer_array[xfer_index].cb_priv);
        }
        else
        {
            DBG_E(DHOST_CDC_UTILS, ("%s: Invalid xfer_dir [%d]\n", fname,
                xfer_array[xfer_index].xfer_dir));
            rc = UWE_INVAL;
        }

        /* Handle sending data error */
        if (rc)
        {
            DBG_E(DHOST_CDC_UTILS, ("%s: Failed sending data [%d]\n", fname, 
                rc));

            /* Workaround - notify application via callback */
            xfer_array[xfer_index].callback(xfer_array[xfer_index].app_ctx, 
                xfer_array[xfer_index].cb_priv, xfer_array[xfer_index].buffer,
                0, rc);
        }

        xfers_left--;
        xfer_index = (xfer_index + 1) % CONFIG_CDC_MAX_DATA_XFERS;
    }

    /* Update array's pointers */
    jcritical_enter();
    total_xfers -= xfers2send;
    cur_xfer = xfer_index;
    jcritical_leave();
}

static result_t cdc_data_xfer_safe(uwh_cdc_dev_h dev_ctx, mem_desc_h buffer, 
    uint32_t size, cdc_general_data_cb_t cb, uwh_cdc_app_h app_ctx,
    void *cb_priv, cdc_utils_dir dir)
{
    result_t rc = UWE_NOMEM;
    int_t xfer_index;
    DECLARE_FNAME("cdc_data_xfer_safe");

    DBG_V(DHOST_CDC_UTILS, ("%s: Entered\n", fname));

    jcritical_enter();
    if (total_xfers >= CONFIG_CDC_MAX_DATA_XFERS)
    {
        jcritical_leave();
        return UWE_BUSY;
    }
    xfer_index = (cur_xfer + total_xfers) % CONFIG_CDC_MAX_DATA_XFERS;
    total_xfers++;
    jcritical_leave();

    xfer_array[xfer_index].dev_ctx = dev_ctx;
    xfer_array[xfer_index].callback = cb;
    xfer_array[xfer_index].app_ctx = app_ctx;
    xfer_array[xfer_index].cb_priv = cb_priv;
    xfer_array[xfer_index].buffer = buffer;
    xfer_array[xfer_index].size = size;
    xfer_array[xfer_index].xfer_dir = dir;
    xfer_array[xfer_index].valid = 1;

    /* Schedule the task */
    rc = jtask_schedule(xfer_task_h, 0, cdc_util_xfer_handler, NULL);

    if (rc)
    {
        DBG_E(DHOST_CDC_UTILS, ("%s: Failed to schedule xfer [%d]\n", fname, 
            rc));

        /* Clean up - remove entry from list and free it */
        jcritical_enter();
        /* TODO - set indexes  */
        jcritical_leave();
        goto Exit;
    }

    DBG_V(DHOST_CDC_UTILS, ("%s: Finished\n", fname));

Exit:
    return rc;
}

/**
 * Function name:  cdc_data_send_safe
 * Description:    Performs a safe asynchronous data transfer from the host to
 *                 the device (can be called from interrupt context).
 * Parameters:
 *     @dev_ctx: (IN) CDC class driver context.
 *     @membuf:  (IN) Handle to a buffer containing the data to send.
 *     @size:    (IN) The amount of bytes to transfer.
 *     @cb:      (IN) Application completion callback.
 *     @app_ctx: (IN) Application context.
 *     @app_priv:(IN) Private callback context to be passed to @cb
 *
 * Return value:   UWE_OK on success, otherwise an error code.   
 * Scope:          Global
 **/
result_t cdc_data_send_safe(uwh_cdc_dev_h dev_ctx, mem_desc_h buffer,
    uint32_t size, cdc_general_data_cb_t cb, uwh_cdc_app_h app_ctx,
    void *app_priv)
{
    return cdc_data_xfer_safe(dev_ctx, buffer, size, cb, app_ctx, app_priv,
        data_out);
}

/**
 * Function name:  cdc_data_get_safe
 * Description:    Performs a safe asynchronous data transfer from the device to
 *                 the host (can be called from interrupt context).
 * Parameters:
 *     @dev_ctx: (IN) CDC class driver context.
 *     @membuf:  (IN) Handle to a buffer for storing the read data.
 *     @size:    (IN) The amount of bytes to transfer.
 *     @cb:      (IN) Application completion callback.
 *     @app_ctx: (IN) Application context.
 *     @app_priv:(IN) Private callback context to be passed to @cb
 *
 * Return value:   UWE_OK on success, otherwise an error code.   
 * Scope:          Global
 **/
result_t cdc_data_get_safe(uwh_cdc_dev_h dev_ctx, mem_desc_h buffer,
    uint32_t size, cdc_general_data_cb_t cb, uwh_cdc_app_h app_ctx,
    void *app_priv)
{
    return cdc_data_xfer_safe(dev_ctx, buffer, size, cb, app_ctx, app_priv,
        data_in);
}

