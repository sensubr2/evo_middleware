# Helpers for generating .deps files for dependencies

# Reformats .deps files following http://scottmcpeak.com/autodepend/autodepend.html
# This allows renaming of files without needing to clean
define reformatDeps
 @echo "reformating deps '$1'";
 cp -f -- '$1' '$1.tmp'
 sed -e 's/.*://' -e 's/\\$$//' < '$1.tmp' | fmt -1 | sed -e 's/^ *//' -e 's/$$/:/' >> '$1'
 rm -f -- '$1.tmp'
endef

# Deps creator
define createDeps
 $(CXX) -MT '$@' -MM $(CFLAGS) $(INCLUDES) $< > '$(OBJ_DIR)/$*.deps'
 $(call reformatDeps,$(OBJ_DIR)/$*.deps)
endef

# Deps creator for library code
define createDepsLib
 $(CXX) -MT '$@' -MM $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS) $(INCLUDES) $< > '$(OBJ_DIR)/$*.deps'
 $(call reformatDeps,$(OBJ_DIR)/$*.deps)
endef

# Deps creator for C code
define createDepsCC
 $(CC) -MT '$@' -MM $(CFLAGS) $(INCLUDES) $< > '$(OBJ_DIR)/$*.deps'
 $(call reformatDeps,$(OBJ_DIR)/$*.deps)
endef
