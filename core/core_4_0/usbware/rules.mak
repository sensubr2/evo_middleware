# *  Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com *
CDMAKE = make -C
MKDIR = mkdir -p
SUBDIRSclean		= $(SUBDIRS:%=__%_clean)
POST_LINKclean		= $(POST_LINK:%=%_clean)
SUBDIRSinstall		= $(SUBDIRS:%=__%_install)
CREATE_DIRSrmdir	= $(CREATE_DIRS:%=__%_rmdir)

L_TARGET := $(patsubst %.$(LIB_EXT),$(OUTPUTDIR)/%.$(LIB_EXT),$(L_TARGET))

ifdef DOS_PORT
	C_OBJS_ADJ = $(subst /,\,$(C_OBJS))
	C_OBJS_TAR = $(subst /,\,$(TOPDIR)\port\$(CONFIG_PORT)\entry.obj)
	SEPR = ,
else
	C_OBJS_ADJ = $(C_OBJS)
	C_OBJS_TAR =
	ifdef WIN_PORT
		C_OBJS_TAR = $(TOPDIR)/port/$(CONFIG_PORT)/entry.obj
		LD_OUT_FLAG_SEP = 
		AR_OUT_FLAG_SEP = 
	else
		empty =
		LD_OUT_FLAG_SEP = $(empty) $(empty)
		AR_OUT_FLAG_SEP = $(empty) $(empty)
	endif
	SEPR = 
endif

CONFIG = $(TOPDIR)/config/.archconfig

%.$(OBJ_EXT) : %.c
	$(CC) $(C_FLAGS) $(C_INCLUDES) $<

%.$(OBJ_EXT) : %.cpp
	$(CPP) $(CPP_FLAGS) $(CPP_INCLUDES) $<

%.$(OBJ_EXT) : %.asm
	$(AS) $(AS_FLAGS) $<

all : $(CONFIG) $(CREATE_DIRS) $(PRECOMPILE) $(SUBDIRS) $(TARGET) $(POST_LINK) \
	$(C_OBJS_ADJ) $(CPP_OBJS) $(L_TARGET) $(DOCS_TARGET) $(TARGET_LOW)

$(L_TARGET) : $(C_OBJS_ADJ) $(CPP_OBJS)
	$(AR) $(AR_FLAGS) $(AR_OUT_FLAG)$(AR_OUT_FLAG_SEP)$@ $(C_OBJS_ADJ) \
	$(CPP_OBJS) $(AR_POSTFIX) $(AR_POSTFIX)
	
ifdef COMPILE_USER
$(TARGET) : $(C_OBJS_ADJ) $(CPP_OBJS)
	$(LD) $(L_FLAGS) $(C_OBJS_ADJ) $(CPP_OBJS) $(SEPR) \
	$(LD_OUT_FLAG)$(LD_OUT_FLAG_SEP)$@
else
$(TARGET) : FRC
	$(LD) $(L_FLAGS) $(C_OBJS_ADJ) $(CPP_OBJS) $(C_OBJS_TAR) $(SEPR) \
	$(LD_OUT_FLAG)$(LD_OUT_FLAG_SEP)$@ $(SEPR) $(SEPR) \
	$(OUTPUTDIR)/*.$(LIB_EXT) $(LIB_EXTERNAL) $(SEPR) $(SEPR)
endif

clean: $(SUBDIRSclean) $(CREATE_DIRSrmdir) $(POST_LINKclean)
	rm -f $(C_OBJS) $(CPP_OBJS) $(L_TARGET) $(TARGET) $(DOCS_TARGET) \
	$(CLEAN_OTHERS)
	
$(SUBDIRS): FRC
	$(CDMAKE) $@

$(SUBDIRSclean): FRC
	$(CDMAKE) $(patsubst __%_clean,%,$@) clean

$(CREATE_DIRSrmdir): FRC
	rm -rf $(patsubst __%_rmdir,%,$@)

FRC: 

$(CREATE_DIRS):
	$(MKDIR) $@

$(CONFIG) : 
	$(CDMAKE) config

