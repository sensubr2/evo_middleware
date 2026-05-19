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
validation, error handling for storage/client-config interactions, and the
passive-standby reboot reason restore and store helper functions.

Test Cases Summary
------------------

.. table::
   :widths: 10 72 30 8 12

   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | Test No. | Test Case Name                                                         | Test Scenario                              | Result | Type     |
   +==========+========================================================================+============================================+========+==========+
   | 1        | ``HDMI_CEC_Init_LoadsConfigFromStorage_positive``                      | Init loads storage + client config         | Pass   | Standard |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 2        | ``HDMI_CEC_Init_SecondReadFailsPreservesCachedValues_negative``        | Storage read fail path preserves cache     | Pass   | Standard |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 3        | ``ENGAPIHdmiCecGetters_NullPointerRejected_negative``                  | NULL pointer validation for both           | ERROR  | Standard |
   |          |                                                                        | CEC and OTP getter APIs                    |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 4        | ``ENGAPIHdmiCecGetters_ReturnCachedValues_positive``                   | Both getters return cached values          | OK     | Standard |
   |          |                                                                        | populated by Init                          |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 5        | ``ENGAPIHdmiCecEnablers_GetSettingsFails_negative``                    | NVRAM get failure for both CEC             | ERROR  | Standard |
   |          |                                                                        | and OTP enable APIs                        |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 6        | ``ENGAPIHdmiCecEnablers_SetSettingsFails_negative``                    | NVRAM set failure preserves cache          | ERROR  | Standard |
   |          |                                                                        | for both CEC and OTP APIs                  |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 7        | ``ENGAPIHdmiCecEnablers_UpdatesCacheOnSuccess_positive``               | Successful set updates cache for           | OK     | Standard |
   |          |                                                                        | both CEC and OTP enable APIs               |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 8        | ``HDMI_CEC_Init_CallsAPIHDMICECControl_positive``                      | Init calls APIHDMICECControl               | Pass   | Standard |
   |          |                                                                        | (HDMI_CEC_ENABLE) after NVRAM read         |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 9        | ``HDMI_CEC_Init_APIHDMICECControl_StorageFailSkipsAPI_negative``       | Storage fail skips APIHDMICECControl       | Pass   | Standard |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 10       | ``ENGAPIHdmiCecEnable_CallsAPIHDMICECControl_positive``                | Enable calls APIHDMICECControl             | OK     | Standard |
   |          |                                                                        | (HDMI_CEC_ENABLE) after NVRAM set          |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 11       | ``ENGAPIHdmiCecEnable_APIHDMICECControl_NvramSetFail_SkipsAPI_negative`` | NVRAM set fail skips APIHDMICECControl   | ERROR  | Standard |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 12       | ``ENGAPIHdmiCecOneTouchPlayEnable_CallsAPIHDMICECControl_positive``    | OTP enable calls APIHDMICECControl         | OK     | Standard |
   |          |                                                                        | (HDMI_CEC_ONE_TOUCH_ENABLE) after set      |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 13       | ``ENGAPIHdmiCecOneTouchPlayEnable_APIHDMICECControl_NvramSetFail_SkipsAPI_negative`` | OTP NVRAM set fail skips   | ERROR  | Standard |
   |          |                                                                        | APIHDMICECControl                          |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 14       | ``HDMI_CEC_Init_ResetsPeriodicRebootReasonToRegular_ForPassiveStandby_positive`` | Init resets passive-standby    | Pass   | Standard |
   |          |                                                                        | reboot reason to REGULAR via              |        |          |
   |          |                                                                        | HDMI_CEC_RestoreRebootReasonInNvram        |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 15       | ``HDMI_CEC_Init_PeriodicRebootInfoReadFails_SkipsReset_negative``      | STORAGE_API_GetPeriodicRebootInfo          | Pass   | Standard |
   |          |                                                                        | ERROR skips reset; HDMI CEC init           |        |          |
   |          |                                                                        | continues normally                         |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 16       | ``HDMI_CEC_Init_HdmiSettingsReadFails_PassiveStandbyReasonStillReset_positive`` | HDMI settings read fail does  | Pass   | Standard |
   |          |                                                                        | not prevent passive-standby reset          |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 17       | ``HDMI_CEC_Init_NonPassiveRebootReason_DoesNotPersistReset_negative``  | Non-passive reboot reason does not         | Pass   | Standard |
   |          |                                                                        | trigger STORAGE_API_PutPeriodicRebootInfo  |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 18       | ``HDMI_CEC_Init_ClientConfigReadFails_PeriodicPassiveResetStillPersisted_positive`` | CLIENT_GetHdmiCecConfig  | Pass   | Standard |
   |          |                                                                        | ERROR still allows passive-standby reset   |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 19       | ``HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithRegular_PassiveStandby_WritesRegular_positive`` | PASSIVE_STANDBY current; | OK     | Standard |
   |          |                                                                        | writes REGULAR to NVRAM                    |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 20       | ``HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithRegular_AlreadyRegular_SkipsPersist_negative`` | Already REGULAR; skips | OK     | Standard |
   |          |                                                                        | STORAGE_API_PutPeriodicRebootInfo          |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 21       | ``HDMI_CEC_UpdatePeriodicRebootReasonInNvram_ReadFails_ReturnsError_negative`` | STORAGE_API_GetPeriodicRebootInfo | ERROR  | Standard |
   |          |                                                                        | ERROR returned; no NVRAM write             |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 22       | ``HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithPassiveStandby_RegularCurrent_PersistsPassiveStandby_positive`` | REGULAR current; writes | OK     | Standard |
   |          |                                                                        | PASSIVE_STANDBY to NVRAM                   |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 23       | ``HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithPassiveStandby_GetFails_ReturnsError_negative`` | STORAGE_API_GetPeriodicRebootInfo | ERROR  | Standard |
   |          |                                                                        | ERROR; no NVRAM write                      |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 24       | ``HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithPassiveStandby_PutFails_ReturnsError_negative`` | STORAGE_API_PutPeriodicRebootInfo | ERROR  | Standard |
   |          |                                                                        | ERROR returned                             |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+
   | 25       | ``HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithPassiveStandby_AlreadyPassiveStandby_SkipsPersist_negative`` | Already PASSIVE_STANDBY; | OK     | Standard |
   |          |                                                                        | skips STORAGE_API_PutPeriodicRebootInfo    |        |          |
   +----------+------------------------------------------------------------------------+--------------------------------------------+--------+----------+

**Total Test Cases: 25**
