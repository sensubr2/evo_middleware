COMPONENT_C_FILES := \
        src/ixattr.c \
        src/ixdocument.c \
        src/ixelement.c \
        src/ixixml.c \
        src/ixixmlmembuf.c \
        src/ixixmlparser.c \
        src/ixnamedNodeMap.c \
        src/ixnode.c \
        src/ixnodeList.c \
        src/ixosport.c

# 3rd party software that should not be included in the Lint counts.
COMPONENT_EXCLUDE_LINT_C_FILES += src/ixattr.c
COMPONENT_EXCLUDE_LINT_C_FILES += src/ixdocument.c
COMPONENT_EXCLUDE_LINT_C_FILES += src/ixelement.c
COMPONENT_EXCLUDE_LINT_C_FILES += src/ixixml.c
COMPONENT_EXCLUDE_LINT_C_FILES += src/ixixmlmembuf.c
COMPONENT_EXCLUDE_LINT_C_FILES += src/ixixmlparser.c
COMPONENT_EXCLUDE_LINT_C_FILES += src/ixnamedNodeMap.c
COMPONENT_EXCLUDE_LINT_C_FILES += src/ixnode.c
COMPONENT_EXCLUDE_LINT_C_FILES += src/ixnodeList.c
COMPONENT_EXCLUDE_LINT_C_FILES += src/ixosport.c

