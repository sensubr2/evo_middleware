
make_subdirs = \
	@for subdir in $(SUBDIRS) ; do \
		$(MAKE) -s -C $$subdir $(1) || exit $$? ; \
	done

make_coverage = \
        @for subdir in $(SUBDIRS) ; do \
                $(MAKE) -s -C $$subdir $(1) || exit $$? ; \
        done

.PHONY: cleanall all coverage

all all_no_tests test clean:
	$(call make_subdirs,$@)

cleanall:
	$(call make_subdirs,cleanall)
	rm -f coverage.info
	rm -rf coverage

tracefile:
	$(call make_coverage,tracefile)
	lcov $(patsubst %, -a %/coverage.info, $(SUBDIRS)) -o coverage.info

coverage: tracefile
	genhtml coverage.info --output-directory coverage 

