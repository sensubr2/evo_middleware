# Conviva C-SDK Sensor Integration

## Conviva Client Library

The Conviva Client Library is a portable, pure C library used to
integrate Conviva with media applications on a variety of devices.

This Library supports reporting of both Experience Insights and App Insights.

Follow these instructions to integrate the C-based Conviva Stream and App sensor into your platform.

## Build the Conviva Library

To setup the target toolchain and the compiler options, change the `make.conf`

```shell
ifeq ($(UNAME), Linux)
CC = gcc
COMMON_CFLAGS =  -Wall -Werror -Wextra -Wformat-truncation=2
DEBUG_CFLAGS =  -g -O0
BUILD_CFLAGS =  -O2
endif
ifeq ($(UNAME), Darwin)
CC = clang
COMMON_CFLAGS =  -Weverything -Wno-cast-qual
COMMON_CFLAGS += -Wno-padded
DEBUG_CFLAGS =  -g -O0
BUILD_CFLAGS =  -O2
endif
```

To build the Conviva Library on the target platform, do the following:

```shell
~/REPO/conviva-c-sdk> make clean all
```

Makefiles are verified on Ubuntu and Mac OS X.

## Install Conviva Library

Include the Conviva library built to your application, inside your application `makefile`:

```shell
CFLAGS  += -I../../src/include -I../../src/lib
LDFLAGS += -L../../build/lib -lccl
```

Include the following header required for integration:

```C
#include "ccl.h"
#include "session.h"
```

Initialise the Conviva C Client object by calling `ccl_init` API by providing `customer_key, platform_interface`, and `settings` parameters:

```C
int ccl_init (const char *customer_key, const ccl_platform_t *platform_interface, const ccl_settings_t *settings);
```

 - `customer_key`: String to identify specific customer account. Different keys shall be used for development / debug versus production environment.
 - `platform_interface`: Your implementation of `ccl_platform_t` for your device.
 - `settings`: Custom settings of type `ccl_settings_t` for the library.

## Start App Tracker

Include the following header required for integration:

```C
#include "app_tracker.h"
```

To start the Conviva ECO tracker, call the start tracker API:

```C
int cat_start_tracker(char* app_name, char* user_id);
```

 - `app_name`: application name, mandatory input
 - `user_id`: user identifier/name (if available during start tracker)


```C
char *name = (void *) mem_alloc(CCL_MAX_APP_NAME_LENGTH);
char *user_id = (void *) mem_alloc(CCL_MAX_USER_ID_LENGTH);
snprintf(app_name, CCL_MAX_APP_NAME_LENGTH,"%s", "your_application_name_of_choice"); // mandatory field
snprintf(user_id, CCL_MAX_USER_ID_LENGTH,"%s", "logged_in_user_id_or_device_id");
cat_start_tracker(app_name, user_id);
```

## Set User ID

This C-SDK library allows you to set the user id of applications by calling `cat_set_user_id` after tracker creation.

```C
char *user_id;
user_id = strdup("Enter your UserID Here");
cat_set_user_id(user_id);
free(user_id);
```

## Report Custom Events

This C-SDK library allows you to track custom App events of specific to your applications by calling `cat_send_custom_event`:

```C
ccl_dictionary_t *dic = ccl_dictionary_create();
ccl_dictionary_put (dic, "key1", "value1");
ccl_dictionary_put (dic, "key2", "value2");
cat_send_custom_event ("CustomEvent1", dic);
ccl_dictionary_destroy (dic);
```

Note : Order is not guaranteed for dictioanry entries.
## Report Screen View

This C-SDK library allows you to track screen view events of your applications by calling `cat_track_screen_view` when app insights enabled:

```C
cat_track_screen_view("Home Screen", "HOME_SCREEN_TYPE");
```


## Report Network Requests

This C-SDK library allows you to track network request events of your applications by calling `cat_track_network_request` when app insights enabled:

```C
cat_network_request_info_t nw_info;
// mandatory input 
memset(&nw_info, 0, sizeof(cat_network_request_info_t));
strcpy(nw_info.target_url, "test_url.com");
// mnadatory field
strcpy(nw_info.method, "post");
// mandatory fields - valid timestamps in milliseconds
nw_info.request_timestamp = 1729745074745;
nw_info.response_timestamp = 1729745074740;
// response status code – 0 will takes place if no valid value is set.
nw_info.response_code = 200;

cat_track_network_request(&nw_info);
```


## Platform dependencies

The core part of the Conviva Client Library is POSIX-compliant and can
be ported to most systems without changes. As part of the integration,
some basic system utilities must be provided through ccl_platform_t:

 - System time access.
 - System timers.
 - Network access over HTTP/S.
 - Mutex for thread safety.
 - Pseudorandom number generation.
 - System storage read/write access.