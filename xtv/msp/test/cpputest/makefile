
SUBDIRS=\
	abr_vod_dld_session \

make_subdirs = \
	@for subdir in $(SUBDIRS) ; do \
		$(MAKE) -s -C $$subdir $(1) || exit $$? ; \
	done


.phony: all

all clean all_no_tests test:
	$(call make_subdirs,$@)

