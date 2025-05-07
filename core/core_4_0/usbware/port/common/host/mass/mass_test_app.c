/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <jos.h>
#include <uw_host_mass.h>

result_t media_insert(uwh_mass_drv_h drv_ctx, uwh_mass_app_h *app_ctx);
void media_remove(uwh_mass_drv_h drv_ctx, uwh_mass_app_h app_ctx);

result_t device_attach(uwh_mass_drv_h drv_ctx, uwh_mass_app_h *app_ctx);
void device_detach(uwh_mass_drv_h drv_ctx, uwh_mass_app_h app_ctx);

/* Interface to disk layer */
static uwh_mass_callbacks_t disk_functions = {
    media_insert, 
    media_remove, 
    device_attach,
    device_detach
};

#ifdef CONFIG_MASS_TEST_BUFF_SIZE
# define BUFF_SIZE       CONFIG_MASS_TEST_BUFF_SIZE
#else
# define BUFF_SIZE       (1024 * 1024 * 4)
#endif

result_t media_insert(uwh_mass_drv_h drv_ctx, uwh_mass_app_h *app_ctx)
{
    uwh_mass_media_t di;
    void *handle;
    void *vaddr, *paddr;
    result_t rc = UWE_OK;
    int i;
    int timediff;
    jtime_t start, end;

    DBG_E(DPORT_BLOCK, ("MassTest: Attaching new drive\n"));

    if (uwh_mass_get_media_info(drv_ctx, &di))
    {
        DBG_E(DPORT_BLOCK, ("MassTest: failed getting device info\n"));
        return UWE_NXIO;
    }

    rc = jdma_alloc(BUFF_SIZE, 0, &vaddr, &paddr, 0, &handle);
    if (rc)
    {
	DBG_E(DPORT_BLOCK, ("MassTest: Cannot alloc dma %d", rc));
	return rc;
    }

    for (i = 0; i < 10; i++)
    {
	DBG_E(DPORT_BLOCK, ("MassTest: %d Start transfer from %d "
            "size %d blocks\n",
	    i, i * (BUFF_SIZE / 512), BUFF_SIZE / 512));

	jget_time(&start);
	rc = uwh_mass_sync_transfer(drv_ctx, jdma_buffer_get(handle), 0, 
	    i * (BUFF_SIZE / 512), BUFF_SIZE / 512, UWH_MASS_FROM_DEVICE);
	if (rc)
	{
	    DBG_E(DPORT_BLOCK, ("MassTest: Error during transfer %d\n", rc));
	    goto Exit;
	}
	jget_time(&end);

	timediff = TIME_DIFF(start, end);
	DBG_E(DPORT_BLOCK, ("MassTest: Transfer done status %d - %d KBytes "
	    "[%dMBytes] in %d msec [%dKB/Sec]\n",
	    rc, BUFF_SIZE / 1024, BUFF_SIZE / (1024 * 1024), timediff,
	    ((BUFF_SIZE / timediff) * 1000) / 1024));
    }

Exit:
    jdma_free(handle);
    return rc;
}

void media_remove(uwh_mass_drv_h drv_ctx, uwh_mass_app_h app_ctx)
{
    DBG_E(DPORT_BLOCK, ("MassTest: Starting detach for drive\n"));
}

int mass_test_init(void)
{
    int err;

    /* Register with disk layer */
    err = uwh_mass_register(&disk_functions);
    if (err)
        DBG_E(DPORT_BLOCK, ("JB: Error registering disk functions\n"));

    return err;
}

void mass_test_uninit(void)
{
    uwh_mass_unregister();
}

result_t device_attach(uwh_mass_drv_h drv_ctx, uwh_mass_app_h *app_ctx)
{
    DBG_E(DPORT_BLOCK, ("MassTest: Device attached %p\n", drv_ctx));

    return UWE_OK;
}

void device_detach(uwh_mass_drv_h drv_ctx, uwh_mass_app_h app_ctx)
{
    DBG_E(DPORT_BLOCK, ("MassTest: Device detached %p\n", drv_ctx));
}

