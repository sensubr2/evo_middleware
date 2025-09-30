
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdarg.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/wait.h>

#include "CUnit.h"
#include "CUError.h"
#include "TestDB.h"
#include "Basic.h"
#include "Console.h"
#include "Automated.h"

#include "usb_helper_tst_suite_0.h"

#define ALL_SUITE_TESTS (-1)

/* loging macros */
#define USBH_TST_INFO(fmt) \
	do { \
		printf("USB_HELPER_TEST: %s: ", __FUNCTION__); \
		printf fmt; \
		printf ("\n"); \
	} while(0)
