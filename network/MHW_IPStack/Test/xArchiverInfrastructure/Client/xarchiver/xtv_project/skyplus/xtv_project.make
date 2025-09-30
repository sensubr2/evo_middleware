# export all variables for use in sub-makes
.EXPORT_ALL_VARIABLES:


# this makefile name - for recursive calls to itself if necessary
MAKEFILENAME = xtv_project.make

#
# redefine variables received from the makefile that called us
# so that we could add more compiler flags needed specifically
# for this component
#
CCFLAGS_COMMON = -DXTVSER_CONFIG_XTV_ROADMAP_3 $($(PROJ)_CCFLAGS_COMMON)

CCFLAGS_debug = $($(PROJ)_CCFLAGS_debug)
CCFLAGS_nondebug = $($(PROJ)_CCFLAGS_nondebug)

#CCFLAGS_INC = $($(PROJ)_CCFLAGS_INC) -I./inc -I../../pscser/inc -I../../coreporting/opentv/inc -I../../newbdom/inc
CCFLAGS_INC = $($(PROJ)_CCFLAGS_INC) -I./inc -I../../../mnop/opentv/include -I../../../mnop/nds/xtrvser/inc \
    -I../../../mnop/nds/include -I../../../mnop/nds/xtrvser/pscser/inc -I../../../mnop/nds/xtrvser/newbdom/inc \
    -I../../../mnop/nds/xtrvser/coreporting/opentv/inc

#
#batch files that perform compilation and link for the pvr2 platform (redefinition)
#
pvr2_CC := ../../../bin/pvr2CC.bat
pvr2_LIB := ../../../bin/pvr2LL.bat

#
# name of the library to be made by this makefile
# this is thge library of this component
#
LIB_FINAL = $(BUILD_DIRECTORY)/xtv_project_$(BUILD_TYPE).$($(PROJ)_LIB_EXT)
DBA_LIB_FINAL = $(BUILD_DIRECTORY)/xtv_project_$(BUILD_TYPE).dba


#
# list of the object files of this component that will
# be inserted into the library
#
LIB_OBJS = ./$(OBJ_DIR)/xmwinit.$($(PROJ)_OBJ_EXT)

DBO_LIB_OBJS = ./$(OBJ_DIR)/xmwinit.dbo

.PHONY : all clean_obj clean $(LIB_FINAL)

all:
	$(MAKE) -f $(MAKEFILENAME) $(PROJ)_$(LIB_FINAL)

# pattern rule for compilation
$(OBJ_DIR)/%.$($(PROJ)_OBJ_EXT) : $(SRC_DIR)/%.c
	$($(PROJ)_CC) "$(CCFLAGS_COMMON)" "$(CCFLAGS_$(BUILD_TYPE))" "$(CCFLAGS_INC)"  $* ".\$(SRC_DIR)" "./$(OBJ_DIR)"
	


pvr1_$(LIB_FINAL):
	$(MAKE) -f $(MAKEFILENAME) $(LIB_OBJS)
	$($(PROJ)_LIB) "$(LIB_FINAL)" "$(LIB_OBJS)"
	$($(PROJ)_LIB) "$(DBA_LIB_FINAL)" "$(DBO_LIB_OBJS)"
	$(MAKE) -f $(MAKEFILENAME) clean_obj


pvr2_$(LIB_FINAL):
	$(MAKE) -f $(MAKEFILENAME) $(LIB_OBJS)
	$($(PROJ)_LIB) "$(LIB_FINAL)" "$(LIB_OBJS)"
	$(MAKE) -f $(MAKEFILENAME) clean_obj

clean_obj:
	$(RM) $(OBJ_DIR)/xmwinit.*

clean:
	$(RM) $(BUILD_DIRECTORY_FOR_DEL)/xtv_project_$(BUILD_TYPE).*
