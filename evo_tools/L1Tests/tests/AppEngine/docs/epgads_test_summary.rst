EPG Ads Test Cases Summary
==========================

Component Under Test
--------------------

This test suite covers the following component:

- **Component:** AppEngine
- **Module:** EPG Ads (epgads.c)
- **Location:** engine/AppEngine/code/epgads.c

Test Suite Overview
-------------------

This test suite validates the EPG Ads module, which manages ad acquisition,
display, and persistence for the Electronic Program Guide. The module provides
APIs for starting ad acquisition, retrieving ad assets, handling ad events,
displaying splash screens, and managing ad-related callbacks.

Test Cases Summary
------------------

.. table::
   :widths: 10 50 30 8 12

   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | Test No. | Test Case Name                                   | Test Scenario                         | Result | Type        |
   +==========+==================================================+=======================================+========+=============+
   | 1        | ``ENGAPIEPGADSRegisterAdAcquistionHandler_``     | Register valid acquisition handler    | Pass   | Standard    |
   |          | ``ValidHandlerTestPositive``                     | callback                              |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 2        | ``ENGAPIEPGADSRegisterAdAcquistionHandler_``     | Register NULL acquisition handler     | Pass   | Standard    |
   |          | ``NullHandlerTestNegative``                      | callback                              |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 3        | ``ENGAPIEPGADSRegisterAutoAdHandler_``           | Register valid auto ad handler        | Pass   | Standard    |
   |          | ``ValidHandlerTestPositive``                     | callback                              |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 4        | ``ENGAPIEPGADSRegisterAutoAdHandler_``           | Register NULL auto ad handler         | Pass   | Standard    |
   |          | ``NullHandlerTestNegative``                      | callback                              |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 5        | ``ENGAPIEPGADSStartAdAcquisition_``              | Start ad acquisition when             | ERROR  | Standard    |
   |          | ``ClientGetAdAppInfoFailsTestNegative``          | CLIENT_GetAdAppInfo fails             |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 6        | ``ENGAPIEPGADSStartAdAcquisition_``              | Start ad acquisition when             | ERROR  | Standard    |
   |          | ``DLAPIStartFailsTestNegative``                  | DLAPIStartAdAcquisition fails         |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 7        | ``ENGAPIEPGADSStartAdAcquisition_``              | Start ad acquisition success path     | OK     | Standard    |
   |          | ``SuccessTestPositive``                          |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 8        | ``ENGAPIEPGADSGetAdAsset_``                      | Get ad asset with NULL pointer        | ERROR  | Standard    |
   |          | ``NullAssetPointerTestNegative``                 |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 9        | ``ENGAPIEPGADSGetAdAsset_``                      | Get ad asset when DLAPIGetAdAsset     | ERROR  | Standard    |
   |          | ``DLAPIGetAdAssetFailsTestNegative``             | fails                                 |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 10       | ``ENGAPIEPGADSGetAdAsset_``                      | Get ad asset success path             | OK     | Standard    |
   |          | ``SuccessTestPositive``                          |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 11       | ``ENGAPIEPGADSGetNumOfAdAssets_``                | Get number of ad assets with valid    | Count  | Standard    |
   |          | ``ValidZoneIdTestPositive``                      | zone ID                               |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 12       | ``ENGAPIEPGADSGetNumOfAdAssets_``                | Get number of ad assets when none     | 0      | Standard    |
   |          | ``ZeroAssetsTestPositive``                       | exist                                 |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 13       | ``ENGAPIEPGADSGetNumOfAdAssets_``                | Get number of ad assets with invalid  | 0      | Standard    |
   |          | ``InvalidZoneIdTestNegative``                    | zone ID                               |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 14       | ``ENGAPIEPGADSGetAdAssetList_``                  | Get ad asset list with NULL list      | ERROR  | Standard    |
   |          | ``NullAssetListTestNegative``                    | pointer                               |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 15       | ``ENGAPIEPGADSGetAdAssetList_``                  | Get ad asset list with NULL           | ERROR  | Standard    |
   |          | ``NullAdAssetInfoTestNegative``                  | ad_asset_info                         |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 16       | ``ENGAPIEPGADSGetAdAssetList_``                  | Get ad asset list when                | ERROR  | Standard    |
   |          | ``DLAPIGetAssetListFailsTestNegative``           | DLAPIGetAdAssetList fails             |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 17       | ``ENGAPIEPGADSGetAdAssetList_``                  | Get ad asset list success path        | OK     | Standard    |
   |          | ``SuccessTestPositive``                          |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 18       | ``ENGAPIEPGADSStartAdPersistence_``              | Start ad persistence when DLAPI       | ERROR  | Standard    |
   |          | ``DLAPIFailsTestNegative``                       | fails                                 |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 19       | ``ENGAPIEPGADSStartAdPersistence_``              | Start ad persistence success path     | OK     | Standard    |
   |          | ``SuccessTestPositive``                          |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 20       | ``ENGAPIEPGADSInitializeAdManager_``             | Initialize ad manager normal          | Pass   | Standard    |
   |          | ``NormalExecutionTestPositive``                  | execution                             |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 21       | ``ENGAPIEPGADSGetAdAssetByAssetID_``             | Get ad asset by ID with NULL pointer  | ERROR  | Standard    |
   |          | ``NullAssetPointerTestNegative``                 |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 22       | ``ENGAPIEPGADSGetAdAssetByAssetID_``             | Get ad asset by ID when DLAPI fails   | ERROR  | Standard    |
   |          | ``DLAPIFailsTestNegative``                       |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 23       | ``ENGAPIEPGADSGetAdAssetByAssetID_``             | Get ad asset by ID success path       | OK     | Standard    |
   |          | ``SuccessTestPositive``                          |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 24       | ``ENGAPIEPGADSGetAdAssetByAssetID_``             | Get ad asset by ID with zero asset    | ERROR  | Standard    |
   |          | ``ZeroAssetIdTestNegative``                      | ID                                    |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 25       | ``ENGAPIEPGADSSetAdDisplayStatus_``              | Set ad display status when DLAPI      | ERROR  | Standard    |
   |          | ``DLAPIFailsTestNegative``                       | fails                                 |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 26       | ``ENGAPIEPGADSSetAdDisplayStatus_``              | Set ad display status success path    | OK     | Standard    |
   |          | ``SuccessTestPositive``                          |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 27       | ``ENGAPIEPGADSSetAdDisplayStatus_``              | Set ad display status with zero       | OK     | Standard    |
   |          | ``StatusZeroTestPositive``                       | status value                          |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 28       | ``EPGADS_HandleStandBy_``                        | Handle standby with STANDBY_MODE      | Pass   | Standard    |
   |          | ``StandbyModeTestPositive``                      |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 29       | ``EPGADS_HandleStandBy_``                        | Handle standby with ACTIVE_MODE       | Pass   | Standard    |
   |          | ``ActiveModeTestNegative``                       |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 30       | ``EPGADS_Handler_``                              | Event handler with NULL payload       | ERROR  | Standard    |
   |          | ``NullPayloadTestNegative``                      |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 31       | ``EPGADS_Handler_``                              | Acquisition event with no callback    | ERROR  | Standard    |
   |          | ``AcquisitionEventNoCallbackTestNegative``       | registered                            |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 32       | ``EPGADS_Handler_``                              | Acquisition event with callback       | OK     | Standard    |
   |          | ``AcquisitionEventWithCallbackTestPositive``     | registered                            |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 33       | ``EPGADS_Handler_``                              | Ad event with no callback registered  | ERROR  | Standard    |
   |          | ``AdEventNoCallbackTestNegative``                |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 34       | ``EPGADS_Handler_``                              | Ad event with callback registered     | OK     | Standard    |
   |          | ``AdEventWithCallbackTestPositive``              |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 35       | ``EPGADS_Handler_``                              | Event handler with unknown event      | ERROR  | Standard    |
   |          | ``UnknownEventTestNegative``                     |                                       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 36       | ``ENGAPIEPGADSDisplaySplashScreen_``             | Display splash screen with invalid    | ERROR  | Standard    |
   |          | ``InvalidZoneIdTestNegative``                    | zone ID                               |        | (Conditional)|
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 37       | ``ENGAPIEPGADSDisplaySplashScreen_``             | Display splash screen when            | ERROR  | Standard    |
   |          | ``GetAdAssetFailsTestNegative``                  | GetAdAsset fails                      |        | (Conditional)|
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 38       | ``ENGAPIEPGADSDisplaySplashScreen_``             | Display splash screen when file open  | ERROR  | Standard    |
   |          | ``FileOpenFailsTestNegative``                    | fails                                 |        | (Conditional)|
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 39       | ``ENGAPIEPGADSDisplaySplashScreen_``             | Display splash screen when get        | ERROR  | Standard    |
   |          | ``GetAttributesFailsTestNegative``               | attributes fails                      |        | (Conditional)|
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 40       | ``ENGAPIEPGADSDisplaySplashScreen_``             | Display splash screen when malloc     | OK     | Standard    |
   |          | ``MallocFailsTestNegative``                      | fails                                 |        | (Conditional)|
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 41       | ``ENGAPIEPGADSDisplaySplashScreen_``             | Display splash screen when read data  | ERROR  | Standard    |
   |          | ``ReadDataFailsTestNegative``                    | fails                                 |        | (Conditional)|
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 42       | ``ENGAPIEPGADSDisplaySplashScreen_``             | Display splash screen when draw       | ERROR  | Standard    |
   |          | ``DrawFailsTestNegative``                        | fails                                 |        | (Conditional)|
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 43       | ``ENGAPIEPGADSDisplaySplashScreen_``             | Display splash screen success path    | OK     | Standard    |
   |          | ``SuccessTestPositive``                          |                                       |        | (Conditional)|
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 44       | ``EPGADS_HandleResolutionChange_``               | Handle resolution change with HD      | Pass   | Standard    |
   |          | ``WithHDAssetTypeTestPositive``                  | asset type                            |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 45       | ``EPGADS_HandleResolutionChange_``               | Handle resolution change with SD      | Pass   | Standard    |
   |          | ``WithSDAssetTypeTestPositive``                  | asset type                            |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 46       | ``EPGADS_HandleResolutionChange_``               | Handle resolution change with 4K      | Pass   | Standard    |
   |          | ``With4KAssetTypeTestPositive``                  | asset type                            |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 47       | ``EPGADS_HandleResolutionChange_``               | Handle resolution change with invalid | Pass   | Standard    |
   |          | ``WithInvalidAssetTypeTestNegative``             | asset type (no DL notification)       |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 48       | ``EPGADS_HandleResolutionChange_``               | Handle resolution change with         | Pass   | Standard    |
   |          | ``MultipleResolutionChangesTestPositive``        | multiple successive calls              |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+
   | 49       | ``EPGADS_HandleResolutionChange_``               | Handle resolution change with SD_HD   | Pass   | Standard    |
   |          | ``WithSDHDAssetTypeTestPositive``                | combined asset type                   |        |             |
   +----------+--------------------------------------------------+---------------------------------------+--------+-------------+

**Total Test Cases: 49 (41 standard + 8 conditional on FEATURE_NGBH_SUPPORT)**
