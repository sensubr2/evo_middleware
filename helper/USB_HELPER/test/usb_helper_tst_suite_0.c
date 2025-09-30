/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include "usb_helper_tst_common.h"
#include "nds/xusb.h"

static void usbHelperTest0_0(void);
static void usbHelperTest0_1(void);
static void usbHelperTest0_2(void);
static void usbHelperTest0_3(void);

static void usbHelperTest0_99(void);

static int usbHelperTestSuiteInit_0(void);
static int usbHelperTestSuiteCleanup_0(void);

static uint32_t numDevices = 0;

static const CU_TestInfo usbHelperTestSuiteTestsArray_0[] = {
	{ "[0.0] xusb_initialise", usbHelperTest0_0 },
	{ "[0.1] xusb_get_num_devices", usbHelperTest0_1 },
	{ "[0.2] xusb_device_info_by_num and xusb_device_info_by_name all devices", usbHelperTest0_2 },
	{ "[0.3] xusb_bind_driver and xusb_unbind_driver for specific device", usbHelperTest0_3 },

	{ "[0.99] xusb_terminate", usbHelperTest0_99 }
};

static void usbHelperTest0_0(void){
	CU_ASSERT_FATAL(xusb_initialise(5)==0);
}
static void usbHelperTest0_1(void){
	CU_ASSERT_FATAL(xusb_get_num_devices(&numDevices)==0);
	USBH_TST_INFO(("%d devices currently connected", numDevices));
}

static void usbHelperTest0_2(void){
	uint32_t i = 0;
	XUSBDeviceInfo usbDeviceInfo;
	XUSBDeviceInfo usbDeviceInfo_tmp;
	char deviceName[NDS_MAX_DEV_LENGTH];
	char deviceName_tmp[NDS_MAX_DEV_LENGTH];

	printf("\n");

	for (i=0; i<numDevices; ++i){
		usbDeviceInfo.device.length = NDS_MAX_DEV_LENGTH;
		usbDeviceInfo.device.name = deviceName;
		usbDeviceInfo_tmp.device.length = NDS_MAX_DEV_LENGTH;
		usbDeviceInfo_tmp.device.name = deviceName_tmp;

		CU_ASSERT_FATAL(xusb_device_info_by_num(i, &usbDeviceInfo)==0);
		CU_ASSERT_FATAL(xusb_device_info_by_name(&(usbDeviceInfo.device), &usbDeviceInfo_tmp)==0);

		/* check the two devices are the same */
        CU_ASSERT_FATAL(usbDeviceInfo.vendorId == usbDeviceInfo_tmp.vendorId);
		CU_ASSERT_FATAL(usbDeviceInfo.productId == usbDeviceInfo_tmp.productId);
		CU_ASSERT_FATAL(usbDeviceInfo.class == usbDeviceInfo_tmp.class);
		CU_ASSERT_FATAL(usbDeviceInfo.subClass == usbDeviceInfo_tmp.subClass);
		CU_ASSERT_FATAL(usbDeviceInfo.device.length == usbDeviceInfo_tmp.device.length);
		CU_ASSERT_FATAL(usbDeviceInfo.flags == usbDeviceInfo_tmp.flags);
		CU_ASSERT_FATAL(usbDeviceInfo.features == usbDeviceInfo_tmp.features);
		CU_ASSERT_FATAL(usbDeviceInfo.busSpeed == usbDeviceInfo_tmp.busSpeed);
		CU_ASSERT_FATAL(strncmp(usbDeviceInfo.serialNumber, usbDeviceInfo_tmp.serialNumber, 256)==0);
		CU_ASSERT_FATAL(strncmp(usbDeviceInfo.device.name, usbDeviceInfo_tmp.device.name, NDS_MAX_DEV_LENGTH)==0);

		USBH_TST_INFO(("device %d:", i));
		USBH_TST_INFO(("  vendorId[%d] productId[%d] class[%d] subClass[%d] protocol[%d]",
            usbDeviceInfo.vendorId, usbDeviceInfo.productId, usbDeviceInfo.class, usbDeviceInfo.subClass, usbDeviceInfo.protocol));
		USBH_TST_INFO(("  serialNumber[%s] device.name[%s] device.length[%d]",
			usbDeviceInfo.serialNumber, usbDeviceInfo.device.name, usbDeviceInfo.device.length));
		USBH_TST_INFO(("  flags[0x%x] features[0x%x] busSpeed[0x%x]", usbDeviceInfo.flags, usbDeviceInfo.features, usbDeviceInfo.busSpeed));
	}
}

static void usbHelperTest0_3(void){
	uint32_t i = 0;
	XUSBDeviceInfo usbDeviceInfo;
	char deviceName[NDS_MAX_DEV_LENGTH];
	char input[64];
	int isBind = 0;

	do {
		printf("\nPlease enter device number [0-%d]: ", numDevices-1);
		gets(input);
		i = atoi(input);

		printf("\nPlease enter 1 for binding 0 for unbinding: ");
		gets(input);
		isBind = atoi(input);

		usbDeviceInfo.device.length = NDS_MAX_DEV_LENGTH;
		usbDeviceInfo.device.name = deviceName;
		CU_ASSERT_FATAL(xusb_device_info_by_num(i, &usbDeviceInfo)==0);
		if (isBind){
			CU_ASSERT_FATAL(xusb_bind_driver(&(usbDeviceInfo.device))==0);
		}
		else {
			CU_ASSERT_FATAL(xusb_unbind_driver(&(usbDeviceInfo.device))==0);
		}
		printf("\nEnter 1 to bind/unbind another one: ");
		gets(input);
		isBind = atoi(input);
	}
	while (isBind==1);
}

static void usbHelperTest0_99(void){
	xusb_terminate();
}




static int usbHelperTestSuiteInit_0(void){
	return 0; /* SUCCESS */
}
static int usbHelperTestSuiteCleanup_0(void){
	return 0; /* SUCCESS */
}

void USB_HELPER_TEST_addSuite_0(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, usbHelperTestSuiteInit_0, usbHelperTestSuiteCleanup_0); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(usbHelperTestSuiteTestsArray_0)/sizeof(usbHelperTestSuiteTestsArray_0[0])); i++){
            CU_add_test(pSuite, usbHelperTestSuiteTestsArray_0[i].pName, usbHelperTestSuiteTestsArray_0[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, usbHelperTestSuiteTestsArray_0[testNumber].pName, usbHelperTestSuiteTestsArray_0[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}
