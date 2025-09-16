/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/** @mainpage Device manager Testing Plan

      @author Igor Sloutsker
      @version 1.0.0
      @date 23/05/2010

    @section Document Information & Copyright

        Document Title: XTV: Device manager Test plan  @n
        Document Number:     @n
        Release date:   @n
        Owner: Igor Sloutsker  @n
        Writer: Igor Sloutsker   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n
        © NDS Limited 2007. All rights reserved. @n@n

        This file and the information contained in it is confidential and the property 
	   of NDS Limited. The technologies herein may be the subject of patents 
	   pending and granted or other similar protection. This document must not be 
	   used for commercial purposes other than your own internal discussions, nor 
	   copied, disclosed, reproduced, stored in a retrieval stem, or transmitted in 
	   any form or by any means (electronic, mechanical, photocopying, recording, 
	    or otherwise), or otherwise used, whether in whole or in part except in 
	    accordance with the prior written agreement of NDS Limited. NDS Limited 
         reserves the right to request the return of this document at any time and any 
         copies thereto. NDS Limited standard terms and conditions apply unless 
         specific supply terms have been mutually agreed in writing.

  @section References
  list of documents and other reference sources containing information that may be 
  essential to understanding topics in this document. @n

  - <a HREF="http://doogle:90/Download.aspx?ObjectID=!V3!ILDMPRODUCTION1!C!D$182947!D">  XTV-DSN-1058 STB Device Manager Design Specification </a>

  @section Introduction
    This document came to describe the Device manager testing plan. @n
	The Device manager testing is done using cunit. 

	Types of the tests, which will run, depend on the project defines defined in the ccflags. 
	The Device manager common tests will run in any configuration.
	The XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK or XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY define is required to run 
	Shrek project tests as well as for DVR Lite project tests. The DVR Lite project tests require the 
	XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER flag defined as well to run. The old device manager wrapper tests 
	will run only if the XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER flag is defines in the ccflags. The part of 
	the DVR Lite project tests, which includes test of the devices white list feature, will run only if the 
	XTVSER_FEATURE_DEVICES_WHITE_LIST flag is defined in the ccflags.

	All of the test suites can include error conditions tests, which can be enabled or disabled by a flag bCheckErrors
	supplied to the function, which add the particular suite. This settings requires disabling XDEBUG aborts by using
	XDEBUG_CONFIG_DISABLE_ABORT define. Otherwise the error conditions can cause assertions.
	All the tests require standalone run of XDEBUG and logs output to the serial port.
	
	The test are built to compile and link in the NWNP enviroment with GMS_IN_COMPONENT_MODE flag defined. To compile 
	the tests the following build command should be run from cygwin:

	<i>./scripts/cunit.sh debug nwnp deviceman orchid DT=_d2s_only</i>

	The resulting executable file (xdevman_process.exe) will be created in the build_artifacts folder under build_root.
	The actual path is: build_root_comp\build_artifacts\orchid\debug\nwnp\processes\xdevman. 
	
	Before start tests run the CUNIT XSL-files should be copied to the same directory. To run the test, execute 
	xdevman_process.exe files. 
	
	Upon test completion the tests results can be found in the XDevman-Results.xml file in the same directory. 
	The XDevman-Listing.xml file contains list of tests, which were executed by the xdevman_process.exe file.

	@n 
*/


#ifndef XDEVMAN_TEST_DESCRIPTION_H
#define XDEVMAN_TEST_DESCRIPTION_H

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/**
  @defgroup TODO_TEST ToDo Tests
   @brief Device manager todo tests.
 */

/*****************************************************************************\
  \XDEVAMN_COMMON_TESTS
\*****************************************************************************/
/**
  @defgroup XDEVAMN_COMMON_TESTS [1] Device manager common tests 
   @brief todo add brief.
 */

/** @addtogroup XDEVAMN_COMMON_TESTS */
/* @{ */
#define XDEVMAN_INIT_TEST		"XDEVMAN initialization test" /*!< @brief XDevman component initialization test*/
#define XDEVMAN_ADD_ALL_DEVICES_NATIVE_USER_TEST	"XDEVMAN Add all type native user" /*!< @brief In this test a new native user is added to monitor all types of the devices. The native users receive the information about states changes through supplied callback. */
#define XDEVMAN_ADD_INTERNAL_DISK_ONLY_USER_TEST	"XDEVMAN Add internal disk type user" /*!< @brief In this test a new non-native user is added to monitor changes of internal disks. The non-native users receive the information abot state changes through XClient notifications. */
#define XDEVMAN_REMOVE_USERS_TEST	"XDEVMAN Remove users" /*!< @brief In this tests both native and non-native users are removed */
#define XDEVMAN_TERM_TEST	"XDEVMAN termination test" /*!< @brief XDevman component termination test */

	/** @addtogroup TODO_TEST */	/* @{ */
	#define	XDEVMAN_COMMON_ERROR_CONDITIONS_TESTS	"XDEVMAN common error conditions tests" /*!< @brief TODO Tests will check the behavior of common device manager functions in the case the invalid parameters are supplied or illegal calls are made  */
	/* @} */

/* @} */

/*****************************************************************************\
  \XDEVAMN_DEVICEMAN_WRAPPER_TESTS
\*****************************************************************************/

/**
  @defgroup XDEVAMN_DEVICEMAN_WRAPPER_TESTS [2] Old device manager wrapper tests
   @brief Device manager wrapper tests are responsible to tests behavior of the old 
   device manager wrapper, which should simulate the behavior of old device manager.
   It is related to projects without old device manager code like DVR Lite project.
 */

/** @addtogroup XDEVAMN_DEVICEMAN_WRAPPER_TESTS */
/* @{ */
#define XDEVMAN_DEVICEMAN_WRAPPER_INIT_TEST	"DEVICEMAN WRAPPER initialization test"		/*!< @brief The old device manager wrapper initialization test.*/
#define XDEVMAN_DEVICEMAN_WRAPPER_ADD_ALL_DEVICES_CLIENT_TEST	"DEVICEMAN Add all devices type client"		/*!< @brief In this test a new native client(user) is added to monitor devices of all types. The native clients(users) receive the information about states changes through supplied callback. */
#define	XDEVMAN_DEVICEMAN_WRAPPER_ADD_INTERNAL_DISK_CLIENT_TEST	"DEVICEMAN Add internal disk type client"		/*!< @brief In this test a new non-native client(user) is added to monitor changes of internal disks. The non-native clients(users) receive the information abot state changes through XClient notifications. */
#define	XDEVMAN_DEVICEMAN_WRAPPER_ADD_ALL_DEVICES_CLIENT_DEF_FUNC_TEST	"DEVICEMAN Add all devices type client with default notify function"	/*!< @brief In this test a new native client(user) is added to monitor devices of all types. The information about states changes will be received through a default callback function. The client does not supply a specific callback. */
#define	XDEVMAN_DEVICEMAN_WRAPPER_DEVICE_CONNECTION_TEST	"DEVICEMAN connection normal"	/*!< @brief A new device is connected without any errors. <b> NOTE: </b> The test will run only if connection manager exists. */
#define	XDEVMAN_DEVICEMAN_WRAPPER_API_CHECK_AFTER_CONNECTION_TEST	"DEVICEMAN connection normal, APIs check"	/*!< @brief The test checks the external APIs behavior after device connection. <b> NOTE </b>: The test will run only if connection manager exists. */
#define	XDEVMAN_DEVICEMAN_WRAPPER_ADD_DEVICE_DISCONNECTION_TEST	"DEVICEMAN disconnection normal"	/*!< @brief The connected device is disconnected without errors. <b> NOTE </b>: The test will run only if connection manager exists. */
#define	XDEVMAN_DEVICEMAN_WRAPPER_DEVICE_WITH_FOREIGN_FORMAT_CONNECTION_TEST	"DEVICEMAN connection foreign format device"	/*!< @brief A new disk with a foregn format is connected. <b> NOTE </b>: The test will run only if connection manager exists.*/
#define	XDEVMAN_DEVICEMAN_WRAPPER_DEVICE_WITH_FOREIGN_FORMAT_DISCONNECTION_TEST	"DEVICEMAN disconnection foreign format device"	/*!< @brief The connected disk with foreign disk format is disconnected. <b> NOTE </b>: The test will run only if connection manager exists.*/
#define	XDEVMAN_DEVICEMAN_WRAPPER_DEVICE_CONNECTION_REFORMAT_TEST	"DEVICEMAN connection reformat device"	/*!< @brief A new disk is connected and reformatting is invoked for the disk. <b> NOTE </b>: The test will run only if connection manager exists.*/
#define	XDEVMAN_DEVICEMAN_WRAPPER_DEVICE_DISCONNECTION_AFTER_REFORMAT_TEST	"DEVICEMAN disconnection after reformat device"	/*!< @brief The reformatted disk is disconnected. <b> NOTE </b>: The test will run only if connection manager exists.*/
#define	XDEVMAN_DEVICEMAN_WRAPPER_WAIT_DEVCIE_TEST	"DEVICEMAN connection, wait for device until format finished"	/*!< @brief A new device is connected and format started. An external client requests the disk and waits for it until the foramt is finished. <b> NOTE </b>: The test will run only if connection manager exists.*/
#define	XDEVMAN_DEVICEMAN_WRAPPER_DISCONNECT_AFTER_WAIT_DEVICE_TEST	"DEVICEMAN disconnection after wait for device device"	/*!< @brief The connected device is deisconnected. <b> NOTE </b>: The test will run only if connection manager exists.*/
#define	XDEVMAN_DEVICEMAN_WRAPPER_UNREGISTER_CLIENTS_TEST	"DEVICEMAN unregister clients"	/*!< @brief Unregisters all added clients. */
#define	XDEVMAN_DEVICEMAN_WRAPPER_TERM_TEST	"DEVICEMAN WRAPPER termination test"	/*!< @brief The old device manager wrapper termination test. */

	/** @addtogroup TODO_TEST */	/* @{ */
	#define	DEVMAN_DEVICEMAN_WRAPPER_ERROR_CONDITIONS_TESTS	"DEVICEMAN WRAPPER error conditions tests" /*!< @brief TODO Tests will check the behavior of device manager wrapper in the case the invalid parameters are supplied or illegal calls are made  */
	/* @} */

/* @} */

/*****************************************************************************\
  \XDEVMAN_DVRLITE_TESTS
\*****************************************************************************/

/**
  @defgroup XDEVMAN_DVRLITE_TESTS [3] DVR Lite tests
   @brief Tests for DVR Lite project functionality. <b>NOTE:</b> All of the tests can run only if the connection manager exists.
 */

/** @addtogroup XDEVMAN_DVRLITE_TESTS */
/* @{ */
#define XDEVMAN_CONNECT_TEST	"XDEVMAN Connect Flash USB device" /*!< @brief A new USB key device is connected. */
#define XDEVMAN_DISCONNECT_TEST	"XDEVMAN Disconnect Flash USB device" /*!< @brief The USB key device is disconnected. */
#define	XDEVMAN_CONNECT_FORMAT_TEST	"XDEVMAN Connect Flash USB device, Format succesful" /*!< @brief A new USB key device is connected. It is formatted after the connection. */
#define	XDEVMAN_DISCONNECT_AFTER_FORMAT_TEST	"XDEVMAN Disconnect Flash USB device after Format" /*!< @brief The formatted USB key device is disconnected. */
#define	XDEVMAN_CONNECT_USE_DEVICE_TEST	"XDEVMAN Connect Flash USB device, request it" /*!< @brief A new USB key device is connected. Request and release the device by external user. */
#define	XDEVMAN_DISCONNECT_USED_DEVICE_TEST	"XDEVMAN Disconnect Flash USB device after disk usage" /*!< @brief The USB key device is disconnected. */
#define	XDEVMAN_CONNECT_WAIT_FORMAT_TEST	"XDEVMAN Connect Flash USB device Wait for device after format" /*!< @brief A new USB key device is connected. It is formatted after the connection. An external user requests the device and waits until format is finished */
#define	XDEVMAN_DISCONNECT_AFTER_WAIT_TEST	"XDEVMAN Disconnect Flash USB device, after wait for device" /*!< @brief The USB key device is disconnected. */
#define	XDEVMAN_CONNECT_CHECK_API_TEST	"XDEVMAN Connect Flash USB device, check physical device API" /*!< @brief A new USB key device is connected. The right behavior of physical device API is checked. */
#define	XDEVMAN_DISCONNECT_AFTER_API_CHECK_TEST	"XDEVMAN Disconnect Flash USB device, after check physical device API" /*!< @brief The USB key device is disconnected. */
#define	XDEVMAN_CONNECT_RUN_DISCONNECT_TEST	"XDEVMAN Connect Flash USB device, Run disconnect process" /*!< @brief A new USB key device is connected. After work with the device a orderly disconnection is requested. */
#define	XDEVMAN_DISCONNECT_AFTER_DISCONNECT_PROCESS_TEST	"XDEVMAN Disconnect Flash USB device, after disconnect processing" /*!< @brief The USB key device is orderly disconnected. */
#define	XDEVMAN_CONNECT_FORBID_CONNECTION_TEST	"XDEVMAN Connect Flash USB device, Forbid device connection" /*!< @brief A new USB key device is connected. The device connection is borbidden by white list check.<b>NOTE:</b> The test will run only if XTVSER_FEATURE_DEVICES_WHITE_LIST feature is ON. */
#define	XDEVMAN_DISCONNECT_AFTER_COONECTION_FORBID_TEST	"XDEVMAN Disconnect Flash USB device, after Forbid device connection" /*!< @brief The USB key device is disconnected. <b>NOTE:</b> The test will run only if XTVSER_FEATURE_DEVICES_WHITE_LIST feature is ON. */
#define	XDEVMAN_CONNECT_DISCONNECT_TEST	"XDEVMAN Connect Flash USB device, Disconnect before permission" /*!< @brief The USB key device is connected and immediately disconnected before a permission is received from White list. <b>NOTE:</b> The test will run only if XTVSER_FEATURE_DEVICES_WHITE_LIST feature is ON. */
#define	XDEVMAN_CONNECT_BIND_ERROR_TEST	"XDEVMAN Connect Flash USB device, Bind error" /*!< @brief A new USB key device is connected. An error returned by XTVFS_Bind function. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_DISCONNECT_AFTER_BIND_ERROR_TEST	"XDEVMAN Disconnect Flash USB device after bind error" /*!< @brief The USB key device is disconnected after XTVFS_Bind error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_CONNECT_MOUNT_ERROR_TEST	"XDEVMAN Connect Flash USB device, Mount error" /*!< @brief A new USB key device is connected. An error returned by XTVFS_Mount function. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_DISCONNECT_AFTER_MOUNT_ERROR_TEST	"XDEVMAN Disconnect Flash USB device after mount error" /*!< @brief The USB key device is disconnected after XTVFS_Mount error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_CONNECT_READ_LABEL_ERROR_TEST	"XDEVMAN Connect Flash USB device, Read label error" /*!< @brief A new USB key device is connected. An error returned by XTVFS_GetPartitionLabel function. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_DISCONNECT_AFTER_READ_LABEL_ERROR_TEST	"XDEVMAN Disconnect Flash USB device after Read label error" /*!< @brief The USB key device is disconnected after XTVFS_GetPartitionLabel error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_CONNECT_READ_DATA_ERROR_TEST	"XDEVMAN Connect Flash USB device, Read data error" /*!< @brief A new USB key device is connected. An error occured during reading device specific information from xdevman.cfg file. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_DISCONNECT_AFTER_READ_DATA_ERROR_TEST	"XDEVMAN Disconnect Flash USB device after Read data error" /*!< @brief The USB key device is disconnected after configuration read error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_CONNECT_FORMAT_ERROR_TEST	"XDEVMAN Connect Flash USB device, Format error" /*!< @brief A new USB key device is connected. An error returned by XTVFS_Format/XTVFS_FormatEx function. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_DISCONNECT_AFTER_FORMAT_ERROR_TEST	"XDEVMAN Disconnect Flash USB device after Format error" /*!< @brief The USB key device is disconnected after XTVFS_Format/XTVFS_FormatEx error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_CONNECT_NORMAL_TEST	"XDEVMAN Connect Flash USB device normal" /*!< @brief A new USB key device is connected. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_DISCONNECT_DISK_EXTRACTED_TEST	"XDEVMAN Disconnect Flash USB device, disk extracted" /*!< @brief The USB key device is unorderly disconnected. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_CONNECT_INVALID_PARAMS_TEST	"XDEVMAN Connect Flash USB device, invalid parameters supplied" /*!< @brief A new USB key device is connected. The invalid parameters are supplied to the API functions. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
#define	XDEVMAN_DISCONNECT_INVALID_PARAMS_TEST	"XDEVMAN Disconnect Flash USB device, invalid parameters supplied" /*!< @brief The USB key device is disconnected. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/
/* @} */


/*****************************************************************************\
  \XDEVMAN_SHREK_TESTS
\*****************************************************************************/

/**
  @defgroup XDEVMAN_SHREK_TESTS [4] Shrek project tests
   @brief Shrek project tests to test the flash memory device and its functionality.
 */

/** @addtogroup XDEVMAN_SHREK_TESTS */
/* @{ */
#define XDEVMAN_SHREK_DEVICE_NORMAL_ACTIVATION_TEST	 "XDEVMAN Flash device detected, normal activation"	/*!< @brief A new device normal activation sequence. */	
#define XDEVMAN_SHREK_DEVICE_INFO_TEST	 "XDEVMAN Device info test"	/*!< @brief Checks the information received for the connected devices. */	
#define XDEVMAN_SHREK_DEVICE_SEARCH_TEST	 "XDEVMAN Search device test"	/*!< @brief Searches a device by supplied search criterias. */	
#define XDEVMAN_SHREK_DEVICE_DISCONNECT_TEST	 "XDEVMAN Flash device disconnect normal"	/*!< @brief Device disconnection/deactivation. */	
#define XDEVMAN_SHREK_DEVICE_FORMAT_TEST	 "XDEVMAN Flash device Foreign format, format device, wait for device"	/*!< @brief A new device is recognized. It has foreign format. The format is requested. An external client requests for the device and waits for format completion. */	
#define XDEVMAN_SHREK_DEVICE_DISCONNECT_AFTER_FORMAT_TEST	 "XDEVMAN Flash device disconnect after format"	/*!< @brief Device disconnection/deactivation after format. */	
#define XDEVMAN_SHREK_DEVICE_FORMAT_NO_DEFAUTL_TEST	 "XDEVMAN Flash device Foreign format, format device without set defaults, wait for device"	/*!< @brief A new device is recognized. It has foreign format. The format is requested without setting deafult values. An external client requests for the device and waits for format completion. */	
#define XDEVMAN_SHREK_DEVICE_DISCONNECT_AFTER_FORMAT_NO_DEFAULT_TEST	 "XDEVMAN Flash device disconnect after format without set defaults"	/*!< @brief Device disconnection/deactivation after format. */	
#define XDEVMAN_SHREK_CONNECT_BIND_ERROR_TEST	 "XDEVMAN Flash device XTVFS_Bind error returned"	/*!< @brief A new device is connected. An error is returned by XTVFS_Bind function. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/	
#define XDEVMAN_SHREK_DISCONNECT_AFTER_BIND_ERROR_TEST	 "XDEVMAN Flash device disconnect after Bind error"	/*!< @brief Device disconnection after XTVFS_Bind error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/	
#define XDEVMAN_SHREK_CONNECT_MOUNT_ERROR_TEST	 "XDEVMAN Flash device XTVFS_Mount error returned"	/*!< @brief A new device is connected. An error is returned by XTVFS_Mount function. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/	
#define XDEVMAN_SHREK_DISCONNECT_AFTER_MOUNT_ERROR_TEST	 "XDEVMAN Flash device disconnect after Mount error"	/*!< @brief Device disconnection after XTVFS_Mount error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/	
#define XDEVMAN_SHREK_CONNECT_READ_LABEL_ERROR_TEST	 "XDEVMAN Flash device Read label error returned"	/*!< @brief A new device is connected. An error is returned by XTVFS_GetPartitionLabel function. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/	
#define XDEVMAN_SHREK_DISCONNECT_AFTER_READ_LABEL_ERROR_TEST	 "XDEVMAN Flash device disconnect after Read label error"	/*!< @brief Device disconnection after XTVFS_GetPartitionLabel error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/	
#define XDEVMAN_SHREK_CONNECT_READ_DATA_ERROR_TEST	 "XDEVMAN Flash device Read data error returned"	/*!< @brief A new device is connected. An error occured during reading device specific information from xdevman.cfg file. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/	
#define XDEVMAN_SHREK_DISCONNECT_AFTER_READ_DATA_ERROR_TEST	 "XDEVMAN Flash device disconnect after Read data error"	/*!< @brief Device disconnection after configuration read error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/	
#define XDEVMAN_SHREK_CONNECT_FORMAT_ERROR_TEST	 "XDEVMAN Flash device Format error returned"	/*!< @brief A new device is connected. Format for the device started, but the XTVFS_Format/XTVFS_FormatEx function returned error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/	
#define XDEVMAN_SHREK_DISCONNECT_AFTER_FORMAT_ERROR_TEST	 "XDEVMAN Flash device disconnect after Format error"	/*!< @brief Device disconnection after XTVFS_Format/XTVFS_FormatEx error. <b>NOTE:</b> The test will run only if error conditions tests are included into test suite.*/	

/* @} */

#endif /* XDEVMAN_TEST_DESCRIPTION_H */

