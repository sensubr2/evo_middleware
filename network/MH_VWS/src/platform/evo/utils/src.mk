#include ./vwss_cfg.mk

COMPONENT_C_FILES+=  \
					src/vws_cmn_cfg.c \
                    src/vws_context.c \
                    src/vws_mem.c     \
                    src/vws_task.c    \
                    src/vws_thr_pool.c \
                    src/vws_thread.c  \
                    src/vws_json_evo.c    \
                    src/vws_xml_evo.c    \

# 3rd party software that should not be included in the Lint counts.
COMPONENT_EXCLUDE_LINT_C_FILES +=
