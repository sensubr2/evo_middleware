#!/bin/sh

include makefile


# printBuildTYpe is used to store libraries information
# which will be necessary at link time
# For each library to be linked (ie part of COMPONENT_SOURCE_LIBRARIES)
# we need to determine:
# NDS_BUILD_TYPE_lib: (debug, release, release_dbg)
#	NDS_BUILD_TYPE if set
#   or NDS_BUILD_TYPE_lib if set
#   or NDS_BUILD_TYPE_DEFAULT
# NDS_LINK_TYPE_lib: (shared, or by default static)


define	printBuildType
	if [ ! -z "$(NDS_BUILD_TYPE)" ];\
	then\
		echo "NDS_BUILD_TYPE_$(1) := $(NDS_BUILD_TYPE)";\
	elif [ ! -z "$(NDS_BUILD_TYPE_$(1))" ];\
	then\
		echo "NDS_BUILD_TYPE_$(1) := $(NDS_BUILD_TYPE_$(1))";\
	else\
		echo "NDS_BUILD_TYPE_$(1) := $(NDS_BUILD_TYPE_DEFAULT)";\
	fi;\
	shared_comp=`echo $(PROJECT_SHARED_LIBS)| sed -r "s|.*($(1)).*|\1|"`;\
	platform_shared_comp=`echo $(PLATFORM_SHARED_LIBS)| sed -r "s|.*($(1)).*|\1|"`;\
	if [ "X$(NDS_LINK_TYPE_$(2))" == "Xshared" ];\
	then\
		if [ "X$(1)" == "X$(2)" ] || [ "X$(NDS_LINK_TYPE_$(1))" == "Xshared" ] || [  "X$(1)" == "X$$shared_comp" ] || [  "X$(1)" == "X$$platform_shared_comp" ];\
		then\
			echo "PLATFORM_LIB_SUFFIX_$(1) := $(PLATFORM_LIB_DYN_SUFFIX)";\
			echo "NDS_LINK_TYPE_$(1) := $(NDS_LINK_TYPE_$(1))";\
			echo "LIBRARY_DYN_OUTDIR_$(1) := dyn";\
		else\
			echo "LIBRARY_DYN_OUTDIR_$(1) := dyn";\
			echo "PLATFORM_LIB_SUFFIX_$(1) := $(PLATFORM_LIB_SUFFIX)";\
		fi;\
	elif [ "X$(NDS_LINK_TYPE_$(1))" == "Xshared" ] || [  "X$(1)" == "X$$shared_comp" ] || [  "X$(1)" == "X$$platform_shared_comp" ];\
	then\
		echo "PLATFORM_LIB_SUFFIX_$(1) := $(PLATFORM_LIB_DYN_SUFFIX)";\
		echo "NDS_LINK_TYPE_$(1) := $(NDS_LINK_TYPE_$(1))";\
		echo "LIBRARY_DYN_OUTDIR_$(1) := dyn";\
	else\
		echo "PLATFORM_LIB_SUFFIX_$(1) := $(PLATFORM_LIB_SUFFIX)";\
	fi
endef

define	printBuildOpt
	if [ ! -z "$(NDS_BUILD_TYPE)" ];\
	then\
		echo "NDS_BUILD_TYPE_$(1) := $(NDS_BUILD_TYPE)";\
	elif [ ! -z "$(NDS_BUILD_TYPE_$(1))" ];\
	then\
		echo "NDS_BUILD_TYPE_$(1) := $(NDS_BUILD_TYPE_$(1))";\
	else\
		echo "NDS_BUILD_TYPE_$(1) := $(NDS_BUILD_TYPE_DEFAULT)";\
	fi;\
	echo "NDS_GCOV_$(1) := $(NDS_GCOV_$(1))";\
	echo "NDS_OPROF_$(1) := $(NDS_OPROF_$(1))";\
	echo "NDS_WATCH_MEM_$(1) := $(NDS_WATCH_MEM_$(1))";\
	echo "NDS_LINT_$(1) := $(NDS_LINT_$(1))"
endef

define printLog
	@if [ "X$(NDS_NOWAR)" != "XYES" ];\
	then\
		echo SUBMAKE : NDS_BUILD_ROOT = $(NDS_BUILD_ROOT) ;\
		echo SUBMAKE : NDS_PLATFORM = $(NDS_PLATFORM) ;\
		echo SUBMAKE : NDS_PLATFORM_ENDIAN = $(NDS_PLATFORM_ENDIAN) ;\
		echo SUBMAKE : COMPONENT_SOURCE_LIBRARIES = $(COMPONENT_SOURCE_LIBRARIES) ;\
		echo SUBMAKE : NDS_BUILD_TYPE = $(NDS_BUILD_TYPE) ;\
		echo SUBMAKE : NDS_BUILD_TYPE_DEFAULT = $(NDS_BUILD_TYPE_DEFAULT) ;\
		echo SUBMAKE : NDS_LINK_TYPE = $(NDS_LINK_TYPE) ;\
	fi
endef

get_link_options::
	$(call printLog)
	@subname=$(DESTMKFILE);\
	mkdir -p `dirname $$subname`;\
	{\
		$(call printBuildType,$(COMPONENT_NAME),$(COMPONENT_NAME));\
		if [ ! -z "$(strip $(word 1,$(COMPONENT_SOURCE_LIBRARIES)))" ];\
		then\
			true;$(foreach comp,$(wordlist 1,100,$(COMPONENT_SOURCE_LIBRARIES)),$(call printBuildType,$(comp),$(COMPONENT_NAME));)\
		fi;\
	} >$$subname
	@subname=$(DESTMKFILE);\
	{\
		if [ ! -z "$(strip $(word 101,$(COMPONENT_SOURCE_LIBRARIES)))" ];\
		then\
			true;$(foreach comp,$(wordlist 101,200,$(COMPONENT_SOURCE_LIBRARIES)),$(call printBuildType,$(comp),$(COMPONENT_NAME));)\
		fi;\
	} >>$$subname
	@subname=$(DESTMKFILE);\
	{\
		if [ ! -z "$(strip $(word 201,$(COMPONENT_SOURCE_LIBRARIES)))" ];\
		then\
			true;$(foreach comp,$(wordlist 201,300,$(COMPONENT_SOURCE_LIBRARIES)),$(call printBuildType,$(comp),$(COMPONENT_NAME));)\
		fi;\
	} >>$$subname
	@subname=$(DESTMKFILE);\
	{\
		if [ ! -z "$(strip $(word 301,$(COMPONENT_SOURCE_LIBRARIES)))" ];\
		then\
			true;$(foreach comp,$(wordlist 301,500,$(COMPONENT_SOURCE_LIBRARIES)),$(call printBuildType,$(comp),$(COMPONENT_NAME));)\
		fi;\
	} >>$$subname
	@subname=$(DESTMKFILE);\
	{\
		if [ "$(strip $(words $(COMPONENT_SOURCE_LIBRARIES)))" -gt "500" ];\
		then\
			true;\
			echo "*************************************************************";\
			echo "** ERROR: COMPONENT_SOURCE_LIBRARIES are more than 500 ******";\
			echo "**        Contact BUILD_TOOLS CO to fix get_options.mk ******";\
			echo "*************************************************************";\
		fi;\
	} 

get_sublib_options::
	$(call printLog)
	@subname=$(DESTMKFILE);\
	 mkdir -p `dirname $$subname`;\
	 mkdir -p `dirname $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_PROJECT)`;\
	 {\
		echo "PARENT COMPONENT = $(COMPONENT_NAME)";\
		for comp in $(COMPONENT_SOURCE_LIBRARIES);\
		do\
			echo "    $$comp";\
		done; \
		echo; } >>$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_PROJECT)_sublibraries_options.mk ;\
	 {\
		echo "# PARENT COMPONENT = $(COMPONENT_NAME)";\
		echo "# SUBLIBRARIES = $(LIBRARIES_SOURCE_LIBRARIES)";\
		echo;\
		echo "ifneq ($$""(ADD_CC_OPTIONS_$(COMPONENT_NAME)),NO)";\
		echo "COMPONENT_CC_INHERITABLE_DEFINES+=$(COMPONENT_CC_INHERITABLE_DEFINES)";\
		echo "COMPONENT_CC_INHERITABLE_OPTIONS_ADD+=$(COMPONENT_CC_INHERITABLE_OPTIONS_ADD)";\
		echo "COMPONENT_CC_INHERITABLE_OPTIONS_REMOVE+=$(COMPONENT_CC_INHERITABLE_OPTIONS_REMOVE)";\
		echo "COMPONENT_CC_DEFINES+=$(COMPONENT_CC_INHERITABLE_DEFINES)";\
		echo "COMPONENT_CC_OPTIONS_ADD+=$(COMPONENT_CC_INHERITABLE_OPTIONS_ADD)";\
		echo "COMPONENT_CC_OPTIONS_REMOVE+=$(COMPONENT_CC_INHERITABLE_OPTIONS_REMOVE)";\
		echo "endif";\
		echo;\
		echo "NDS_CODE_ORIGIN:=$(NDS_CODE_ORIGIN)";\
		echo "COMPONENT_LINT_CONFIG:=$(COMPONENT_LINT_CONFIG)";\
		echo "GLOBAL_DEFINES:=$(GLOBAL_DEFINES)";\
		for comp in $(COMPONENT_SHARED_SUBLIBS);\
		do\
			echo "NDS_LINK_TYPE_$$comp := shared";\
			echo "PLATFORM_LIB_SUFFIX_$$comp := $(PLATFORM_LIB_DYN_SUFFIX)";\
			echo "LIBRARY_DYN_OUTDIR_$$comp := dyn";\
		done;\
		for comp in $(LIBRARIES_SOURCE_LIBRARIES);\
		do\
			echo "NDS_BUILD_TYPE_$$comp:=$(NDS_BUILD_TYPE_$(COMPONENT_NAME))";\
			shared_comp=`echo $(COMPONENT_SHARED_SUBLIBS)| sed -r "s/.*($$comp).*/\1/"`;\
			if [ "X$(NDS_LINK_TYPE_$(COMPONENT_NAME))" == "Xshared" ] || [ "X$(NDS_LIB_TYPE_$(COMPONENT_NAME))" == "Xshared" ];\
			then\
				if [  "X$$comp" != "X$$shared_comp" ];\
				then\
					echo "NDS_LIB_TYPE_$$comp := shared";\
					echo "PLATFORM_LIB_SUFFIX_$$comp := $(PLATFORM_LIB_SUFFIX)";\
					echo "LIBRARY_DYN_OUTDIR_$$comp := dyn";\
					echo "#1 X$$shared_comp";\
				else\
					echo "#X$$shared_comp";\
				fi;\
			elif [  "X$$comp" != "X$$shared_comp" ];\
			then\
				echo "NDS_LIB_TYPE_$$comp := ";\
				echo "PLATFORM_LIB_SUFFIX_$$comp := $(PLATFORM_LIB_SUFFIX)";\
			fi;\
			echo "NDS_GCOV_$$comp:=$(NDS_GCOV_$(COMPONENT_NAME))";\
			echo "NDS_OPROF_$$comp:=$(NDS_OPROF_$(COMPONENT_NAME))";\
			echo "NDS_WATCH_MEM_$$comp:=$(NDS_WATCH_MEM_$(COMPONENT_NAME))";\
			echo "NDS_LINT_$$comp:=$(NDS_LINT_$(COMPONENT_NAME))";\
		done; \
		for comp in $(LIBRARIES_PREBUILT_LIBRARIES_REL);\
		do\
			echo "NDS_BUILD_TYPE_$$comp:=$(NDS_BUILD_TYPE_$(COMPONENT_NAME))";\
		done; \
		} >$$subname ;\
		$(foreach comp,$(LIBRARIES_SOURCE_LIBRARIES),mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/$(LIBRARIES_DIR_$(comp));	cp $$subname $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/$(LIBRARIES_DIR_$(comp))/sublib_options.mk;)true


get_nosublib_options::
	$(call printLog)
	@subname=$(DESTMKFILE);\
	 mkdir -p `dirname $$subname`;\
	 mkdir -p `dirname $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_PROJECT)`;\
	 {\
		echo "PARENT COMPONENT = $(COMPONENT_NAME)";\
		for comp in $(COMPONENT_SOURCE_LIBRARIES);\
		do\
			echo "    $$comp";\
		done; \
		echo; } >>$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_PROJECT)_sublibraries_options.mk ;\
	 {\
		echo "# PARENT COMPONENT = $(COMPONENT_NAME)";\
		echo "# SUBLIBRARIES = $(LIBRARIES_SOURCE_LIBRARIES)";\
		echo;\
		echo "ifneq ($$""(ADD_CC_OPTIONS_$(COMPONENT_NAME)),NO)";\
		echo "COMPONENT_CC_INHERITABLE_DEFINES+=$(COMPONENT_CC_INHERITABLE_DEFINES)";\
		echo "COMPONENT_CC_INHERITABLE_OPTIONS_ADD+=$(COMPONENT_CC_INHERITABLE_OPTIONS_ADD)";\
		echo "COMPONENT_CC_INHERITABLE_OPTIONS_REMOVE+=$(COMPONENT_CC_INHERITABLE_OPTIONS_REMOVE)";\
		echo "COMPONENT_CC_DEFINES+=$(COMPONENT_CC_INHERITABLE_DEFINES)";\
		echo "COMPONENT_CC_OPTIONS_ADD+=$(COMPONENT_CC_INHERITABLE_OPTIONS_ADD)";\
		echo "COMPONENT_CC_OPTIONS_REMOVE+=$(COMPONENT_CC_INHERITABLE_OPTIONS_REMOVE)";\
		echo "endif";\
		echo;\
		echo "NDS_CODE_ORIGIN:=$(NDS_CODE_ORIGIN)";\
		$(foreach comp,$(LIBRARIES_SOURCE_LIBRARIES),$(call printBuildOpt,$(comp));)\
		$(foreach comp,$(LIBRARIES_PREBUILT_LIBRARIES_REL),$(call printBuildOpt,$(comp));)\
	} >$$subname ;\
		$(foreach comp,$(LIBRARIES_SOURCE_LIBRARIES),mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/$(LIBRARIES_DIR_$(comp));	cp $$subname $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/$(LIBRARIES_DIR_$(comp))/sublib_options.mk;)true
