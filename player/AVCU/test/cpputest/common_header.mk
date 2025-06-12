
#--- Inputs ----#
PROJECT_HOME_DIR = .
ifeq "$(CPPUTEST_HOME)" ""
    CPPUTEST_HOME = ${MODULE_ROOT}/../CppUtests/cpputest
endif
