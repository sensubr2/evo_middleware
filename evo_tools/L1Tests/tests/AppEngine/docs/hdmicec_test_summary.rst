HDMI CEC Test Cases Summary
===========================

Component Under Test
--------------------

- **Component:** AppEngine
- **Module:** HDMI CEC (hdmicec.c)
- **Location:** engine/AppEngine/code/hdmicec.c

Test Suite Overview
-------------------

This test suite covers HDMI CEC module initialization, persisted settings
synchronization, getter/setter API behavior, NVRAM update flows, NULL pointer
validation, and error handling for storage/client-config interactions.

Test Cases Summary
------------------

.. table::
   :widths: 10 64 30 8 12

   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | Test No. | Test Case Name                                                 | Test Scenario                      | Result | Type     |
   +==========+================================================================+====================================+========+==========+
   | 1        | ``HDMI_CEC_Init_LoadsConfigFromStorage_positive``              | Init loads storage + client config | Pass   | Standard |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | 2        | ``HDMI_CEC_Init_SecondReadFailsPreservesCachedValues_negative`` | Storage read fail path             | Pass   | Standard |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | 3        | ``ENGAPIHdmiCecGetters_NullPointerRejected_negative``          | NULL pointer validation for both   | ERROR  | Standard |
   |          |                                                                | CEC and OTP getter APIs            |        |          |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | 4        | ``ENGAPIHdmiCecGetters_ReturnCachedValues_positive``           | Both getters return cached values  | OK     | Standard |
   |          |                                                                | populated by Init                  |        |          |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | 5        | ``ENGAPIHdmiCecEnablers_GetSettingsFails_negative``            | NVRAM get failure for both CEC     | ERROR  | Standard |
   |          |                                                                | and OTP enable APIs                |        |          |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | 6        | ``ENGAPIHdmiCecEnablers_SetSettingsFails_negative``            | NVRAM set failure preserves cache  | ERROR  | Standard |
   |          |                                                                | for both CEC and OTP APIs          |        |          |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | 7        | ``ENGAPIHdmiCecEnablers_UpdatesCacheOnSuccess_positive``       | Successful set updates cache for   | OK     | Standard |
   |          |                                                                | both CEC and OTP enable APIs       |        |          |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | 8        | ``HDMI_CEC_Init_CallsAPIHDMICECControl_positive``             | Init calls APIHDMICECControl       | Pass   | Standard |
   |          |                                                                | (HDMI_CEC_ENABLE) after NVRAM read |        |          |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | 9        | ``HDMI_CEC_Init_APIHDMICECControl_StorageFailSkipsAPI_negative`` | Storage fail skips               | Pass   | Standard |
   |          |                                                                | APIHDMICECControl call             |        |          |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | 10       | ``ENGAPIHdmiCecEnable_CallsAPIHDMICECControl_positive``        | Enable calls APIHDMICECControl     | OK     | Standard |
   |          |                                                                | (HDMI_CEC_ENABLE) after NVRAM set  |        |          |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+
   | 11       | ``ENGAPIHdmiCecEnable_APIHDMICECControl_NvramSetFail_SkipsAPI_negative`` | NVRAM set fail skips  | ERROR  | Standard |
   |          |                                                                | APIHDMICECControl call             |        |          |
   +----------+----------------------------------------------------------------+------------------------------------+--------+----------+

**Total Test Cases: 11**
