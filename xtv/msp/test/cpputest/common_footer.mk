
# Look at $(CPPUTEST_HOME)/build/MakefileWorker.mk for more controls
include $(CPPUTEST_HOME)/build/MakefileWorker.mk

# Make CppUTests libs if required
$(CPPUTEST_HOME)/lib/libCppUTest.a:
	cd $(CPPUTEST_HOME); autoreconf -i && ./configure && make -j
