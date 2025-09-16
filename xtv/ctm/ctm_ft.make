# export all variables for use in sub-makes
.EXPORT_ALL_VARIABLES:


# this makefile name - for recursive calls to itself if necessary
MAKEFILENAME = ctm_ft.make

#
# redefine variables received from the makefile that called us
# so that we could add more compiler flags needed specifically
# for this component
#
ifeq "$(PROJ)" "hermes"
	CCFLAGS_COMMON = -DENABLE_DISKCOPY -DHERMES $($(PROJ)_CCFLAGS_COMMON) -DXDEBUG_FLD_COMPILE_LEVEL -DXDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE1
else
	CCFLAGS_COMMON = -DENABLE_DISKCOPY -DHERMES $($(PROJ)_CCFLAGS_COMMON)
endif

CCFLAGS_debug = $($(PROJ)_CCFLAGS_debug) -DXDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE1

CCFLAGS_nondebug = $($(PROJ)_CCFLAGS_nondebug)

CCFLAGS_INC = -I./src -I./../xtvfs/inc -I./../mediastreamer/inc -I../inc $($(PROJ)_CCFLAGS_INC)


# name of the library to be made by this makefile
# this is thge library of this component
#
LIB_FINAL = $(BUILD_DIRECTORY)/ctm_ft_$(BUILD_TYPE).$($(PROJ)_LIB_EXT)

# (YB) - is it needed?
DBA_LIB_FINAL = $(BUILD_DIRECTORY)/xmd_serv_$(BUILD_TYPE).dba

#
# list of the object files of this component that will
# be inserted into the library
#
LIB_OBJS = ./$(OBJ_DIR)/ft_int.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/FTImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/FTListenerAdapter.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/FTSourceSinkFactoryImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/FTTransferController.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/FTTransferImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/FTUrlSourceSink.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CTMImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CTMSessionController.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/ctm_int.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CTMListenerAdapter.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CTMSessionImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CTMTransferItemImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CTMTransferRequestFactoryImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CTMTransferRequestImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/StateMachine.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/ImpExpAdapterStub.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CatalogItemImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CatalogAdapterImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CatalogImp.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/CatalogAdapterStub.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/XTVFSEnumerate.$($(PROJ)_OBJ_EXT) \
	./$(OBJ_DIR)/MSAdapter.$($(PROJ)_OBJ_EXT)

.PHONY : all clean_obj clean $(LIB_FINAL)

all :
	$(MAKE) -f $(MAKEFILENAME) $(PROJ)_$(LIB_FINAL)

$(OBJ_DIR)/%.$($(PROJ)_OBJ_EXT) : $(SRC_DIR)/%.cpp
	$($(PROJ)_CPP) "$(CCFLAGS_COMMON)" "$(CCFLAGS_$(BUILD_TYPE))" "$(CCFLAGS_INC)"  $* ".\$(SRC_DIR)" "./$(OBJ_DIR)"
$(OBJ_DIR)/%.$($(PROJ)_OBJ_EXT) : $(SRC_DIR)/%.c
	$($(PROJ)_CC) "$(CCFLAGS_COMMON)" "$(CCFLAGS_$(BUILD_TYPE))" "$(CCFLAGS_INC)"  $* ".\$(SRC_DIR)" "./$(OBJ_DIR)"
pvr1_$(LIB_FINAL):
	$(MAKE) -f $(MAKEFILENAME) clean_obj
	$(MAKE) -f $(MAKEFILENAME) $(LIB_OBJS)
	$($(PROJ)_LIB) "$(LIB_FINAL)" "$(LIB_OBJS)"
	$($(PROJ)_LIB) "$(DBA_LIB_FINAL)" "$(DBO_LIB_OBJS)"


pvr2_$(LIB_FINAL):
	$(MAKE) -f $(MAKEFILENAME) clean_obj
	$(MAKE) -f $(MAKEFILENAME) $(LIB_OBJS)
	$($(PROJ)_LIB) "$(LIB_FINAL)" "$(LIB_OBJS)"


#YB: NOT doing clean_obj ($(MAKE) -f $(MAKEFILENAME) clean_obj)
hermes_$(LIB_FINAL):
	$(MAKE) -f $(MAKEFILENAME) $(LIB_OBJS)
	$($(PROJ)_LIB) "$(LIB_FINAL)" "$(LIB_OBJS)"

clean_obj:
	-$(RM) $(OBJ_DIR)\ft_int.*
	-$(RM) $(OBJ_DIR)\FTImp.*
	-$(RM) $(OBJ_DIR)\FTListenerAdapter.*
	-$(RM) $(OBJ_DIR)\FTSourceSinkFactoryImp.*
	-$(RM) $(OBJ_DIR)\FTTransferController.*
	-$(RM) $(OBJ_DIR)\FTTransferImp.*
	-$(RM) $(OBJ_DIR)\FTUrlSourceSink.*
	-$(RM) $(OBJ_DIR)\CTMImp.*
	-$(RM) $(OBJ_DIR)\CTMSessionController.*
	-$(RM) $(OBJ_DIR)\ctm_int.*
	-$(RM) $(OBJ_DIR)\CTMListenerAdapter.*
	-$(RM) $(OBJ_DIR)\CTMSessionImp.*
	-$(RM) $(OBJ_DIR)\CTMTransferItemImp.*
	-$(RM) $(OBJ_DIR)\CTMTransferRequestFactoryImp.*
	-$(RM) $(OBJ_DIR)\CTMTransferRequestImp.*
	-$(RM) $(OBJ_DIR)\StateMachine.*
	-$(RM) $(OBJ_DIR)\ImpExpAdapterStub.*
	-$(RM) $(OBJ_DIR)\CatalogWrapper.*
	-$(RM) $(OBJ_DIR)\CatalogAdapterStub.*
	-$(RM) $(OBJ_DIR)\XTVFSEnumerate.*
	-$(RM) $(OBJ_DIR)\MSAdapter.*

clean :
	$(RM) $(BUILD_DIRECTORY_FOR_DEL)\ctm_ft_$(BUILD_TYPE).*
