/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _TEST_BOOK_H_
#define _TEST_BOOK_H_

#include <test_list.h>

#ifdef CONFIG_TEST_PORT
# include <port/test_port.h>
#endif

#ifdef CONFIG_TEST_HCI
# include <hci/test_hci.h>
#endif

#ifdef CONFIG_TEST_CORE
# include <core/test_core.h>
#endif

#ifdef CONFIG_TEST_MASS
# include <jmass/test_jms.h>
#endif

#ifdef CONFIG_HID_TEST
# include <hid/test_hid.h>
#endif

#ifdef CONFIG_EM_FS_SEGGER
#include <test_param.h>
#endif

#ifdef CONFIG_TEST_UTIL
# include <util/test_util.h>
#endif

#ifdef CONFIG_TEST_POWER
# include <power/test_power.h>
#endif

#define F(id, func) { id, #func, func },

DEC_TEST(test_suite);

DEC_TEST(test_test_suite);
DEC_TEST(test_test_simple);
DEC_TEST(test_test_braket);
DEC_TEST(test_test_braket_complex);
DEC_TEST(test_test_braket_empty);
DEC_TEST(test_test_params_num);
DEC_TEST(test_test_params_hex);
DEC_TEST(test_test_params_neg);

test_book_t test_book[] = {
#ifdef CONFIG_TEST_PORT
    F(TEST_PORT_STDLIB_MEMCMP,                  port_stdlib_memcmp)
        F(TEST_PORT_STDLIB_MEMCMP_IDENTICAL,    port_stdlib_memcmp_identical)
        F(TEST_PORT_STDLIB_MEMCMP_BIGGER,       port_stdlib_memcmp_bigger)
        F(TEST_PORT_STDLIB_MEMCMP_SMALLER,      port_stdlib_memcmp_smaller)
        F(TEST_PORT_STDLIB_MEMCMP_ZERO,         port_stdlib_memcmp_zero)
        F(TEST_PORT_STDLIB_MEMCPY,              port_stdlib_memcpy)
        F(TEST_PORT_STDLIB_MEMCPY_ZERO,         port_stdlib_memcpy_zero)
        F(TEST_PORT_STDLIB_MEMSET,              port_stdlib_memset)
        F(TEST_PORT_STDLIB_STRCMP,              port_stdlib_strcmp)
        F(TEST_PORT_STDLIB_STRCMP_IDENTICAL,    port_stdlib_strcmp_identical)
        F(TEST_PORT_STDLIB_STRCMP_BIGGER,       port_stdlib_strcmp_bigger)
        F(TEST_PORT_STDLIB_STRCMP_SMALLER,      port_stdlib_strcmp_smaller)
        F(TEST_PORT_STDLIB_STRCMP_BIGGER_SAME,  port_stdlib_strcmp_bigger_same)
        F(TEST_PORT_STDLIB_STRCMP_SMALLER_SAME, port_stdlib_strcmp_smaller_same)
        F(TEST_PORT_STDLIB_STRNCMP,             port_stdlib_strncmp)
        F(TEST_PORT_STDLIB_STRNCMP_SAME_SUB,    port_stdlib_strncmp_same_sub)
        F(TEST_PORT_STDLIB_STRNCMP_BIGGER,      port_stdlib_strncmp_bigger)
        F(TEST_PORT_STDLIB_STRNCMP_SMALLER,     port_stdlib_strncmp_smaller)
        F(TEST_PORT_STDLIB_STRNCMP_EMTPY,       port_stdlib_strncmp_emtpy)
        F(TEST_PORT_STDLIB_STRNCMP_IDENTICAL,   port_stdlib_strncmp_identical)
        F(TEST_PORT_STDLIB_STRNCMP_LARGE_SIZE , port_stdlib_strncmp_large_size)
        F(TEST_PORT_STDLIB_STRNCMP_EMTPY_NON_EMPTY,
            port_stdlib_strncmp_emtpy_non_empty)
        F(TEST_PORT_STDLIB_STRNCMP_EMTPY_NON_EMPTY_SECOND,
            port_stdlib_strncmp_emtpy_non_empty_second)
        F(TEST_PORT_STDLIB_STRNCMP_ZERO_SIZE ,  port_stdlib_strncmp_zero_size)
        F(TEST_PORT_STDLIB_STRLEN,              port_stdlib_strlen)
        F(TEST_PORT_STDLIB_STRLEN_EMPTY,        port_stdlib_strlen_empty)
        F(TEST_PORT_STDLIB_STRCPY,              port_stdlib_strcpy)
        F(TEST_PORT_STDLIB_STRCPY_EMPTY,        port_stdlib_strcpy_empty)
        F(TEST_PORT_STDLIB_STRLCPY,             port_stdlib_strlcpy)
        F(TEST_PORT_STDLIB_STRLCPY_LESS,        port_stdlib_strlcpy_less)
        F(TEST_PORT_STDLIB_STRLCPY_MORE,        port_stdlib_strlcpy_more)
        F(TEST_PORT_STDLIB_SPRINTF,             port_stdlib_sprintf)
        F(TEST_PORT_STDLIB_SPRINTF_FORMAT,      port_stdlib_sprintf_format)
        F(TEST_PORT_STDLIB_SNPRINTF,            port_stdlib_snprintf)
        F(TEST_PORT_STDLIB_SNPRINTF_FORMAT,     port_stdlib_snprintf_format)
        F(TEST_PORT_STDLIB_SNPRINTF_ZERO,       port_stdlib_snprintf_zero)
        F(TEST_PORT_STDLIB_SNPRINTF_LESS,       port_stdlib_snprintf_less) 
        F(TEST_PORT_SYNC_DELAY_US,              port_sync_delay_us)
        F(TEST_PORT_SYNC_DELAY_MS,              port_sync_delay_ms)
        F(TEST_PORT_SYNC_DELAY_MS_SHORT,        port_sync_delay_ms_short)
#ifndef SINGLE_THREADED
        F(TEST_PORT_SYNC_MSLEEP,                port_sync_msleep)
        F(TEST_PORT_SYNC_MSLEEP_ZERO,           port_sync_msleep_zero)
        F(TEST_PORT_SYNC_THREAD_CREATE,         port_sync_thread_create)
        F(TEST_PORT_SYNC_WAKEUP,                port_sync_wakeup)
        F(TEST_PORT_SYNC_WAKE_BEFORE_MSLEEP,    port_sync_wake_before_msleep)
        F(TEST_PORT_SYNC_MUTEX,                 port_sync_mutex)
#endif
        F(TEST_PORT_SYNC_CRITICAL,              port_sync_critical)
        F(TEST_PORT_SYNC_TASK_INIT,             port_sync_task_init)
        F(TEST_PORT_SYNC_TASK_UNINIT,           port_sync_task_uninit)
        F(TEST_PORT_SYNC_TASK_SCHEDULE,         port_sync_task_schedule)
        F(TEST_PORT_SYNC_TASK_SCHEDULE_ZERO,    port_sync_task_schedule_zero)
        F(TEST_PORT_SYNC_TASK_SCHEDULE_AGAIN,   port_sync_task_schedule_again)
        F(TEST_PORT_SYNC_TASK_ONCE,             port_sync_task_once)
        F(TEST_PORT_SYNC_TASK_STOP,             port_sync_task_stop)
        F(TEST_PORT_SYNC_TASK_STOP_RUNNING,     port_sync_task_stop_running)
        F(TEST_PORT_SYNC_TASK_SUITE,            port_sync_task_suite)

        F(TEST_PORT_MEM_MALLOC,                 port_mem_malloc)
        F(TEST_PORT_MEM_FREE,                   port_mem_free)
        F(TEST_PORT_MEM_DMA_ALLOC,              port_mem_dma_alloc)
        F(TEST_PORT_MEM_DMA_FREE,               port_mem_dma_free)
        F(TEST_PORT_MEM_DMA_ALLOC_LARGE,        port_mem_dma_alloc_large)
        F(TEST_PORT_MEM_MALLOC_LARGE,           port_mem_malloc_large)
        F(TEST_PORT_MEM_MALLOC_MZERO,           port_mem_malloc_mzero)
        F(TEST_PORT_MEM_DMA_ALLOC_MZERO,        port_mem_dma_alloc_mzero)
        F(TEST_PORT_MEM_MALLOC_RAND,            port_mem_malloc_rand)
        F(TEST_PORT_MEM_DMA_ALLOC_RAND,         port_mem_dma_alloc_rand)
        F(TEST_PORT_MEM_DMA_ALLOC_DUMMY,        port_mem_dma_alloc_dummy)
        F(TEST_PORT_MEM_DMA_ALLOC_REUSE,        port_mem_dma_alloc_reuse)
        F(TEST_PORT_MEM_DMA_ALLOC_PAGE_BOUNDRY, port_mem_dma_alloc_page_boundry)
        F(TEST_PORT_MEM_DMA_ALLOC_ALIGN_64,     port_mem_dma_alloc_align_64)
        F(TEST_PORT_MEM_DMA_ALLOC_ALIGN_1024,   port_mem_dma_alloc_align_1024)
        F(TEST_PORT_MEM_DMA_ALLOC_CACHABLE,     port_mem_dma_alloc_cachable)

        F(TEST_PORT_MEM_SUITE,                  port_mem_suite)
        F(TEST_PORT_SYNC_SUITE,                 port_sync_suite)
        F(TEST_PORT_STDLIB_SUITE,               port_stdlib_suite)
        F(TEST_PORT_SUITE,                      port_suite)
#endif

#ifdef CONFIG_TEST_HCI
        F(TEST_HCI_SUITE,                       hci_suite)
        F(TEST_HCI_INIT_SUITE,                  hci_init_suite)
        F(TEST_HCI_UNINIT_SUITE,                hci_uninit_suite)
        F(TEST_HCI_CONFIG_SUITE,                hci_config_suite)
        F(TEST_HCI_DATA_SUITE,                  hci_data_suite)
        F(TEST_HCI_INIT_CONTROLLER_FIND,        hci_init_controller_find)
        F(TEST_HCI_INIT_CONNECT_IRQ,            hci_init_connect_irq)
        F(TEST_HCI_INIT_MEM_MAP,                hci_init_mem_map)
        F(TEST_HCI_INIT_MEM_CHECK,              hci_init_mem_check)
        F(TEST_HCI_INIT_CONTROLLER_INIT,        hci_init_controller_init)
        F(TEST_HCI_UNINIT_DISCONNECT_IRQ,       hci_uninit_disconnect_irq)
        F(TEST_HCI_UNINIT_UNMAP_MEM,            hci_uninit_unmap_mem)
        F(TEST_HCI_UNINIT_CONTROLLER_UNINIT,    hci_uninit_controller_uninit)
        F(TEST_HCI_CONFIG_PORT_CHANGE,          hci_config_port_change)
        F(TEST_HCI_CONFIG_PORT_CHANGE_ALL,      hci_config_port_change_all)
        F(TEST_HCI_CONFIG_SET_ADDRESS,          hci_config_set_address)
        F(TEST_HCI_CONFIG_GET_DESC_MAX_PACKET,  hci_config_get_desc_max_packet)
        F(TEST_HCI_CONFIG_GET_DESC_DEV_FULL,    hci_config_get_desc_dev_full)
        F(TEST_HCI_CONFIG_SET_CONFIG,           hci_config_set_config)
        F(TEST_HCI_CONFIG_SET_INTERFACE,        hci_config_set_interface)
        F(TEST_HCI_DATA_TRANSFER,               hci_data_transfer)
        F(TEST_HCI_DATA_READ,                   hci_data_read)
        F(TEST_HCI_DATA_WRITE,                  hci_data_write)
        F(TEST_HCI_DATA_READ_MAX_PACKET,        hci_data_read_max_packet)
        F(TEST_HCI_DATA_READ_MAX_TRANSFER,      hci_data_read_max_transfer)
        F(TEST_HCI_DATA_READ_SHORT,             hci_data_read_short)
        F(TEST_HCI_DATA_READ_ODD,               hci_data_read_odd)
        F(TEST_HCI_DATA_WRITE_MAX_PACKET,       hci_data_write_max_packet)
        F(TEST_HCI_DATA_WRITE_MAX_TRANSFER,     hci_data_write_max_transfer)
        F(TEST_HCI_DATA_WRITE_SHORT,            hci_data_write_short)
        F(TEST_HCI_DATA_WRITE_ODD,              hci_data_write_odd)
#endif

#ifdef CONFIG_TEST_CORE
        F(TEST_CORE_SUITE,                      core_suite)
        F(TEST_CORE_SET_TEST,                   core_set_test)
        F(TEST_CORE_SET_TEST_BULK,              core_set_test_bulk)
        F(TEST_CORE_SET_TEST_INTR,              core_set_test_intr)
        F(TEST_CORE_SET_TEST_ISOC,              core_set_test_isoc)
        F(TEST_CORE_INTR_SUITE,                 core_intr_suite)
        F(TEST_CORE_BULK_SUITE,                 core_bulk_suite)
        F(TEST_CORE_ISOC_SUITE,                 core_isoc_suite)
        F(TEST_CORE_CTRL_SUITE,                 core_ctrl_suite)

        F(TEST_CORE_CONNECT,                    core_connect)
        F(TEST_CORE_DISCONNECT,                 core_disconnect)
        F(TEST_CORE_BULK_TYPE,                  core_bulk_type)
        F(TEST_CORE_BULK_TYPE_SUITE,            core_bulk_type_suite)
        F(TEST_CORE_BULK_TRANSFER,              core_bulk_transfer)
        F(TEST_CORE_BULK_TRANSFER_SUITE,        core_bulk_transfer_suite)
        F(TEST_CORE_BULK_TRANSFER_PERFORMANCE,  core_bulk_transfer_performance)
        F(TEST_CORE_BULK_TRANSFER_PERFORMANCE_SUITE,  
            core_bulk_transfer_performance_suite)
        F(TEST_CORE_BULK_TIMEOUT_SUITE,         core_bulk_timeout_suite)
        F(TEST_CORE_BULK_ABORT_SUITE,           core_bulk_abort_suite)
        F(TEST_CORE_BULK_DISCONNECT_SUITE,      core_bulk_disconnect_suite)
        F(TEST_CORE_BULK_PARALLEL,              core_bulk_parallel)

        F(TEST_CORE_BULK_TRANSFER_READ_PACKET,  core_bulk_transfer_read_packet)
        F(TEST_CORE_BULK_TRANSFER_READ_SHORT_PACKET,
            core_bulk_transfer_read_short_packet)
        F(TEST_CORE_BULK_TRANSFER_READ_LARGE,   core_bulk_transfer_read_large)
        F(TEST_CORE_BULK_TRANSFER_READ_VERY_LARGE,     
            core_bulk_transfer_read_very_large)
        F(TEST_CORE_BULK_TRANSFER_WRITE_PACKET,       
            core_bulk_transfer_write_packet)
        F(TEST_CORE_BULK_TRANSFER_WRITE_SHORT_PACKET,
            core_bulk_transfer_write_short_packet)
        F(TEST_CORE_BULK_TRANSFER_WRITE_LARGE,  core_bulk_transfer_write_large)
        F(TEST_CORE_BULK_TRANSFER_WRITE_VERY_LARGE,      
            core_bulk_transfer_write_very_large)
        F(TEST_CORE_BULK_TRANSFER_PERFORMANCE_READ,      
            core_bulk_transfer_performance_read)
        F(TEST_CORE_BULK_TRANSFER_PERFORMANCE_WRITE,     
            core_bulk_transfer_performance_write)
        F(TEST_CORE_BULK_TIMEOUT_READ,          core_bulk_timeout_read)
        F(TEST_CORE_BULK_TIMEOUT_WRITE,         core_bulk_timeout_write)
        F(TEST_CORE_BULK_ABORT,                 core_bulk_abort)
        F(TEST_CORE_BULK_ABORT_READ,            core_bulk_abort_read)
        F(TEST_CORE_BULK_ABORT_WRITE,           core_bulk_abort_write)
        F(TEST_CORE_BULK_DISCONNECT_READ,       core_bulk_disconnect_read)
        F(TEST_CORE_BULK_DISCONNECT_WRITE,      core_bulk_disconnect_write)

        F(TEST_CORE_CTRL_SIMPLE,                core_ctrl_simple)
        F(TEST_CORE_CTRL_DATA_IN,               core_ctrl_data_in)
        F(TEST_CORE_CTRL_DATA_OUT,              core_ctrl_data_out)
        F(TEST_CORE_CTRL_TIMEOUT,               core_ctrl_timeout)
        F(TEST_CORE_CTRL_DISCONNECT,            core_ctrl_disconnect)

        F(TEST_CORE_INTR_TRANSFER,              core_intr_transfer)
        F(TEST_CORE_INTR_NODATA_READ,           core_intr_nodata_read)
        F(TEST_CORE_INTR_NODATA_WRITE,          core_intr_nodata_write)
        F(TEST_CORE_INTR_DATA_READ,             core_intr_data_read)
        F(TEST_CORE_INTR_DATA_WRITE,            core_intr_data_write)
        F(TEST_CORE_INTR_INTERVAL_READ,         core_intr_interval_read)
        F(TEST_CORE_INTR_INTERVAL_WRITE,        core_intr_interval_write)
        F(TEST_CORE_INTR_DISCONNECT,            core_intr_disconnect)
        F(TEST_CORE_INTR_DISCONNECT_SUITE,      core_intr_disconnect_suite)
        F(TEST_CORE_INTR_DISCONNECT_READ,       core_intr_disconnect_read)
        F(TEST_CORE_INTR_DISCONNECT_WRITE,      core_intr_disconnect_write)

        F(TEST_CORE_ISOC_READ,                  core_isoc_read)
        F(TEST_CORE_ISOC_WRITE,                 core_isoc_write)
        F(TEST_CORE_ISOC_ABORT_READ,            core_isoc_abort_read)
        F(TEST_CORE_ISOC_ABORT_WRITE,           core_isoc_abort_write)
        F(TEST_CORE_ISOC_DISCONNECT_READ,       core_isoc_disconnect_read)
        F(TEST_CORE_ISOC_DISCONNECT_WRITE,      core_isoc_disconnect_write)
        F(TEST_CORE_ISOC_DISCONNECT_SUITE,      core_isoc_disconnect_suite)
        
        F(TEST_CHECK_DATA_OUT_VALID,            core_check_data_out_valid)
        
#endif

#ifdef CONFIG_TEST_MASS
        F(TEST_JMS_SUITE,                       jms_suite)
        F(TEST_JMS_ONE_DEVICE_TEST_SUITE,       jms_one_disk_test_suite)
        F(TEST_JMS_TWO_DEVICE_TEST_SUITE,       jms_two_disk_test_suite)
        F(TEST_JMS_CONNECT_DISCONNECT_SUITE,    jms_connect_disconnect_suite)
        F(TEST_JMS_CONNECT_TEST,                jms_connect_test)
        F(TEST_JMS_DISCONNECT_TEST,             jms_disconnect_test)
        F(TEST_JMS_GET_DEVICE_INFO,             jms_get_device_info)
        F(TEST_JMS_GET_SPEC_INFO,               jms_get_specific_info)
        F(TEST_JMS_TRANSFER_SUITE,              jms_disk_transfer_suite)
        F(TEST_JMS_TRANSFER_BASIC_SUITE,        jms_disk_transfer_basic_suite)
        F(TEST_JMS_TRANSFER_WRITE,              jms_disk_write_transfer)
        F(TEST_JMS_TRANSFER_READ,               jms_disk_read_transfer)
#ifdef CONFIG_JUMASS_ASYNC
        F(TEST_JMS_TRANSFER_ASYNC,              jms_disk_async_transfer)
#endif
        F(TEST_JMS_TRANSFER_LARGE_BUF_SUITE,    jms_transfer_large_buf_suite)
        F(TEST_JMS_TRANSFER_LARGE_BUF_READ,     jms_transfer_large_buf_read)
        F(TEST_JMS_TRANSFER_LARGE_BUF_WRITE,    jms_transfer_large_buf_write) 
        F(TEST_JMS_TRANSFER_OUTBOUND_SUITE,     jms_transfer_outbound_suite)
        F(TEST_JMS_TRANSFER_OUTBOUND_OFFSET_SUITE,       
            jms_transfer_outbound_offset_suite)
        F(TEST_JMS_TRANSFER_OUTBOUND_OFFSET_READ,       
            jms_transfer_outbound_offset_read)
        F(TEST_JMS_TRANSFER_OUTBOUND_OFFSET_WRITE,        
            jms_transfer_outbound_offset_write)
        F(TEST_JMS_TRANSFER_OUTBOUND_OVERFLOW_SUITE,
            jms_transfer_outbound_overflow_suite)
        F(TEST_JMS_TRANSFER_OUTBOUND_OVERFLOW_READ, 
            jms_transfer_outbound_overflow_read)
        F(TEST_JMS_TRANSFER_OUTBOUND_OVERFLOW_WRITE,
            jms_transfer_outbound_overflow_write)
        F(TEST_JMS_TRANSFER_PARALLEL,          jms_parallel_transfer_test)
        F(TEST_JMS_TRANSFER_PARALLEL_PERFORMANCE,   
            jms_parallel_transfer_performance_test)
        F(TEST_JMS_TRANSFER_PERFORMANCE_SUITE, jms_transfer_performance_suite)
        F(TEST_JMS_TRANSFER_PERFORMANCE_READ,  jms_transfer_performance_read)
        F(TEST_JMS_TRANSFER_PERFORMANCE_WRITE, jms_transfer_performance_write)

#endif

#ifdef CONFIG_HID_TEST
        F(TEST_HID_SUITE,                           hid_suite)
        F(TEST_HID_CONNECT_DISCONNECT_SUITE,        
            hid_connect_disconnect_suite)
        F(TEST_HID_CONNECT_TEST,                    hid_connect_test)
        F(TEST_HID_DISCONNECT_TEST,                 hid_disconnect_test)
        F(TEST_HID_CONNECT_2_DEVICES_SUITE,         hid_connect_2_devices_suite)
        F(TEST_HID_CONNECT_2_DEVICES,               hid_connect_2_devices)
        F(TEST_HID_USAGE_SUITE,                     hid_usage_suite)
        F(TEST_HID_KEYBOARD_USAGE_SUITE,            hid_keyboard_usage_suite)
        F(TEST_HID_MOUSE_USAGE_SUITE,               hid_mouse_usage_suite)
        F(TEST_HID_USAGE_TEST,                      hid_usage_test)

#endif

#ifdef CONFIG_TEST_UTIL
        F(TEST_UTIL_SUITE,                          util_suite)

# ifdef CONFIG_TEST_UTIL_DEVMON
        F(TEST_UTIL_DEVMON_SUITE,                   util_devmon_suite)
        F(TEST_UTIL_DEVMON_INIT,                    util_devmon_init)
        F(TEST_UTIL_DEVMON_UNINIT,                  util_devmon_uninit)
        F(TEST_UTIL_DEVMON_ATTACH,                  util_devmon_attach)
        F(TEST_UTIL_DEVMON_DETACH,                  util_devmon_detach)
        F(TEST_UTIL_DEVMON_NOATTACH,                util_devmon_noattach)
        F(TEST_UTIL_DEVMON_FORCE_DETACH,            util_devmon_force_detach)
        F(TEST_UTIL_DEVMON_INFO,                    util_devmon_info)
# endif
#endif
       
#ifdef CONFIG_TEST_POWER
        F(TEST_POWER_SUITE,                         power_suite)
        F(TEST_POWER_ONE_MASS,                      power_one_mass)
        F(TEST_POWER_ONE_MASS_SUITE,                power_one_mass_suite)
        F(TEST_POWER_2HUB_2MASS_1,                  power_2hub_2mass_1)
        F(TEST_POWER_2HUB_2MASS_2,                  power_2hub_2mass_2)
        F(TEST_POWER_2HUB_2MASS_3,                  power_2hub_2mass_3)
        F(TEST_POWER_2HUB_2MASS_SUITE,              power_2hub_2mass_suite)
        F(TEST_POWER_STARTUP,                       power_startup)
#endif
 
        /* Main test */
        F(TEST_SUITE,       test_suite)

        /* Test of the testing engine */
        F(TEST_TEST_SUITE,                          test_test_suite)
        F(TEST_TEST_SIMPLE,                         test_test_simple)
        F(TEST_TEST_PARAMS_NUM,                     test_test_params_num)
        F(TEST_TEST_PARAMS_NEG,                     test_test_params_neg)
        F(TEST_TEST_PARAMS_HEX,                     test_test_params_hex)
        F(TEST_TEST_BRAKET,                         test_test_braket)
        F(TEST_TEST_BRAKET_COMPLEX,                 test_test_braket_complex)
        F(TEST_TEST_BRAKET_EMPTY,                   test_test_braket_empty)
};

#undef F

#endif

