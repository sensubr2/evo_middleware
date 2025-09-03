/* (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential */
#ifndef _OS_PORT_H_
#define _OS_PORT_H_

/* 
 * Functions and prototypes for use by the USBWare stack only 
 */

#include <os_common.h>
#include <port.h>

#define jbus_dma_channel_h	os_bus_dma_channel_h
#define jbus_resource_h         os_bus_resource_h
#define jbus_h                  os_bus_h
#define jtime_t                 os_time_t
#define jmsleep_h               os_msleep_h

#define jget_context            os_get_context

#ifdef SINGLE_THREADED
# define jthread_create(a,b,c,d)  0
# define jmutex_init(a)         0
# define jmutex_uninit(a)       do { } while (0)
# define jmutex_lock(a)         do { } while (0)
# define jmutex_unlock(a)       do { } while (0)

# define jdelay_ns              os_delay_ns
# define jdelay_us              os_delay_us
# define jdelay_ms(a)           os_delay_us((a) * 1000)

# define jmsleep_init           0
# define jmsleep_uninit         0
# define jmsleep(a,b)           0
# define jwakeup(a)             do { } while (0)

# define jtask_h                os_timer_h
# define jtask_init(a,b)        os_timer_init(a)
# define jtask_uninit           os_timer_uninit
# define jtask_schedule         os_timer_reset
# define jtask_stop             os_timer_stop

#else /* Multi threaded */

# define jthread_create         os_thread_create

#ifdef DEBUG_SYNC
# define jmutex_init(a)         jmutex_init_d(a, __FILE__, __LINE__)
# define jmutex_uninit(a)       jmutex_uninit_d(a, __FILE__, __LINE__)
# define jmutex_lock(a)         jmutex_lock_d(a, __FILE__, __LINE__)
# define jmutex_unlock(a)       jmutex_unlock_d(a, __FILE__, __LINE__)
typedef void *jmutex_h;
result_t jmutex_init_d(jmutex_h *mtx_h, char *file, int line);
void jmutex_uninit_d(jmutex_h mtx_h, char *file, int line);
void jmutex_lock_d(jmutex_h mtx_h, char *file, int line);
void jmutex_unlock_d(jmutex_h mtx_h, char *file, int line);
#else
# define jmutex_h               os_mutex_h
# define jmutex_init            os_mutex_init
# define jmutex_uninit          os_mutex_uninit
# define jmutex_lock            jos_mutex_lock
# define jmutex_unlock          jos_mutex_unlock
void jos_mutex_lock(jmutex_h mtx_h);
void jos_mutex_unlock(jmutex_h mtx_h);
#endif

# define jdelay_ns              os_delay_ns
# define jdelay_us              os_delay_us
# define jdelay_ms              os_delay_ms

# define jmsleep_init           os_msleep_init
# define jmsleep_uninit         os_msleep_uninit
# define jmsleep                os_msleep
# define jwakeup                os_wakeup
#endif

#define jget_time               os_get_time
#define jget_hz                 os_get_hz


#define jprintf                 os_printf
#define j_panic                 os_panic
#define jdprintf                os_dprintf

/* ULive01145864 - [USBWare] linker error */

#ifndef PRINTF_SUPPORTED
#define os_printf               CoreDebug
#define os_panic                CoreDebug
#define os_dprintf              CoreDebug
#endif

#define j_memcmp                os_memcmp
#define j_strlcpy               os_strlcpy
#define j_sprintf               os_sprintf
#define j_snprintf              os_snprintf
#define j_strcmp                os_strcmp
#define j_strncmp               os_strncmp
#define j_memset                os_memset
#define j_memcpy                os_memcpy
#define j_strcpy                os_strcpy
#define j_strncpy               os_strncpy
#define j_strlen                os_strlen

#define jhw_init                os_hw_init
#define jhw_uninit              os_hw_uninit

#define j_bus_alloc_resource    os_bus_alloc_resource
#define jbus_release_resource   os_bus_release_resource

#define j_bus_space_read_1      os_bus_space_read_1
#define j_bus_space_read_2      os_bus_space_read_2
#define j_bus_space_read_4      os_bus_space_read_4
#define j_bus_space_write_1     os_bus_space_write_1
#define j_bus_space_write_2     os_bus_space_write_2
#define j_bus_space_write_4     os_bus_space_write_4

#define jinterrupt_teardown     jos_interrupt_teardown
#define jinterrupt_setup        jos_interrupt_setup
void jos_interrupt_teardown(jbus_resource_h res, void *handle);
result_t jos_interrupt_setup(jbus_resource_h res, 
    interrupt_handler isr_func, void *isr_arg,
    jthread_func dsr_func, void *dsr_arg, void **handle);

#define j_bus_get_transceiver   os_bus_get_transceiver
#define j_bus_get_controller_id os_bus_get_controller_id
#define j_bus_dma_channel_alloc os_bus_dma_channel_alloc
#define j_bus_dma_channel_free  os_bus_dma_channel_free
#define j_bus_dma_start_transfer os_bus_dma_start_transfer
#define j_bus_dma_stop_transfer os_bus_dma_stop_transfer

#ifdef CONFIG_BUS_PCI
#define j_pci_read_config       os_pci_read_config
#define j_pci_write_config      os_pci_write_config
#define j_pci_enable_busmaster  os_pci_enable_busmaster
#define j_pci_get_function      os_pci_get_function
#define j_pci_get_slot          os_pci_get_slot
#endif

#ifdef CONFIG_CPU_LOAD_SUPPORT
#define j_cpuload_get_100ms     os_cpuload_get_100ms
#define j_cpuload_get_1s        os_cpuload_get_1s
#define j_cpuload_get_10s       os_cpuload_get_10s
#endif

#define j_cache_invalidate      os_cache_invalidate
#define j_cache_flush           os_cache_flush

#define jnotify_os              os_notify

#include <port.h>

#endif

