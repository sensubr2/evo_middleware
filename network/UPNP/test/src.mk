COMPONENT_C_FILES :=\
    SCD_Process_main.c \
	test_upnp_API.c \
	test_upnp_private_API.c \
	gcov_compliance.c \
	fifo_helper.c \
	use_case_2/client_helper.c \
	use_case_2/device_helper.c \
	use_case_2/use_case_2_main.c \
	stubbed_tests/use_case_w_dummy_server.c \
	stubbed_tests/use_case_w_dummy_client.c	

#include all the C files for the MISRA check (developped by NDS)
COMPONENT_LINT_C_FILES := $(COMPONENT_C_FILES)

