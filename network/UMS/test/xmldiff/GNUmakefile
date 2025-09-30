# Simple makefile to build and test xmldiff on host.
#
# This does not use or depend on the NDS makefiles
#
# The ixml library is compiled locally

CC:=gcc

EXES:=xmldiff dump_ixml
LIBS:=ixml

TEST_DIR:=../../build/projects/fusion2_scm/fs/NDS/res/suite_04

ixml_SRC:=../ixml/src/ixattr.c ../ixml/src/ixdocument.c ../ixml/src/ixelement.c \
	../ixml/src/ixixml.c ../ixml/src/ixixmlmembuf.c ../ixml/src/ixixmlparser.c \
        ../ixml/src/ixnamedNodeMap.c ../ixml/src/ixnode.c ../ixml/src/ixnodeList.c
ixml_DEFS:=
ixml_INC:=../ixml/inc

xmldiff_SRC:=xmldiff.c
xmldiff_LIBS:=libixml.a
xmldiff_DEFS:=BUILD_EXE
xmldiff_INC:=inc ../ixml/inc
xmldiff_CHECKS:=test_diff_ok \
	test_node_order test_node_extra test_node_missing test_node_value \
	test_node_value_esc \
	test_attr_missing test_attr_name test_attr_value test_attr_extra \
	test_mult_attr test_attr_order \
	test_esc_node_order test_esc_node_invalid test_esc_node_value

dump_ixml_SRC:=dump_ixml.c
dump_ixml_LIBS:=libixml.a
dump_ixml_DEFS:=BUILD_EXE
dump_ixml_INC:=../ixml/inc

.PHONY:=all check clean clean_obj $(xmldiff_CHECKS)

define diff_same
	./xmldiff $(filter-out xmldiff,$+) $(DIFF_OPTS)
endef

# If the diff is expected to fail, we expect a non zero exit code.
# We need to ensure make gets an exit code of 0 on differences.
define diff_not_same
	./xmldiff $(filter-out xmldiff,$+) $(DIFF_OPTS); [ $$? -ne 0 ]
endef

# Template to generate rules to build a library
#
# I'm not sure why the implicit rules won't build the library. I have
# to explicitly include the commands.
define library
$1_OBJ:=$$($1_SRC:.c=.o)
lib$1.a:CPPFLAGS+=$$(patsubst %,-D%,$$($1_DEFS)) $$(patsubst %,-I%,$$($1_INC))
lib$1.a: $$($1_OBJ)
	$(AR) $(ARFLAGS) $$@ $$^
endef

# Template to generate rules to build an executable
define exec
$1_OBJ:=$$($1_SRC:.c=.o)
$1:CPPFLAGS+=$$(patsubst %,-D%,$$($1_DEFS)) $$(patsubst %,-I%,$$($1_INC))
$1: $$($1_OBJS) $$($1_LIBS)
endef

define rm_objs
clean_obj::
	$$(RM) $$($1_OBJ)
endef

all: $(EXES)

clean: clean_obj
	$(RM) $(EXES) $(patsubst %,lib%.a,$(LIBS))

check: $(xmldiff_CHECKS)
	@echo All tests passed

# Setup standard make variables, so the default make targets do what
# they're supposed to.
CFLAGS:=-Wall --std=c99 --pedantic -O2
CPPFLAGS:=
LDFLAGS:=

$(foreach lib,$(LIBS),$(eval $(call library,$(lib))))

$(foreach exe,$(EXES),$(eval $(call exec,$(exe))))

$(foreach obj,$(LIBS) $(EXES),$(eval $(call rm_objs,$(obj))))

### Various tests to ensure basic XML diffing is working

# Repeated dependency is required
test_diff_ok: xmldiff $(TEST_DIR)/test00.xml $(TEST_DIR)/test00.xml
	$(diff_same)

test_attr_missing: xmldiff $(TEST_DIR)/test01a.xml $(TEST_DIR)/test01b.xml
	$(diff_not_same)

test_attr_value: xmldiff $(TEST_DIR)/test01a.xml $(TEST_DIR)/test01c.xml
	$(diff_not_same)

test_attr_extra: xmldiff $(TEST_DIR)/test01a.xml $(TEST_DIR)/test01d.xml
	$(diff_not_same)

test_attr_name: xmldiff $(TEST_DIR)/test01a.xml $(TEST_DIR)/test01e.xml
	$(diff_not_same)

test_mult_attr: xmldiff $(TEST_DIR)/test01a.xml $(TEST_DIR)/test01f.xml
	$(diff_not_same)

test_attr_order: xmldiff $(TEST_DIR)/test01d.xml $(TEST_DIR)/test01f.xml
	$(diff_same)

test_node_order: xmldiff $(TEST_DIR)/test03a.xml $(TEST_DIR)/test03b.xml
	$(diff_same)

test_node_extra: xmldiff $(TEST_DIR)/test03a.xml $(TEST_DIR)/test03c.xml
	$(diff_not_same)

test_node_missing: xmldiff $(TEST_DIR)/test03a.xml $(TEST_DIR)/test03d.xml
	$(diff_not_same)

test_node_value: xmldiff $(TEST_DIR)/test03a.xml $(TEST_DIR)/test03e.xml
	$(diff_not_same)

test_node_value_esc: xmldiff $(TEST_DIR)/test04a.xml $(TEST_DIR)/test04b.xml
	$(diff_not_same)

test_esc_node_order test_esc_node_invalid test_esc_node_value: \
	DIFF_OPTS:=escaped

test_esc_node_order: xmldiff $(TEST_DIR)/test04a.xml $(TEST_DIR)/test04b.xml
	$(diff_same)

test_esc_node_invalid: xmldiff $(TEST_DIR)/test04a.xml $(TEST_DIR)/test04c.xml
	$(diff_not_same)

test_esc_node_value: xmldiff $(TEST_DIR)/test04a.xml $(TEST_DIR)/test04d.xml
	$(diff_not_same)
