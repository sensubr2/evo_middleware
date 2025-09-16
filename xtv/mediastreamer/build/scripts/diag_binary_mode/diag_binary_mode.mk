# This makefile is made to handle all the targets and specific actions to perform when
# NDS_DIAG_BINARY mode is set to YES on the make command line

DIAG_BINARY:=diag_binary
DIAG_CC_HOOK:=diag_cc_hook
DIAG_HIDDEN_PATH:=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/.diag
DIAG_BINARY_PATH:=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/diag_binary
DIAG_LOG_TABLE:=$(DIAG_BINARY_PATH)/log_table.diag

DIAG_PROCESSES:=$(notdir $(wildcard $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/unstripped_processes/*))

# First remove the old existing diag_binary and .diag directories if they exist
#$(call $(COMMANDS_RMDIR) $(DIAG_BINARY_PATH))
#$(call $(COMMANDS_RMDIR) $(DIAG_HIDDEN_PATH))

# Define the hook target
# This target is run before the components builds
#
# Define the diag_binary target
# This should be run after all libraries are built, but before the final link
# Hence the process is to: 
# Remove the processes
# Create the diag_table.log
# Create the diag_binary_md5.c file and generate the associated .o file
# Create all the processes with the diag_binary_md5.o symbols
.PHONY: diag_cc_hook
.PHONY: diag_binary

ifneq (,$(wildcard $(NDS_ROOT)/components/system_libraries/diag/src/log/src/diag_log_sign.c))
diag_cc_hook: $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/diag_cc_hook
diag_binary: remove_process $(DIAG_LOG_TABLE) md5sum_binary rebuild_local_components make_string_table
else
diag_cc_hook: $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/diag_cc_hook $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/.diag/$(NDS_BUILD_TYPE_DEFAULT)/diag_binary_md5.o
diag_binary: $(DIAG_LOG_TABLE)
endif

$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/diag_cc_hook:
	make --directory $(NDS_ROOT)/components/system_libraries/diag/src/tools/hook

$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/.diag/$(NDS_BUILD_TYPE_DEFAULT)/diag_binary_md5.o:
	@mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/.diag/$(NDS_BUILD_TYPE_DEFAULT)
	@touch $@

.PHONY: remove_process
remove_process:
	@echo "Removing processes before creating the log_table.diag"
	@for i in $(DIAG_PROCESSES);\
	do\
		echo Removing $$i;\
		find $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN) -name $$i -type f | xargs rm;\
	done

.PHONY: $(DIAG_LOG_TABLE)
$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/diag_binary/log_table.diag:
	@$(DIAG_HIDDEN_PATH)/make_diag_table.sh $@
	@echo log_table.diag created

.PHONY: md5sum_binary
md5sum_binary:
	@rm -rf $(DIAG_HIDDEN_PATH)/makefile
	@echo "static const char *md5[] ={" > $(DIAG_HIDDEN_PATH)/diag_binary_md5.c;
	@if test -f $(DIAG_BINARY_PATH)/log_table.diag;\
	then\
		log_table_md5=`md5sum $(DIAG_BINARY_PATH)/log_table.diag | cut -d " " -f 1`;\
		echo "\"$$log_table_md5\"," >> $(DIAG_HIDDEN_PATH)/diag_binary_md5.c;\
	fi;
	@if test -f $(DIAG_BINARY_PATH)/diag_file_id_table.txt;\
	then\
		diag_file_id_table_md5=`md5sum $(DIAG_BINARY_PATH)/diag_file_id_table.txt | cut -d " " -f 1`;\
		echo "\"$$diag_file_id_table_md5\"," >> $(DIAG_HIDDEN_PATH)/diag_binary_md5.c;\
	fi;
	@echo  "0};">> $(DIAG_HIDDEN_PATH)/diag_binary_md5.c;
	@echo "void DIAG_LOG_BINARY_GetSignatures(unsigned char *numOfSign, char **signArray);" >> $(DIAG_HIDDEN_PATH)/diag_binary_md5.c;
	@echo -e 'void DIAG_LOG_BINARY_GetSignatures(unsigned char *numOfSign, char **signArray)\n{'>> $(DIAG_HIDDEN_PATH)/diag_binary_md5.c;
	@echo -e '\t *numOfSign = sizeof(md5) / sizeof(char *) - 1;'>> $(DIAG_HIDDEN_PATH)/diag_binary_md5.c;
	@echo -e '\t *signArray = (char *)md5;'>> $(DIAG_HIDDEN_PATH)/diag_binary_md5.c;
	@echo "}" >> $(DIAG_HIDDEN_PATH)/diag_binary_md5.c;

	@echo "Generating diag_binary_md5.o makefile"
	@echo "COMPONENT_NAME:=diag_binary_md5" >> $(DIAG_HIDDEN_PATH)/makefile
	@echo "include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk" >> $(DIAG_HIDDEN_PATH)/makefile
	@echo "COMPONENT_C_FILES := diag_binary_md5.c" >> $(DIAG_HIDDEN_PATH)/makefile
	@echo "LIBRARIES_DIR_diag_binary_md5 := ../.diag" >> $(DIAG_HIDDEN_PATH)/makefile
	@echo "include $(NDS_ROOT)/library.mk" >> $(DIAG_HIDDEN_PATH)/makefile

.PHONY:  make_string_table
make_string_table:rebuild_local_components
	-$(DIAG_HIDDEN_PATH)/make_string_table.sh


# Copying .diag/* files is a workaround until DAIG and COMMON_MAKEFILES synchornize their baselines for using the correct path
.PHONY: rebuild_local_components
rebuild_local_components:
	@$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(DIAG_HIDDEN_PATH) $(MAKE_ARGS)
	@cp $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_DEFAULT)/.diag/* $(DIAG_HIDDEN_PATH)/$(NDS_BUILD_TYPE_DEFAULT)
	@for i in $(LOCAL_COMPONENTS);\
	do\
		echo Linking $$i with the DIAG_BINARY MD5SUM symbols;\
		$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(NDS_ROOT)/components/$$i $(MAKE_ARGS) DIAG_BINARY_MD5:=YES;\
	done
