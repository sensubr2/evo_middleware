
.PHONY: cleanall tracefile coverage

# Look at $(CPPUTEST_HOME)/build/MakefileWorker.mk for more controls
include $(CPPUTEST_HOME)/build/MakefileWorker.mk

# Make CppUTests libs if required
$(CPPUTEST_HOME)/lib/libCppUTest.a:
	cd $(CPPUTEST_HOME); autoreconf -i && ./configure && make -j

cleanall: clean
	rm -f coverage.info
	rm -rf coverage

tracefile: 
	lcov -c --directory $(CPPUTEST_OBJS_DIR) --output-file coverage.info

coverage: tracefile
	genhtml coverage.info --output-directory coverage

