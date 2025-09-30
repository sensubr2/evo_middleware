ifeq ($(MHC_HTTP_WRAPPER_USES), HTTP_LIBCURL)
COMPONENT_C_FILES:=\
    string/src/memchr.c   \
    string/src/memmem.c   \
    string/src/upset_strdup.c   \
    string/src/strcasecmp.c  \
    string/src/strrchr.c  \
    time.c
endif
#Renmaed strdup.c to upset_strdup.c, for resolving linker errors in few platforms

#    stdlib/src/qsort.c

#   init/initupset.c   \
#   stdio/src/list.c   \
#   stdlib/src/div.c   \
#   string/src/memchr.c   \
#   string/src/strcasecmp.c   \
#   string/src/strrchr.c   \
#   string/src/strdup.c   \
#   stdio/src/fclose.c   \
#   stdio/src/feof.c   \
#   stdio/src/ferror.c   \
#   stdio/src/fflush.c   \
#   stdio/src/fgets.c   \
#   stdio/src/fileno.c   \
#   stdio/src/flags.c   \
#   stdio/src/fopen.c   \
#   stdio/src/fputc.c   \
#   stdio/src/fputs.c   \
#   stdio/src/fread.c   \
#   stdio/src/fseek.c   \
#   stdio/src/fvwrite.c   \
#   stdio/src/fwrite.c   \
#   stdio/src/getc.c   \
#   stdio/src/makebuf.c   \
#   stdio/src/reallocf.c   \
#   stdio/src/refill.c   \
#   stdio/src/rget.c   \
#   stdio/src/stdio.c   \
#   stdio/src/wbuf.c   \
#   stdio/src/wsetup.c   \


#COMPONENT_EXCLUDE_GCOV_C_FILES:=$(COMPONENT_C_FILES)

#COMPONENT_EXCLUDE_LINT_C_FILES:=$(COMPONENT_C_FILES)
