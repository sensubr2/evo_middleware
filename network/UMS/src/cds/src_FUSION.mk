
ifneq (,$(filter UMS_PRJ_USE_SCP, $(UMS_BUILD_OPT) $(PROJECT_DEFINES)))
COMPONENT_C_FILES += scp/scp_lex.c \
                     scp/scp_priv.c \
                     scp/scp_util.c \
                     scp/scp.tab.c \
                     scp/cds_scp.c \
                     scp/scp_tree.c \
                     scp/scp_tree_stack.c

# 3rd party software that should not be included in the Lint counts.
COMPONENT_EXCLUDE_LINT_C_FILES += scp/scp_lex.c
COMPONENT_EXCLUDE_LINT_C_FILES += scp/scp.tab.c
endif

