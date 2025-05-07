/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "jos_internal.h"
#include "jos_driver.h"
#include "jinit.h"

#ifdef CONFIG_JOTG
# include "jotg/include/jotg_init.h"
#endif

#ifdef CONFIG_JHOST
# include "jhost_init.h"
#endif

#ifdef CONFIG_JSLAVE
# include "include/jslave/jslave_init.h"
#endif

#ifdef CONFIG_JOS_TEST
result_t jtlow_init(void);
result_t jtlow_uninit(void);
result_t run_tests(int_t argc, char **argv);
#endif

#ifdef CONFIG_EM_FS_TEST
result_t do_fs_check(void);
#endif

#ifdef CONFIG_TEST
# include <test.h>
#endif

#ifndef CONFIG_TEST_PORT
static uw_init_opt_t init_opt;
#endif

result_t uw_app_init(void);
void uw_app_uninit(void);

#define NEED_HOST_INIT(init_opt) \
    (init_opt == UW_INIT_HOST || init_opt == UW_INIT_HOST_DEVICE || \
    init_opt == UW_INIT_OTG)

#define NEED_DEVICE_INIT(init_opt) \
    (init_opt == UW_INIT_DEVICE || init_opt == UW_INIT_HOST_DEVICE || \
    init_opt == UW_INIT_OTG)

#define NEED_DEVICE_ENABLE(init_opt) \
    (init_opt == UW_INIT_DEVICE || init_opt == UW_INIT_HOST_DEVICE)

#ifdef CONFIG_JSLAVE
static uint8_t num_of_cores;
#endif

result_t jstart_stack(uw_args_t *args)
{
    result_t rc = UWE_OK;
    bool_t cdrivers = 0;
#ifndef CONFIG_TEST_PORT
    bool_t hw_initiliazed = 0;
#endif
#ifdef CONFIG_JOTG 
    bool_t cotg = 0;
#endif
#ifdef CONFIG_JHOST 
    bool_t chost = 0;
#endif
#ifdef CONFIG_JSLAVE
    bool_t cslave = 0;
    uint8_t i = 0;
#endif
#ifdef DEBUG
    debug_init();
#endif
    
    if (!args)
    {
        DBG_E(DJOS_INIT, ("Can't start stack without arguments\n"));
        return UWE_INVAL;
    }

#ifndef CONFIG_TEST_PORT
    /* Save it for jstop_stack */
    init_opt = args->init_opt;
#endif

    /* Initialize JOS */
    rc = jos_init(args); 
    if (rc)
    {
        DBG_E(DJOS_INIT, ("Error starting jos %d\n", rc));
        return rc;
    }

    /* Initialize any supporting applications */
    rc = uw_app_init();
    if (rc)
        goto Error;

    rc = jdrivers_init();
    if (rc)
        goto Error;
    cdrivers = 1;

#ifdef CONFIG_JOTG
    /* OTG should always be initialized if compiled */
    rc = jotg_init();
    if (rc)
    {
        DBG_E(DJOS_INIT, ("Error starting otg %d\n", rc));
        goto Error;
    }
    cotg = 1;
#endif

#ifdef CONFIG_JHOST 
    if (NEED_HOST_INIT(args->init_opt))
    {
        rc = jhost_init(args);
        if (rc)
        {
            DBG_E(DJOS_INIT, ("Error starting host %d\n", rc));
            goto Error;
        }
        chost = 1;
    }
#endif
    
#ifdef CONFIG_JSLAVE
    if (NEED_DEVICE_INIT(args->init_opt))
    {
        rc = jslave_init(args);
        if (rc)
        {
            DBG_E(DJOS_INIT, ("Error starting slave %d\n", rc));
            goto Error;
        }
        cslave = 1;
        num_of_cores = args->num_of_devices;
    }
#endif
    
#ifndef CONFIG_TEST_PORT
    rc = jhw_init();
    if (rc)
    {
        DBG_E(DJOS_INIT, ("Error running hw_init %d\n", rc));
        goto Error;
    }
    hw_initiliazed = 1;
#endif

#ifdef CONFIG_JSLAVE
    if (NEED_DEVICE_ENABLE(init_opt))
    {
        for (i = 0; i < num_of_cores; i++)
        {
            if (!args->devices[i].auto_enable)
                continue;
            rc = jslave_enable(i);
            if (rc)
            {
                DBG_E(DJOS_INIT, ("Error running jslave_enable for core %d "
                    "(rc %d)\n", i, rc));
                goto Error;
            }
        }
    }
#endif

#ifdef CONFIG_TEST_AUTORUN
    rc = test_run(TEST_SUITE, NULL);
#endif

#ifdef CONFIG_EM_FS_TEST
    rc = do_fs_check();
#endif

    DBG_I(DJOS_INIT, ("Stack initialized successfuly\n"));

    jsafe_leave();

    return UWE_OK;
    
Error:
#ifdef CONFIG_JSLAVE
    for (; i; i--)
    {
        if (!args->devices[i].auto_enable)
            continue;
        jslave_disable(i);
    }
#endif
#ifndef CONFIG_TEST_PORT
    if (hw_initiliazed)
        jhw_uninit();
#endif

#ifdef CONFIG_JSLAVE
    if (cslave)
        jslave_uninit();
#endif
    
#ifdef CONFIG_JHOST 
    if (chost)
        jhost_uninit();
#endif
 
#ifdef CONFIG_JOTG 
    if (cotg)
        jotg_uninit();
#endif
 
    if (cdrivers)
        jdrivers_uninit();

    uw_app_uninit();

    jos_uninit();

    DBG_E(DJOS_INIT, ("Error starting stack %d\n", rc));
    return rc;
}    

void mem_log_print(void);

void jstop_stack(void)
{
    jsafe_enter();

#ifdef CONFIG_JSLAVE
    if (NEED_DEVICE_INIT(init_opt))
    {
        uint8_t i;

        for (i = 0; i < num_of_cores; i++)
            jslave_disable(i);
    }
#endif
    
#ifndef CONFIG_TEST_PORT
    /* Unload all controllers */
    jhw_uninit();
#endif

#ifdef CONFIG_JOTG 
    if (init_opt == UW_INIT_OTG)
        jotg_uninit();
#endif    
 
#ifdef CONFIG_JHOST 
    if (NEED_HOST_INIT(init_opt))
        jhost_uninit();
#endif
    
#ifdef CONFIG_JSLAVE
    if (NEED_DEVICE_INIT(init_opt))
        jslave_uninit();
#endif
    
    jdrivers_uninit();
    
    uw_app_uninit();

    jos_uninit();

    /* Print memory leaks */
    mem_log_print();
}

#ifdef CONFIG_TEST_HCI
int add_host_controller(jbus_h bus, char *id);
#endif
result_t add_generic_controller_ex(os_bus_h bus, int_t id, void **handle,
    void *args)
{
    jdevice_t dev;
    result_t rc = UWE_NOMEM;
    DECLARE_FNAME("add_generic_controller");

    dev = jdevice_add(NULL);
    if (!dev)
        goto Exit;

    j_device_set_ivars(dev, args);
    
    rc = jdriver_attach(DRIVER_CONTROLLER, dev, id, bus);
    if (rc)
    {
        DBG_E(DJOS_INIT, ("%s: Error in driver attach - 0x%x\n", fname, rc));
        jdevice_delete(dev);
        goto Exit;
    }

#ifdef CONFIG_TEST_HCI
    if (rc)
        rc = add_host_controller(bus, "");
#endif

Exit:
    *handle = dev;

    return rc;
}

result_t add_generic_controller(os_bus_h bus, int_t id, void **handle)
{
    result_t rc;

    CORE_SAFE_ENTER;
    rc = add_generic_controller_ex(bus, id, handle, NULL);
    CORE_SAFE_LEAVE;

    return rc;
}
    
result_t generic_controller_suspend(void *handle)
{
    result_t rc;
    DBG_I(DJOS_INIT, ("ENTRY: Suspend generic controller %p\n", handle));
    CORE_SAFE_ENTER;
    rc = j_device_suspend((jdevice_t)handle);
    CORE_SAFE_LEAVE;
    return rc;
}

result_t generic_controller_resume(void *handle)
{
    result_t rc;
    DBG_I(DJOS_INIT, ("ENTRY: Resume generic controller %p\n", handle));
    CORE_SAFE_ENTER;
    rc = j_device_resume((jdevice_t)handle);
    CORE_SAFE_LEAVE;
    return rc;
}

result_t del_generic_controller(void *handle)
{
    DBG_I(DJOS_INIT, ("ENTRY: Del generic controller %p\n", handle));
    CORE_SAFE_ENTER;
    jdriver_detach((jdevice_t)handle);
    jdevice_delete((jdevice_t)handle);
    CORE_SAFE_LEAVE;
    return UWE_OK;
}

