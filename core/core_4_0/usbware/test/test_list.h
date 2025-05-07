/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _TEST_LIST_H_
#define _TEST_LIST_H_

#define TEST_SUITE                                  0000000

#define TEST_PORT_STDLIB_MEMCMP                     1020100
#define TEST_PORT_STDLIB_MEMCMP_IDENTICAL           1020101
#define TEST_PORT_STDLIB_MEMCMP_BIGGER              1020102
#define TEST_PORT_STDLIB_MEMCMP_SMALLER             1020103
#define TEST_PORT_STDLIB_MEMCMP_ZERO                1020104
#define TEST_PORT_STDLIB_MEMCPY                     1020200
#define TEST_PORT_STDLIB_MEMCPY_ZERO                1020201
#define TEST_PORT_STDLIB_MEMSET                     1020300
#define TEST_PORT_STDLIB_STRCMP                     1020400
#define TEST_PORT_STDLIB_STRCMP_IDENTICAL           1020401
#define TEST_PORT_STDLIB_STRCMP_BIGGER_SAME         1020402
#define TEST_PORT_STDLIB_STRCMP_SMALLER_SAME        1020403
#define TEST_PORT_STDLIB_STRCMP_BIGGER              1020404
#define TEST_PORT_STDLIB_STRCMP_SMALLER             1020405
#define TEST_PORT_STDLIB_STRNCMP                    1020500
#define TEST_PORT_STDLIB_STRNCMP_IDENTICAL          1020501
#define TEST_PORT_STDLIB_STRNCMP_LARGE_SIZE         1020502
#define TEST_PORT_STDLIB_STRNCMP_SAME_SUB           1020503
#define TEST_PORT_STDLIB_STRNCMP_BIGGER             1020504
#define TEST_PORT_STDLIB_STRNCMP_SMALLER            1020505
#define TEST_PORT_STDLIB_STRNCMP_EMTPY_NON_EMPTY    1020506
#define TEST_PORT_STDLIB_STRNCMP_EMTPY_NON_EMPTY_SECOND       1020507
#define TEST_PORT_STDLIB_STRNCMP_EMTPY              1020508
#define TEST_PORT_STDLIB_STRNCMP_ZERO_SIZE          1020509
#define TEST_PORT_STDLIB_STRLEN                     1020600
#define TEST_PORT_STDLIB_STRLEN_EMPTY               1020601
#define TEST_PORT_STDLIB_STRCPY                     1020700
#define TEST_PORT_STDLIB_STRCPY_EMPTY               1020701
#define TEST_PORT_STDLIB_STRLCPY                    1020800
#define TEST_PORT_STDLIB_STRLCPY_LESS               1020801
#define TEST_PORT_STDLIB_STRLCPY_MORE               1020802
#define TEST_PORT_STDLIB_SPRINTF                    1020900
#define TEST_PORT_STDLIB_SPRINTF_FORMAT             1020901
#define TEST_PORT_STDLIB_SNPRINTF                   1021000
#define TEST_PORT_STDLIB_SNPRINTF_FORMAT            1021001
#define TEST_PORT_STDLIB_SNPRINTF_ZERO              1021002
#define TEST_PORT_STDLIB_SNPRINTF_LESS              1021003

#define TEST_PORT_SYNC_DELAY_US                     1030500
#define TEST_PORT_SYNC_DELAY_MS                     1030600
#define TEST_PORT_SYNC_DELAY_MS_SHORT               1030601
#define TEST_PORT_SYNC_MSLEEP                       1030700
#define TEST_PORT_SYNC_MSLEEP_ZERO                  1030701
#define TEST_PORT_SYNC_THREAD_CREATE                1030100
#define TEST_PORT_SYNC_WAKEUP                       1030800
#define TEST_PORT_SYNC_WAKE_BEFORE_MSLEEP           1030803
#define TEST_PORT_SYNC_MUTEX                        1030200
#define TEST_PORT_SYNC_CRITICAL                     1030300

#define TEST_PORT_SYNC_TASK_SUITE                   1040000
#define TEST_PORT_SYNC_TASK_SCHEDULE                1040100
#define TEST_PORT_SYNC_TASK_SCHEDULE_AGAIN          1040101
#define TEST_PORT_SYNC_TASK_STOP                    1040102
#define TEST_PORT_SYNC_TASK_ONCE                    1040104
#define TEST_PORT_SYNC_TASK_SCHEDULE_ZERO           1040105
#define TEST_PORT_SYNC_TASK_STOP_RUNNING	    1040106
#define TEST_PORT_SYNC_TASK_INIT                    1040107
#define TEST_PORT_SYNC_TASK_UNINIT                  1040108

#define TEST_PORT_MEM_MALLOC                        1010100
#define TEST_PORT_MEM_MALLOC_MZERO                  1010101
#define TEST_PORT_MEM_MALLOC_LARGE                  1010102
#define TEST_PORT_MEM_MALLOC_RAND                   1010103
#define TEST_PORT_MEM_FREE                          1010200
#define TEST_PORT_MEM_DMA_ALLOC                     1010300
#define TEST_PORT_MEM_DMA_ALLOC_MZERO               1010301
#define TEST_PORT_MEM_DMA_ALLOC_LARGE               1010302
#define TEST_PORT_MEM_DMA_ALLOC_RAND                1010303
#define TEST_PORT_MEM_DMA_FREE                      1010400
#define TEST_PORT_MEM_DMA_ALLOC_DUMMY               1010501
#define TEST_PORT_MEM_DMA_ALLOC_REUSE               1010502
#define TEST_PORT_MEM_DMA_ALLOC_PAGE_BOUNDRY        1010503
#define TEST_PORT_MEM_DMA_ALLOC_ALIGN_64            1010504
#define TEST_PORT_MEM_DMA_ALLOC_ALIGN_1024          1010505
#define TEST_PORT_MEM_DMA_ALLOC_CACHABLE            1010506

#define TEST_PORT_SUITE                             1000000
#define TEST_PORT_STDLIB_SUITE                      1020000
#define TEST_PORT_SYNC_SUITE                        1030000
#define TEST_PORT_MEM_SUITE                         1010000

#define TEST_HCI_SUITE                              2000000
#define TEST_HCI_INIT_SUITE                         2010105
#define TEST_HCI_UNINIT_SUITE                       2010204
#define TEST_HCI_CONFIG_SUITE                       2020000
#define TEST_HCI_DATA_SUITE                         2030000

#define TEST_HCI_INIT_CONTROLLER_FIND               2010100
#define TEST_HCI_INIT_CONNECT_IRQ                   2010101
#define TEST_HCI_INIT_MEM_MAP                       2010102
#define TEST_HCI_INIT_MEM_CHECK                     2010103
#define TEST_HCI_INIT_CONTROLLER_INIT               2010104

#define TEST_HCI_UNINIT_DISCONNECT_IRQ              2010202
#define TEST_HCI_UNINIT_UNMAP_MEM                   2010201
#define TEST_HCI_UNINIT_CONTROLLER_UNINIT           2010200

#define TEST_HCI_CONFIG_PORT_CHANGE                 2020100
#define TEST_HCI_CONFIG_PORT_CHANGE_ALL             2020101
#define TEST_HCI_CONFIG_SET_ADDRESS                 2020200
#define TEST_HCI_CONFIG_GET_DESC_MAX_PACKET         2020300
#define TEST_HCI_CONFIG_GET_DESC_DEV_FULL           2020301
#define TEST_HCI_CONFIG_SET_CONFIG                  2020400
#define TEST_HCI_CONFIG_SET_INTERFACE               2020500

#define TEST_HCI_DATA_TRANSFER                      2030100
#define TEST_HCI_DATA_READ                          2030200
#define TEST_HCI_DATA_READ_MAX_PACKET               2030201
#define TEST_HCI_DATA_READ_MAX_TRANSFER             2030202
#define TEST_HCI_DATA_READ_SHORT                    2030203
#define TEST_HCI_DATA_READ_ODD                      2030204
#define TEST_HCI_DATA_WRITE                         2030300
#define TEST_HCI_DATA_WRITE_MAX_PACKET              2030301
#define TEST_HCI_DATA_WRITE_MAX_TRANSFER            2030302
#define TEST_HCI_DATA_WRITE_SHORT                   2030303
#define TEST_HCI_DATA_WRITE_ODD                     2030304

#define TEST_CORE_SUITE                             3000000
#define TEST_CORE_BULK_SUITE                        3020000
#define TEST_CORE_CTRL_SUITE                        3030000
#define TEST_CORE_INTR_SUITE                        3040000
#define TEST_CORE_ISOC_SUITE                        3050000

#define TEST_CORE_CONNECT                           3010100
#define TEST_CORE_DISCONNECT                        3010200
#define TEST_CORE_SET_TEST                          3010600
#define TEST_CORE_SET_TEST_BULK                     3010601
#define TEST_CORE_SET_TEST_INTR                     3010602
#define TEST_CORE_SET_TEST_ISOC                     3010603
#define TEST_CORE_BULK_TRANSFER_SUITE               3020100
#define TEST_CORE_BULK_TIMEOUT_SUITE                3020200
#define TEST_CORE_BULK_ABORT_SUITE                  3020300
#define TEST_CORE_BULK_DISCONNECT_SUITE             3020400
#define TEST_CORE_BULK_PARALLEL                     3020500
#define TEST_CORE_BULK_TRANSFER_PERFORMANCE_SUITE   3020600
#define TEST_CORE_BULK_TRANSFER                     3020109
#define TEST_CORE_BULK_TYPE                         3020110
#define TEST_CORE_BULK_TYPE_SUITE                   3020111
#define TEST_CORE_BULK_TRANSFER_READ_PACKET         3020101
#define TEST_CORE_BULK_TRANSFER_READ_SHORT_PACKET   3020102
#define TEST_CORE_BULK_TRANSFER_READ_LARGE          3020103
#define TEST_CORE_BULK_TRANSFER_READ_VERY_LARGE     3020104
#define TEST_CORE_BULK_TRANSFER_WRITE_PACKET        3020105
#define TEST_CORE_BULK_TRANSFER_WRITE_SHORT_PACKET  3020106
#define TEST_CORE_BULK_TRANSFER_WRITE_LARGE         3020107
#define TEST_CORE_BULK_TRANSFER_WRITE_VERY_LARGE    3020108
#define TEST_CORE_BULK_TIMEOUT_READ                 3020201
#define TEST_CORE_BULK_TIMEOUT_WRITE                3020202
#define TEST_CORE_BULK_ABORT                        3020301
#define TEST_CORE_BULK_ABORT_READ                   3020302
#define TEST_CORE_BULK_ABORT_WRITE                  3020303
#define TEST_CORE_BULK_DISCONNECT_READ              3020401
#define TEST_CORE_BULK_DISCONNECT_WRITE             3020402
#define TEST_CORE_BULK_TRANSFER_PERFORMANCE         3020601
#define TEST_CORE_BULK_TRANSFER_PERFORMANCE_READ    3020602
#define TEST_CORE_BULK_TRANSFER_PERFORMANCE_WRITE   3020603


#define TEST_CORE_CTRL_SIMPLE                       3030100
#define TEST_CORE_CTRL_DATA_IN                      3030200
#define TEST_CORE_CTRL_DATA_OUT                     3030300
#define TEST_CORE_CTRL_TIMEOUT                      3030400
#define TEST_CORE_CTRL_DISCONNECT                   3030600

#define TEST_CORE_INTR_TRANSFER                     3040100
#define TEST_CORE_INTR_NODATA_READ                  3040201
#define TEST_CORE_INTR_NODATA_WRITE                 3040202
#define TEST_CORE_INTR_DATA_READ                    3040301
#define TEST_CORE_INTR_DATA_WRITE                   3040302
#define TEST_CORE_INTR_INTERVAL_READ                3040401
#define TEST_CORE_INTR_INTERVAL_WRITE               3040402
#define TEST_CORE_INTR_DISCONNECT_SUITE             3040500
#define TEST_CORE_INTR_DISCONNECT                   3040503
#define TEST_CORE_INTR_DISCONNECT_READ              3040501
#define TEST_CORE_INTR_DISCONNECT_WRITE             3040502

#define TEST_CORE_ISOC_WRITE                        3050101
#define TEST_CORE_ISOC_READ                         3050102
#define TEST_CORE_ISOC_DISCONNECT_SUITE             3050200
#define TEST_CORE_ISOC_DISCONNECT_WRITE             3050201
#define TEST_CORE_ISOC_DISCONNECT_READ              3050202
#define TEST_CORE_ISOC_ABORT_READ                   3050301
#define TEST_CORE_ISOC_ABORT_WRITE                  3050302

#define TEST_JMS_SUITE                              4000000
#define TEST_JMS_ONE_DEVICE_TEST_SUITE              4000100
#define TEST_JMS_TWO_DEVICE_TEST_SUITE              4000101

#define TEST_JMS_CONNECT_DISCONNECT_SUITE           4010000
#define TEST_JMS_CONNECT_TEST                       4010100
#define TEST_JMS_DISCONNECT_TEST                    4010200

#define TEST_JMS_GET_DEVICE_INFO                    4020100
#define TEST_JMS_GET_SPEC_INFO                      4020101

#define TEST_JMS_TRANSFER_SUITE                     4030000
#define TEST_JMS_TRANSFER_BASIC_SUITE               4030100
#define TEST_JMS_TRANSFER_READ                      4030101
#define TEST_JMS_TRANSFER_WRITE                     4030102
#define TEST_JMS_TRANSFER_ASYNC                     4030103

#define TEST_JMS_TRANSFER_LARGE_BUF_SUITE           4030200
#define TEST_JMS_TRANSFER_LARGE_BUF_READ            4030201
#define TEST_JMS_TRANSFER_LARGE_BUF_WRITE           4030202

#define TEST_JMS_TRANSFER_OUTBOUND_SUITE            4030300
#define TEST_JMS_TRANSFER_OUTBOUND_OFFSET_SUITE     4030301
#define TEST_JMS_TRANSFER_OUTBOUND_OFFSET_READ      4030302
#define TEST_JMS_TRANSFER_OUTBOUND_OFFSET_WRITE     4030303

#define TEST_JMS_TRANSFER_OUTBOUND_OVERFLOW_SUITE   4030304
#define TEST_JMS_TRANSFER_OUTBOUND_OVERFLOW_READ    4030305
#define TEST_JMS_TRANSFER_OUTBOUND_OVERFLOW_WRITE   4030306

#define TEST_JMS_TRANSFER_PARALLEL                  4030400
#define TEST_JMS_TRANSFER_PARALLEL_PERFORMANCE      4030401

#define TEST_JMS_TRANSFER_PERFORMANCE_SUITE         4030500
#define TEST_JMS_TRANSFER_PERFORMANCE_READ          4030501
#define TEST_JMS_TRANSFER_PERFORMANCE_WRITE         4030502

#define TEST_UTIL_SUITE                             5010100
#define TEST_UTIL_DEVMON_SUITE                      5020100
#define TEST_UTIL_DEVMON_INIT                       5020101
#define TEST_UTIL_DEVMON_UNINIT                     5020102
#define TEST_UTIL_DEVMON_ATTACH                     5020103
#define TEST_UTIL_DEVMON_DETACH                     5020104
#define TEST_UTIL_DEVMON_NOATTACH                   5020105
#define TEST_UTIL_DEVMON_FORCE_DETACH               5020106
#define TEST_UTIL_DEVMON_INFO                       5020107

#define TEST_HID_SUITE                              6000000
#define TEST_HID_CONNECT_DISCONNECT_SUITE           6010001
#define TEST_HID_CONNECT_TEST                       6010101
#define TEST_HID_DISCONNECT_TEST                    6010201
#define TEST_HID_CONNECT_2_DEVICES_SUITE            6010300
#define TEST_HID_CONNECT_2_DEVICES                  6010301
#define TEST_HID_USAGE_SUITE                        6020000
#define TEST_HID_MOUSE_USAGE_SUITE                  6020010
#define TEST_HID_KEYBOARD_USAGE_SUITE               6020020
#define TEST_HID_USAGE_TEST                         6020021

#define TEST_TEST_SUITE                             9010100
#define TEST_TEST_SIMPLE                            9010200
#define TEST_TEST_BRAKET                            9010300
#define TEST_TEST_BRAKET_COMPLEX                    9010400
#define TEST_TEST_BRAKET_EMPTY                      9010500
#define TEST_TEST_PARAMS_NUM                        9010600
#define TEST_TEST_PARAMS_NEG                        9010700
#define TEST_TEST_PARAMS_HEX                        9010800

#define TEST_POWER_SUITE                            7000000
#define TEST_POWER_STARTUP                          7000001
#define TEST_POWER_ONE_MASS_SUITE                   7000100
#define TEST_POWER_ONE_MASS                         7000101
#define TEST_POWER_2HUB_2MASS_SUITE                 7000200
#define TEST_POWER_2HUB_2MASS_1                     7000201
#define TEST_POWER_2HUB_2MASS_2                     7000202
#define TEST_POWER_2HUB_2MASS_3                     7000203

#define TEST_CHECK_DATA_OUT_VALID                   8000000
#endif

