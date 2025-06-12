SUBDIRS=src HttpClient/src UnitTests cryptopp561 ComponentTests Tester BRLimiterTestTool MockTests HttpClientTester
OBJ_DIR ?= $(CURDIR)

-include ../build.opts

ifneq (,$(findstring -DHOME_NETWORK_MS_SMOOTH_STREAMING,$(CFLAG_BUILD_OPTS)))
SUBDIRS:=SSPK_Wrapper $(SUBDIRS)
endif

.PHONY: subdirs $(SUBDIRS)

subdirs: $(SUBDIRS)

Tester: src HttpClient/src

$(SUBDIRS):
	$(MAKE) -C $@ --makefile=build.mk OBJ_DIR=$(OBJ_DIR)/$@ VGCDRM_DIR=../../../../../Mocks/Vgcdrm SYSTEMCOMMON_DIR=../../../../../Mocks/Vgcdrm

mostlyclean:
	for i in $(SUBDIRS); do $(MAKE) -C $$i --makefile=build.mk mostlyclean || exit $$?; done

clean:
	for i in $(SUBDIRS); do $(MAKE) -C $$i --makefile=build.mk clean OBJ_DIR=$(OBJ_DIR)/$$i || exit $$?; done

