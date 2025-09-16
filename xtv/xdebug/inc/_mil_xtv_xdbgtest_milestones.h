#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID	    MS_COMP_XTV
#define MS_SUB_COMPONENTS_ID	_MIL_G_DBG
typedef enum
{/* No Parameters */
 NO_PARAMS__ = 1,
 /* Comment */
 ONE_PARAM_INT__DIGIT1_d,
 /* Comment */
 ONE_PARAM_STR__STR1_s,
 /* Comment */
 TWO_PARAMS_BOTH_INT__DIGIT1_d_DIGIT2_d,
 /* Comment */
 TWO_PARAMS_BOTH_STR__STR1_s_STR2_s,
 /* Comment */
 TWO_PARAMS_INT_STR__DIGIT1_d_STR1_s,
 /* Comment */
 TWO_PARAMS_STR_INT__STR1_s_DIGIT1_d,


 /* Comment */
    ONE_PARAM__DIGIT1_d,
 /* Comment */
    ONE_PARAM__STR1_s,
 /* Comment */
   TWO_PARAMS__DIGIT1_d_DIGIT2_d,
 /* Comment */
   TWO_PARAMS__STR1_s_STR2_s,
 THREE_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d,
 /* Comment */
 THREE_PARAMS__STR1_s_STR2_s_STR3_s,
 /* Comment */
  FOUR_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d_DIGIT4_d,
 /* Comment */
  FOUR_PARAMS__STR1_s_STR2_s_STR3_s_STR4_s,
 /* Comment */
  FIVE_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d_DIGIT4_d_DIGIT5_d,
 /* Comment */
  FIVE_PARAMS__STR1_s_STR2_s_STR3_s_STR4_s_STR5_s,
 /* Comment */
   SIX_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d_DIGIT4_d_DIGIT5_d_DIGIT6_d,
 /* Comment */
   SIX_PARAMS__STR1_s_STR2_s_STR3_s_STR4_s_STR5_s_STR6_s,
 /* Comment */
 SEVEN_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d_DIGIT4_d_DIGIT5_d_DIGIT6_d_DIGIT7_d,
 /* Comment */
 SEVEN_PARAMS__STR1_s_STR2_s_STR3_s_STR4_s_STR5_s_STR6_s_STR7_s,
 /* Comment */
 EIGHT_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d_DIGIT4_d_DIGIT5_d_DIGIT6_d_DIGIT7_d_DIGIT8_d,
 /* Comment */
 EIGHT_PARAMS__STR1_s_STR2_s_STR3_s_STR4_s_STR5_s_STR6_s_STR7_s_STR8_s,
 /* Comment */
 EIGHT_PARAMS_STR_INT_STR_INT_STR_INT_STR_INT__STR1_s_DIGIT1_d_STR2_s_DIGIT2_d_STR3_s_DIGIT3_d_STR3_s_DIGIT3_d
} TEST_MILESTONES;


