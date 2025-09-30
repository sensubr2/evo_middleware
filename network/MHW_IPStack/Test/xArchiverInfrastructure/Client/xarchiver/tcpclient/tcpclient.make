# export all variables for use in sub-makes
.EXPORT_ALL_VARIABLES:


# this makefile name - for recursive calls to itself if necessary
MAKEFILENAME = tcpclient.make


#
# redefine variables received from the makefile that called us
# so that we could add more compiler flags needed specifically
# for this component
#
CCFLAGS_COMMON = $($(PROJ)_CCFLAGS_COMMON) -D_SURPRESS_OUTPUT

CCFLAGS_debug = $($(PROJ)_CCFLAGS_debug)
CCFLAGS_nondebug = $($(PROJ)_CCFLAGS_nondebug)

#CCFLAGS_INC = $($(PROJ)_CCFLAGS_INC) -I./include -I../posix_fs/include -I../../mhw/mhwcore -I./TcpClient -I../include -I../applogic/include/
CCFLAGS_INC = $($(PROJ)_CCFLAGS_INC) -I./include -I../posix_fs/include -I../../mhw/mhwcore -I../include -I../applogic/include/


#
# name of the library to be made by this makefile
# this is thge library of this component
#
LIB_FINAL = $(BUILD_DIRECTORY)/tcp_client_$(BUILD_TYPE).$($(PROJ)_LIB_EXT)
DBA_LIB_FINAL = $(BUILD_DIRECTORY)/tcp_client_$(BUILD_TYPE).dba


#
# list of the object files of this component that will
# be inserted into the library
#
LIB_OBJS = ./$(OBJ_DIR)/TcpFileTransfer.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/Utils.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/TcpUtils.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/TcpClientMain.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/fileTransfer.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/UIServer.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/UIServerMain.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/TcpServer.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/TcpServerMain.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/UDPServer.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/UDPMultServer.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/UDPServerMain.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/UDPClient.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/SimpleTcpServer.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/SimpleTcpServerMain.$($(PROJ)_OBJ_EXT) \
./$(OBJ_DIR)/SimpleTcpClient.$($(PROJ)_OBJ_EXT) \



DBO_LIB_OBJS = ./$(OBJ_DIR)/tcp_client.dbo

.PHONY : all clean_obj clean $(LIB_FINAL)

all:
	$(MAKE) -f $(MAKEFILENAME) $(PROJ)_$(LIB_FINAL)

# pattern rules for compilation

$(OBJ_DIR)/%.$($(PROJ)_OBJ_EXT) : $(SRC_DIR)/%.cpp 
	$($(PROJ)_CPP) "$(CCFLAGS_COMMON)" "$(CCFLAGS_$(BUILD_TYPE))" "$(CCFLAGS_INC)"  $* ".\$(SRC_DIR)" "./$(OBJ_DIR)"



pvr1_$(LIB_FINAL):
	$(MAKE) -f $(MAKEFILENAME) $(LIB_OBJS)
	$($(PROJ)_LIB) "$(LIB_FINAL)" "$(LIB_OBJS)"
	$($(PROJ)_LIB) "$(DBA_LIB_FINAL)" "$(DBO_LIB_OBJS)"
	$(MAKE) -f $(MAKEFILENAME) clean_obj


pvr2_$(LIB_FINAL):
	$(MAKE) -f $(MAKEFILENAME) $(LIB_OBJS)
	$($(PROJ)_LIB) "$(LIB_FINAL)" "$(LIB_OBJS)"
#	$(MAKE) -f $(MAKEFILENAME) clean_obj

clean_obj:
	$(RM) $(OBJ_DIR)/tcp_client*.*

clean:
	$(RM) $(BUILD_DIRECTORY_FOR_DEL)/tcp_client_$(BUILD_TYPE).*
