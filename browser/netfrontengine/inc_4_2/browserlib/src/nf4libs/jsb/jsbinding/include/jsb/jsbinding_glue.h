/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */


#ifndef JSB_JSBINDING_GLUE_H
#define JSB_JSBINDING_GLUE_H

#ifndef JSB_JSBINDING_H
#include <jsb/jsbinding.h>
#endif
#ifndef JSB_JSBINDING_GLUE_UTIL_H
#include <jsb/jsbinding_glue_util.h>
#endif

SII_BEGIN_C_LINKAGE

sii_bool jsbFBindObject_PrepareArgs_method_A_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0);
sii_bool jsbFBindObject_PrepareArgs_method_A_SAO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindAny **out_any1, sii_opaque *out_object2);
sii_bool jsbFBindObject_PrepareArgs_method_F_iF_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, jsbFFunctionObject **in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_O_(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_PrepareArgs_method_O_O(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0);
sii_bool jsbFBindObject_PrepareArgs_method_O_OO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_opaque *out_object1);
sii_bool jsbFBindObject_PrepareArgs_method_O_OO_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_opaque *out_object1);
sii_bool jsbFBindObject_PrepareArgs_method_O_OS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_O_OSS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, jsbFBindString **out_string1, jsbFBindString **out_string2);
sii_bool jsbFBindObject_PrepareArgs_method_O_O_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0);
sii_bool jsbFBindObject_PrepareArgs_method_O_Ob(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_bool *out_bool1);
sii_bool jsbFBindObject_PrepareArgs_method_O_OwOb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_word *out_word1, sii_opaque *out_object2, sii_bool *out_bool3);
sii_bool jsbFBindObject_PrepareArgs_method_O_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0);
sii_bool jsbFBindObject_PrepareArgs_method_O_SS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_O_SSO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_opaque *out_object2);
sii_bool jsbFBindObject_PrepareArgs_method_O_SSS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, jsbFBindString **out_string2);
sii_bool jsbFBindObject_PrepareArgs_method_O_SSS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, jsbFBindString **out_string2);
sii_bool jsbFBindObject_PrepareArgs_method_O_SS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_O_SSb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2);
sii_bool jsbFBindObject_PrepareArgs_method_O_SSbb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2, sii_bool *out_bool3);
sii_bool jsbFBindObject_PrepareArgs_method_O_S_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0);
sii_bool jsbFBindObject_PrepareArgs_method_O_Si(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_int *out_int1);
sii_bool jsbFBindObject_PrepareArgs_method_O__p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_PrepareArgs_method_O_b(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_bool *out_bool0);
sii_bool jsbFBindObject_PrepareArgs_method_O_dd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1);
sii_bool jsbFBindObject_PrepareArgs_method_O_dddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3);
sii_bool jsbFBindObject_PrepareArgs_method_O_dddddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4, sii_double *out_double5);
sii_bool jsbFBindObject_PrepareArgs_method_O_i(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0);
sii_bool jsbFBindObject_PrepareArgs_method_O_iO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_opaque *out_object1);
sii_bool jsbFBindObject_PrepareArgs_method_O_w(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0);
sii_bool jsbFBindObject_PrepareArgs_method_S_(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_PrepareArgs_method_S_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0);
sii_bool jsbFBindObject_PrepareArgs_method_S_SA(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindAny **out_any1);
sii_bool jsbFBindObject_PrepareArgs_method_S_SS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_S_SS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_S_S_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0);
sii_bool jsbFBindObject_PrepareArgs_method_S_S_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_S_S_variadic_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_S__p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_PrepareArgs_method_S_iO_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_opaque *out_object1);
sii_bool jsbFBindObject_PrepareArgs_method_S_iS_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, jsbFBindString **in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_S_w(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0);
sii_bool jsbFBindObject_PrepareArgs_method_S_ww(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0, sii_word *out_word1);
sii_bool jsbFBindObject_PrepareArgs_method_U_O(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0);
sii_bool jsbFBindObject_PrepareArgs_method_U_SS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_U_SUO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_opaque *out_object2);
sii_bool jsbFBindObject_PrepareArgs_method_U_hO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0, sii_opaque *out_object1);
sii_bool jsbFBindObject_PrepareArgs_method_b_(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_PrepareArgs_method_b_O(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0);
sii_bool jsbFBindObject_PrepareArgs_method_b_O_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0);
sii_bool jsbFBindObject_PrepareArgs_method_b_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0);
sii_bool jsbFBindObject_PrepareArgs_method_b_SA(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindAny **out_any1);
sii_bool jsbFBindObject_PrepareArgs_method_b_SS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_b_SSw(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_word *out_word2);
sii_bool jsbFBindObject_PrepareArgs_method_b_S_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0);
sii_bool jsbFBindObject_PrepareArgs_method_b_Sbbbbbb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_bool *out_bool3, sii_bool *out_bool4, sii_bool *out_bool5, sii_bool *out_bool6);
sii_bool jsbFBindObject_PrepareArgs_method_b_dd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1);
sii_bool jsbFBindObject_PrepareArgs_method_b_ib_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_bool *in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_d_h(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0);
sii_bool jsbFBindObject_PrepareArgs_method_d_id_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_double *in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_h_O(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0);
sii_bool jsbFBindObject_PrepareArgs_method_h_ih_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_half *in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_i_(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_PrepareArgs_method_i_F(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFFunctionObject **out_function0);
sii_bool jsbFBindObject_PrepareArgs_method_i_FiA_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFFunctionObject **out_function0, sii_int *out_int1, jsbFBindAny **in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_i_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0);
sii_bool jsbFBindObject_PrepareArgs_method_i_Si(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_int *out_int1);
sii_bool jsbFBindObject_PrepareArgs_method_i__p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_PrepareArgs_method_i_i(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0);
sii_bool jsbFBindObject_PrepareArgs_method_i_i_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_i_ii(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_int *out_int1);
sii_bool jsbFBindObject_PrepareArgs_method_i_ii_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_int *out_int1);
sii_bool jsbFBindObject_PrepareArgs_method_i_ii_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_int *in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_v_(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_PrepareArgs_method_v_AOS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindAny **out_any0, sii_opaque *out_object1, jsbFBindString **out_string2);
sii_bool jsbFBindObject_PrepareArgs_method_v_F(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFFunctionObject **out_function0);
sii_bool jsbFBindObject_PrepareArgs_method_v_O(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0);
sii_bool jsbFBindObject_PrepareArgs_method_v_OOO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_opaque *out_object1, sii_opaque *out_object2);
sii_bool jsbFBindObject_PrepareArgs_method_v_OO_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_opaque *out_object1);
sii_bool jsbFBindObject_PrepareArgs_method_v_O_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0);
sii_bool jsbFBindObject_PrepareArgs_method_v_Ob(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_bool *out_bool1);
sii_bool jsbFBindObject_PrepareArgs_method_v_Odd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_double *out_double1, sii_double *out_double2);
sii_bool jsbFBindObject_PrepareArgs_method_v_Odddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4);
sii_bool jsbFBindObject_PrepareArgs_method_v_Odddddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4, sii_double *out_double5, sii_double *out_double6);
sii_bool jsbFBindObject_PrepareArgs_method_v_Odddddddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4, sii_double *out_double5, sii_double *out_double6, sii_double *out_double7, sii_double *out_double8);
sii_bool jsbFBindObject_PrepareArgs_method_v_Oi(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_int *out_int1);
sii_bool jsbFBindObject_PrepareArgs_method_v_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0);
sii_bool jsbFBindObject_PrepareArgs_method_v_SA(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindAny **out_any1);
sii_bool jsbFBindObject_PrepareArgs_method_v_SFb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFFunctionObject **out_function1, sii_bool *out_bool2);
sii_bool jsbFBindObject_PrepareArgs_method_v_SOb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_opaque *out_object1, sii_bool *out_bool2);
sii_bool jsbFBindObject_PrepareArgs_method_v_SS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_v_SSS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, jsbFBindString **out_string2);
sii_bool jsbFBindObject_PrepareArgs_method_v_SS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_v_SSb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2);
sii_bool jsbFBindObject_PrepareArgs_method_v_SSbSS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2, jsbFBindString **out_string3, jsbFBindString **out_string4);
sii_bool jsbFBindObject_PrepareArgs_method_v_SSbS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2, jsbFBindString **out_string3);
sii_bool jsbFBindObject_PrepareArgs_method_v_SSb_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2);
sii_bool jsbFBindObject_PrepareArgs_method_v_S_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0);
sii_bool jsbFBindObject_PrepareArgs_method_v_S_variadic_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **in_variadic_buf, sii_int in_variadic_args);
sii_bool jsbFBindObject_PrepareArgs_method_v_Sb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1);
sii_bool jsbFBindObject_PrepareArgs_method_v_Sbb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2);
sii_bool jsbFBindObject_PrepareArgs_method_v_SbbOS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, jsbFBindString **out_string4);
sii_bool jsbFBindObject_PrepareArgs_method_v_SbbOSS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, jsbFBindString **out_string4, jsbFBindString **out_string5);
sii_bool jsbFBindObject_PrepareArgs_method_v_SbbOSSSh(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, jsbFBindString **out_string4, jsbFBindString **out_string5, jsbFBindString **out_string6, sii_half *out_half7);
sii_bool jsbFBindObject_PrepareArgs_method_v_SbbOSwS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, jsbFBindString **out_string4, sii_word *out_word5, jsbFBindString **out_string6);
sii_bool jsbFBindObject_PrepareArgs_method_v_SbbObbbbww(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, sii_bool *out_bool4, sii_bool *out_bool5, sii_bool *out_bool6, sii_bool *out_bool7, sii_word *out_word8, sii_word *out_word9);
sii_bool jsbFBindObject_PrepareArgs_method_v_SbbOi(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, sii_int *out_int4);
sii_bool jsbFBindObject_PrepareArgs_method_v_SbbOiiiiibbbbhO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, sii_int *out_int4, sii_int *out_int5, sii_int *out_int6, sii_int *out_int7, sii_int *out_int8, sii_bool *out_bool9, sii_bool *out_bool10, sii_bool *out_bool11, sii_bool *out_bool12, sii_half *out_half13, sii_opaque *out_object14);
sii_bool jsbFBindObject_PrepareArgs_method_v_SbbU(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2);
sii_bool jsbFBindObject_PrepareArgs_method_v__p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_PrepareArgs_method_v_b(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_bool *out_bool0);
sii_bool jsbFBindObject_PrepareArgs_method_v_bS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_bool *out_bool0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_v_d(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0);
sii_bool jsbFBindObject_PrepareArgs_method_v_dS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_v_dd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1);
sii_bool jsbFBindObject_PrepareArgs_method_v_dddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3);
sii_bool jsbFBindObject_PrepareArgs_method_v_ddddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4);
sii_bool jsbFBindObject_PrepareArgs_method_v_dddddb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4, sii_bool *out_bool5);
sii_bool jsbFBindObject_PrepareArgs_method_v_dddddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4, sii_double *out_double5);
sii_bool jsbFBindObject_PrepareArgs_method_v_h(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0);
sii_bool jsbFBindObject_PrepareArgs_method_v_hS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_v_hSAOO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0, jsbFBindString **out_string1, jsbFBindAny **out_any2, sii_opaque *out_object3, sii_opaque *out_object4);
sii_bool jsbFBindObject_PrepareArgs_method_v_hd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0, sii_double *out_double1);
sii_bool jsbFBindObject_PrepareArgs_method_v_i(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0);
sii_bool jsbFBindObject_PrepareArgs_method_v_ii(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_int *out_int1);
sii_bool jsbFBindObject_PrepareArgs_method_v_w(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0);
sii_bool jsbFBindObject_PrepareArgs_method_v_wS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0, jsbFBindString **out_string1);
sii_bool jsbFBindObject_PrepareArgs_method_v_ww(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0, sii_word *out_word1);
sii_bool jsbFBindObject_PrepareArgs_method_v_wwS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0, sii_word *out_word1, jsbFBindString **out_string2);
sii_bool jsbFBindObject_PrepareArgs_method_w_Sw(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_word *out_word1);
sii_bool jsbFBindObject_PrepareArgs_method_w_iw_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_word *in_variadic_buf, sii_int in_variadic_args);

sii_enum(jsbFBindProto_EPrototypeId){
    jsbFBindProto_PROTOTYPEID_NONE = -1,
    jsbFBindProto_PROTOTYPEID_jsbFIMyDocument,
    jsbFBindProto_PROTOTYPEID_jsbFIMyNode,
    jsbFBindProto_PROTOTYPEID_jsbFIMyElement,
    jsbFBindProto_PROTOTYPEID_jsbFIMyCustomElement,
    jsbFBindProto_PROTOTYPEID_jsbFIMyAttr,
    jsbFBindProto_PROTOTYPEID_nivFIDocumentFragment,
    jsbFBindProto_PROTOTYPEID_nivFIDocument,
    jsbFBindProto_PROTOTYPEID_nivFINode,
    jsbFBindProto_PROTOTYPEID_nivFICharacterData,
    jsbFBindProto_PROTOTYPEID_nivFIAttr,
    jsbFBindProto_PROTOTYPEID_nivFIElement,
    jsbFBindProto_PROTOTYPEID_nivFIText,
    jsbFBindProto_PROTOTYPEID_nivFIComment,
    jsbFBindProto_PROTOTYPEID_nivFICDATASection,
    jsbFBindProto_PROTOTYPEID_nivFIDocumentType,
    jsbFBindProto_PROTOTYPEID_nivFINotation,
    jsbFBindProto_PROTOTYPEID_nivFIEntity,
    jsbFBindProto_PROTOTYPEID_nivFIEntityReference,
    jsbFBindProto_PROTOTYPEID_nivFIProcessingInstruction,
    jsbFBindProto_PROTOTYPEID_nivFIEvent,
    jsbFBindProto_PROTOTYPEID_nivFICustomEvent,
    jsbFBindProto_PROTOTYPEID_nivFIUIEvent,
    jsbFBindProto_PROTOTYPEID_nivFITextEvent,
    jsbFBindProto_PROTOTYPEID_nivFIKeyboardEvent,
    jsbFBindProto_PROTOTYPEID_nivFIMouseEvent,
    jsbFBindProto_PROTOTYPEID_nivFIMutationEvent,
    jsbFBindProto_PROTOTYPEID_nivFIMutationNameEvent,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLAnchorElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLAreaElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLBaseElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLBaseFontElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLBodyElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLBRElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLButtonElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLCanvasElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLTableCaptionElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLTableCellElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLTableColElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLDirectoryElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLDivElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLDListElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLEmbedElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLFieldSetElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLFontElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLFormElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLFrameBaseElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLFrameSetElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLHeadElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLHeadingElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLHRElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLHtmlElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLIFrameElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLImageElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLInputElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLLabelElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLLegendElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLLIElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLLinkElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLMapElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLMenuElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLMetaElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLModElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLObjectElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLOListElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLOptGroupElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLOptionElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLParagraphElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLParamElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLPreElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLQuoteElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLTableRowElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLScriptElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLTableSectionElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLSelectElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLStyleElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLTableElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLTextAreaElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLTitleElement,
    jsbFBindProto_PROTOTYPEID_nivFIHTMLUListElement,
    jsbFBindProto_PROTOTYPEID_nivFSampleAttach1A,
    jsbFBindProto_PROTOTYPEID_nivFSampleAttach1B,
    jsbFBindProto_PROTOTYPEID_nivFSampleAttach1X,
    jsbFBindProto_PROTOTYPEID_nivFSampleAttach1Y,
    jsbFBindProto_PROTOTYPEID_nivFSampleAttach1C,
    jsbFBindProto_PROTOTYPEID_nivFSampleC1,
    jsbFBindProto_PROTOTYPEID_nivFSampleC2,
    jsbFBindProto_PROTOTYPEID_nivFOverrideA,
    jsbFBindProto_PROTOTYPEID_nivFOverrideB,
    jsbFBindProto_PROTOTYPEID_nivFOverrideC,
    jsbFBindProto_PROTOTYPEID_nivFPolymorphic,
    jsbFBindProto_PROTOTYPEID_nivFPolymorphic2,
    jsbFBindProto_PROTOTYPEID_FSampleProgressive,
    jsbFBindProto_PROTOTYPEID_FSampleProgressive2,
    jsbFBindProto_PROTOTYPEID_FSampleProgressive3,
    jsbFBindProto_PROTOTYPEID_FSampleMethod,
    jsbFBindProto_PROTOTYPEID_FInheritFromInterface,
    jsbFBindProto_PROTOTYPEID_FInheritFromClasse,
    jsbFBindProto_PROTOTYPEID_FSampleConstructorX,
    jsbFBindProto_PROTOTYPEID_FSampleConstructor,
    jsbFBindProto_PROTOTYPEID_FSampleConstructor2,
    jsbFBindProto_PROTOTYPEID_FSampleOmitInterfaceA1,
    jsbFBindProto_PROTOTYPEID_FSampleOmitInterfaceA2,
    jsbFBindProto_PROTOTYPEID_FSampleOmitInterfaceA3,
    jsbFBindProto_PROTOTYPEID_FSampleOmitInterfaceA4,
    jsbFBindProto_PROTOTYPEID_FSampleOmitInterfaceB1,
    jsbFBindProto_PROTOTYPEID_FSampleOmitInterfaceB2,
    jsbFBindProto_PROTOTYPEID_FSampleOmitInterfaceC1,
    jsbFBindProto_PROTOTYPEID_nivFSampleInheritConstructor,
    jsbFBindProto_PROTOTYPEID_nivFSampleInheritConstructor2,
    jsbFBindProto_PROTOTYPEID_nivFSampleBody,
    jsbFBindProto_PROTOTYPEID_nivFSampleBody2,
    jsbFBindProto_PROTOTYPEID_nivFSampleNameConflict1A,
    jsbFBindProto_PROTOTYPEID_nivFSampleNameConflict1B,
    jsbFBindProto_PROTOTYPEID_nivFSampleNameConflict1Pack,
    jsbFBindProto_PROTOTYPEID_nivFSampleNameConflict2A,
    jsbFBindProto_PROTOTYPEID_nivFSampleNameConflict2B,
    jsbFBindProto_PROTOTYPEID_nivFSampleNameConflict2Pack,
    jsbFBindProto_PROTOTYPEID_nivFRequire1A,
    jsbFBindProto_PROTOTYPEID_nivFRequire1B,
    jsbFBindProto_PROTOTYPEID_nivFRequire1C,
    jsbFBindProto_PROTOTYPEID_nivFRequire1D,
    jsbFBindProto_PROTOTYPEID_nivFRequire2A,
    jsbFBindProto_PROTOTYPEID_nivFRequire2B,
    jsbFBindProto_PROTOTYPEID_nivFRequire2Glue,
    jsbFBindProto_PROTOTYPEID_nivFRequire3A,
    jsbFBindProto_PROTOTYPEID_nivFRequire3B,
    jsbFBindProto_PROTOTYPEID_nivFSampleNode,
    jsbFBindProto_PROTOTYPEID_nivFSampleElement,
    jsbFBindProto_PROTOTYPEID_nivFSampleDocument,
    jsbFBindProto_PROTOTYPEID_nivFSampleHTMLElement,
    jsbFBindProto_PROTOTYPEID_nivFSampleA,
    jsbFBindProto_PROTOTYPEID_nivFSampleB,
    jsbFBindProto_PROTOTYPEID_nivFSampleEvent,
    jsbFBindProto_PROTOTYPEID_nivFSampleEventListener,
    jsbFBindProto_PROTOTYPEID_FSampleInheritA,
    jsbFBindProto_PROTOTYPEID_FSampleInheritB,
    jsbFBindProto_PROTOTYPEID_FSampleInheritC,
    jsbFBindProto_PROTOTYPEID_jsbFPageScriptOwner,
    jsbFBindProto_PROTOTYPEID_jsbFMyAny,
    jsbFBindProto_PROTOTYPEID_jsbFMyDocument,
    jsbFBindProto_PROTOTYPEID_jsbFMyElement,
    jsbFBindProto_PROTOTYPEID_jsbFMyCustomElement,
    jsbFBindProto_PROTOTYPEID_jsbFMyAttr,
    jsbFBindProto_PROTOTYPEID_jsbFMyGlobalObject,
    jsbFBindProto_PROTOTYPEID_jsbFMyWindowProxy,
    jsbFBindProto_PROTOTYPEID_jsbFMyNode,
    jsbFBindProto_PROTOTYPEID_jsbFMyFailNode,
    jsbFBindProto_PROTOTYPEID_jsbFMyNodeA1,
    jsbFBindProto_PROTOTYPEID_jsbFMyNodeA2,
    jsbFBindProto_PROTOTYPEID_jsbFMyNodeA3,
    jsbFBindProto_PROTOTYPEID_jsbFMyNodeA4,
    jsbFBindProto_PROTOTYPEID_jsbFMyNodeB1,
    jsbFBindProto_PROTOTYPEID_jsbFMyNodeB2,
    jsbFBindProto_PROTOTYPEID_jsbFMyNodeC1,
    jsbFBindProto_PROTOTYPEID_jsbFMyEvent,
    jsbFBindProto_PROTOTYPEID_jsbFMyLocation,
    jsbFBindProto_PROTOTYPEID_jsbFMySecureArray,
    jsbFBindProto_PROTOTYPEID_jsbFMyUnsecureArray,
    jsbFBindProto_PROTOTYPEID_jsbFMyLocation2,
    jsbFBindProto_PROTOTYPEID_jsbFMyUnsecureLocation,
    jsbFBindProto_PROTOTYPEID_jsbFMyInteger,
    jsbFBindProto_PROTOTYPEID_jsbFMyString,
    jsbFBindProto_PROTOTYPEID_jsbFMySpecialOperationBase,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetter,
    jsbFBindProto_PROTOTYPEID_jsbFMyIndexGetter,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameAndIndexGetter,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetterString,
    jsbFBindProto_PROTOTYPEID_jsbFMyIndexGetterString,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameAndIndexGetterString,
    jsbFBindProto_PROTOTYPEID_jsbFMyCallableNameGetter,
    jsbFBindProto_PROTOTYPEID_jsbFMyCallableIndexGetter,
    jsbFBindProto_PROTOTYPEID_jsbFMyCallableNameAndIndexGetter,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetterOB,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameAndIndexGetterOB,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetterStringOB,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetterSetter,
    jsbFBindProto_PROTOTYPEID_jsbFMyIndexGetterSetter,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetterSetterString,
    jsbFBindProto_PROTOTYPEID_jsbFMyIndexGetterSetterString,
    jsbFBindProto_PROTOTYPEID_jsbFMySpecialOperations,
    jsbFBindProto_PROTOTYPEID_jsbFUnitTest,
    jsbFBindProto_PROTOTYPEID_jsbFUnitTestConstructor,
    jsbFBindProto_PROTOTYPEID_nivFNavigator,
    jsbFBindProto_PROTOTYPEID_nivFWindowNavigator,
    jsbFBindProto_PROTOTYPEID_nivFConsole,
    jsbFBindProto_PROTOTYPEID_nivFNetFront,
    jsbFBindProto_PROTOTYPEID_nivFWindowNetFront,
    jsbFBindProto_PROTOTYPEID_nivFWindowObject,
    jsbFBindProto_PROTOTYPEID_nivFDocumentBrowsingContext,
    jsbFBindProto_PROTOTYPEID_nivFFrameElementBC,
    jsbFBindProto_PROTOTYPEID_nivFHistoryEntryDebug,
    jsbFBindProto_PROTOTYPEID_nivFHistory,
    jsbFBindProto_PROTOTYPEID_nivFHostWindow,
    jsbFBindProto_PROTOTYPEID_nivFLocation,
    jsbFBindProto_PROTOTYPEID_nivFProxyWindow,
    jsbFBindProto_PROTOTYPEID_nivFBCTestView,
    jsbFBindProto_PROTOTYPEID_nivFBCTestWindow,
    jsbFBindProto_PROTOTYPEID_nivFBCTestDocument,
    jsbFBindProto_PROTOTYPEID_nivFBCTestFrameElement,
    jsbFBindProto_PROTOTYPEID_nivFCanvasRenderingContext2D,
    jsbFBindProto_PROTOTYPEID_nivFCanvasGradient,
    jsbFBindProto_PROTOTYPEID_nivFCanvasPattern,
    jsbFBindProto_PROTOTYPEID_nivFImageData,
    jsbFBindProto_PROTOTYPEID_nivFCanvasPixelArray,
    jsbFBindProto_PROTOTYPEID_nivFCSSElementStyleDeclaration,
    jsbFBindProto_PROTOTYPEID_nivFNodeSelector,
    jsbFBindProto_PROTOTYPEID_nivFCSSProxyStyleDeclaration,
    jsbFBindProto_PROTOTYPEID_nivFViewCSS,
    jsbFBindProto_PROTOTYPEID_nivFCSSTestElement,
    jsbFBindProto_PROTOTYPEID_nivFCSSTestDivElement,
    jsbFBindProto_PROTOTYPEID_nivFCSSTestQuoteElement,
    jsbFBindProto_PROTOTYPEID_nivFCSSTestAnchorElement,
    jsbFBindProto_PROTOTYPEID_nivFCSSTestDocument,
    jsbFBindProto_PROTOTYPEID_nivFCSSNode,
    jsbFBindProto_PROTOTYPEID_nivFCSSRule,
    jsbFBindProto_PROTOTYPEID_nivFCSSRuleList,
    jsbFBindProto_PROTOTYPEID_nivFCSSAtRule,
    jsbFBindProto_PROTOTYPEID_nivFCSSCharsetRule,
    jsbFBindProto_PROTOTYPEID_nivFCSSFontFaceRule,
    jsbFBindProto_PROTOTYPEID_nivFCSSPageRule,
    jsbFBindProto_PROTOTYPEID_nivFCSSStyleRule,
    jsbFBindProto_PROTOTYPEID_nivFCSSImportRule,
    jsbFBindProto_PROTOTYPEID_nivFCSSMediaRule,
    jsbFBindProto_PROTOTYPEID_nivFCSSNamespaceRule,
    jsbFBindProto_PROTOTYPEID_nivFCSSSelector,
    jsbFBindProto_PROTOTYPEID_nivFCSSSimpleSelector,
    jsbFBindProto_PROTOTYPEID_nivFCSSCondition,
    jsbFBindProto_PROTOTYPEID_nivFCSSConditionAttribute,
    jsbFBindProto_PROTOTYPEID_nivFCSSConditionInteger,
    jsbFBindProto_PROTOTYPEID_nivFCSSConditionFunction,
    jsbFBindProto_PROTOTYPEID_nivFCSSConditionNegation,
    jsbFBindProto_PROTOTYPEID_nivFCSSConditionString,
    jsbFBindProto_PROTOTYPEID_nivFCSSStyleDeclaration,
    jsbFBindProto_PROTOTYPEID_nivFCSSStyleSheet,
    jsbFBindProto_PROTOTYPEID_nivFCSSTuple,
    jsbFBindProto_PROTOTYPEID_nivFCSSMediaTuple,
    jsbFBindProto_PROTOTYPEID_nivFCSSValue,
    jsbFBindProto_PROTOTYPEID_nivFCSSValueList,
    jsbFBindProto_PROTOTYPEID_nivFCSSPrimitiveValue,
    jsbFBindProto_PROTOTYPEID_nivFRGBColor,
    jsbFBindProto_PROTOTYPEID_nivFRect,
    jsbFBindProto_PROTOTYPEID_nivFCounter,
    jsbFBindProto_PROTOTYPEID_nivFCSSAttr,
    jsbFBindProto_PROTOTYPEID_nivFDocumentCSS,
    jsbFBindProto_PROTOTYPEID_nivFLinkStyle,
    jsbFBindProto_PROTOTYPEID_nivFMediaList,
    jsbFBindProto_PROTOTYPEID_nivFMediaType,
    jsbFBindProto_PROTOTYPEID_nivFStyleSheet,
    jsbFBindProto_PROTOTYPEID_nivFStyleSheetList,
    jsbFBindProto_PROTOTYPEID_nivFCSSOMTestDocument,
    jsbFBindProto_PROTOTYPEID_nivFAloneNode,
    jsbFBindProto_PROTOTYPEID_nivFAttr,
    jsbFBindProto_PROTOTYPEID_nivFAttrMap,
    jsbFBindProto_PROTOTYPEID_nivFCDATASection,
    jsbFBindProto_PROTOTYPEID_nivFCharacterData,
    jsbFBindProto_PROTOTYPEID_nivFComment,
    jsbFBindProto_PROTOTYPEID_nivFDocument,
    jsbFBindProto_PROTOTYPEID_nivFDocumentFragment,
    jsbFBindProto_PROTOTYPEID_nivFDocumentType,
    jsbFBindProto_PROTOTYPEID_nivFDOMImplementation,
    jsbFBindProto_PROTOTYPEID_nivFElement,
    jsbFBindProto_PROTOTYPEID_nivFElementInstance,
    jsbFBindProto_PROTOTYPEID_nivFEntity,
    jsbFBindProto_PROTOTYPEID_nivFEntityReference,
    jsbFBindProto_PROTOTYPEID_nivFNode,
    jsbFBindProto_PROTOTYPEID_nivFNodeBase,
    jsbFBindProto_PROTOTYPEID_nivFNodeList,
    jsbFBindProto_PROTOTYPEID_nivFFilteredNodeList,
    jsbFBindProto_PROTOTYPEID_nivFNodeListMap,
    jsbFBindProto_PROTOTYPEID_nivFNotation,
    jsbFBindProto_PROTOTYPEID_nivFProcessingInstruction,
    jsbFBindProto_PROTOTYPEID_nivFText,
    jsbFBindProto_PROTOTYPEID_nivFDocumentTestEventListener,
    jsbFBindProto_PROTOTYPEID_nivFDocumentEvent,
    jsbFBindProto_PROTOTYPEID_nivFEvent,
    jsbFBindProto_PROTOTYPEID_nivFEventListener,
    jsbFBindProto_PROTOTYPEID_nivFEventTarget,
    jsbFBindProto_PROTOTYPEID_nivFWindowEvent,
    jsbFBindProto_PROTOTYPEID_nivFTestEventTarget,
    jsbFBindProto_PROTOTYPEID_nivFTestEventDefaultAction,
    jsbFBindProto_PROTOTYPEID_nivFTestEventListener,
    jsbFBindProto_PROTOTYPEID_nivFTestDocumentEvent,
    jsbFBindProto_PROTOTYPEID_nivFTestWindowEvent,
    jsbFBindProto_PROTOTYPEID_nivFHTMLCommonDocument,
    jsbFBindProto_PROTOTYPEID_nivFHTMLCommonDOMImplementation,
    jsbFBindProto_PROTOTYPEID_nivFHTMLElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLEventListener,
    jsbFBindProto_PROTOTYPEID_nivFHTMLCollection,
    jsbFBindProto_PROTOTYPEID_nivFFilteredHTMLCollection,
    jsbFBindProto_PROTOTYPEID_nivFProxyHTMLCollection,
    jsbFBindProto_PROTOTYPEID_nivFHTMLCollectionMap,
    jsbFBindProto_PROTOTYPEID_nivFWindowHTML,
    jsbFBindProto_PROTOTYPEID_nivFHTMLCommonTestWindow,
    jsbFBindProto_PROTOTYPEID_nivFHTMLParserDocument,
    jsbFBindProto_PROTOTYPEID_nivFHTMLParserTestEventListener,
    jsbFBindProto_PROTOTYPEID_nivFHTMLParserTestWindow,
    jsbFBindProto_PROTOTYPEID_nivFHTMLParserTestScriptElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLParserTestDocument,
    jsbFBindProto_PROTOTYPEID_nivFHTMLAddressElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLAnchorElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLAreaElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLBaseElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLBaseFontElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLBodyElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLBRElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLButtonElement,
    jsbFBindProto_PROTOTYPEID_nivFButtonSubmitEvent,
    jsbFBindProto_PROTOTYPEID_nivFHTMLCanvasElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTableCaptionElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTableDataCellElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTableHeaderCellElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLCenterElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTableColElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTableColGroupElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLDDElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLDIRElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLDivElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLDLElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLDocument,
    jsbFBindProto_PROTOTYPEID_nivFDocumentEmbedEventListener,
    jsbFBindProto_PROTOTYPEID_nivFHTMLDOMImplementation,
    jsbFBindProto_PROTOTYPEID_nivFHTMLDTElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLElementInstance,
    jsbFBindProto_PROTOTYPEID_nivFHTMLEmbedElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLFieldSetElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLFontElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTtElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLIElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLBElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLBigElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLSmallElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLStrikeElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLSElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLUElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLFormElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLFrameElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLFrameBaseElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLFrameSetElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLHeadElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLHeadingElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLH1Element,
    jsbFBindProto_PROTOTYPEID_nivFHTMLH2Element,
    jsbFBindProto_PROTOTYPEID_nivFHTMLH3Element,
    jsbFBindProto_PROTOTYPEID_nivFHTMLH4Element,
    jsbFBindProto_PROTOTYPEID_nivFHTMLH5Element,
    jsbFBindProto_PROTOTYPEID_nivFHTMLH6Element,
    jsbFBindProto_PROTOTYPEID_nivFHTMLHRElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLHtmlElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLOptionsCollection,
    jsbFBindProto_PROTOTYPEID_nivFHTMLIFrameElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLImageElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLImageElementConstructor,
    jsbFBindProto_PROTOTYPEID_nivFHTMLInputElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLLabelElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLLegendElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLLIElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLLinkElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLMapElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLMenuElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLMetaElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLInsElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLDelElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLNoBRElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLNoFramesElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLNoScriptElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLObjectElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLOLElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLOptGroupElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLOptionElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLOptionElementConstructor,
    jsbFBindProto_PROTOTYPEID_nivFHTMLParagraphElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLParamElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLPreElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLQuoteElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLBlockQuoteElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTableRowElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLScriptElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTableSectionElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLSelectElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLSpanElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLStyleElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTableElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTextAreaElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLEmElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLStrongElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLDfnElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLCodeElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLSampElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLKbdElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLVarElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLCiteElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLAbbrElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLAcronymElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLSubElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLSupElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTitleElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLULElement,
    jsbFBindProto_PROTOTYPEID_nivFHTMLTestWindow,
    jsbFBindProto_PROTOTYPEID_nivFUTEventListener,
    jsbFBindProto_PROTOTYPEID_nivFMLScriptDocument,
    jsbFBindProto_PROTOTYPEID_nivFMLScriptElement,
    jsbFBindProto_PROTOTYPEID_nivFMLScriptTestScriptElement,
    jsbFBindProto_PROTOTYPEID_nivFMLScriptTestDocument,
    jsbFBindProto_PROTOTYPEID_nivFMLScriptTestWindow,
    jsbFBindProto_PROTOTYPEID_nivFMLStyleElement,
    jsbFBindProto_PROTOTYPEID_nivFPMDocument,
    jsbFBindProto_PROTOTYPEID_nivFPMDocumentFragment,
    jsbFBindProto_PROTOTYPEID_nivFPMElement,
    jsbFBindProto_PROTOTYPEID_nivFPMElementInstance,
    jsbFBindProto_PROTOTYPEID_nivFPseudoElement,
    jsbFBindProto_PROTOTYPEID_nivFPseudoNode,
    jsbFBindProto_PROTOTYPEID_nivFClientRectList,
    jsbFBindProto_PROTOTYPEID_nivFClientRect,
    jsbFBindProto_PROTOTYPEID_nivFNodeSlate,
    jsbFBindProto_PROTOTYPEID_nivFElementSlate,
    jsbFBindProto_PROTOTYPEID_nivFActualElementSlate,
    jsbFBindProto_PROTOTYPEID_nivFPMText,
    jsbFBindProto_PROTOTYPEID_nivFPMView,
    jsbFBindProto_PROTOTYPEID_nivFPMTestElement,
    jsbFBindProto_PROTOTYPEID_nivFPMTestHtmlElement,
    jsbFBindProto_PROTOTYPEID_nivFPMTestHeadElement,
    jsbFBindProto_PROTOTYPEID_nivFPMTestDivElement,
    jsbFBindProto_PROTOTYPEID_nivFPMTestImageElement,
    jsbFBindProto_PROTOTYPEID_nivFPMTestStyleElement,
    jsbFBindProto_PROTOTYPEID_nivFPMTestDocument,
    jsbFBindProto_PROTOTYPEID_nivFPMTestWindow,
    jsbFBindProto_PROTOTYPEID_nivFCMimeType,
    jsbFBindProto_PROTOTYPEID_nivFCMimeTypeArray,
    jsbFBindProto_PROTOTYPEID_nivFCPlugin,
    jsbFBindProto_PROTOTYPEID_nivFCPluginArray,
    jsbFBindProto_PROTOTYPEID_nivFKeyDownDefaultAction,
    jsbFBindProto_PROTOTYPEID_nivFMouseDownDefaultAction,
    jsbFBindProto_PROTOTYPEID_nivFMouseUpDefaultAction,
    jsbFBindProto_PROTOTYPEID_nivFClickDefaultAction,
    jsbFBindProto_PROTOTYPEID_nivFMouseMoveDefaultAction,
    jsbFBindProto_PROTOTYPEID_nivFScrollDefaultAction,
    jsbFBindProto_PROTOTYPEID_nivFEventTargetFocus,
    jsbFBindProto_PROTOTYPEID_nivFDocumentFocus,
    jsbFBindProto_PROTOTYPEID_nivFUIEvent,
    jsbFBindProto_PROTOTYPEID_nivFTextEvent,
    jsbFBindProto_PROTOTYPEID_nivFKeyboardEvent,
    jsbFBindProto_PROTOTYPEID_nivFMouseEvent,
    jsbFBindProto_PROTOTYPEID_nivFTestUIEventTarget,
    jsbFBindProto_PROTOTYPEID_nivFTestUIDocument,
    jsbFBindProto_PROTOTYPEID_nivFTestUIWindow,
    jsbFBindProto_PROTOTYPEID_nivFMedia,
    jsbFBindProto_PROTOTYPEID_nivFScreen,
    jsbFBindProto_PROTOTYPEID_nivFScreenView,
    jsbFBindProto_PROTOTYPEID_nivFWindowTimers,
    jsbFBindProto_PROTOTYPEID_nivFTestWindowTimers,
    jsbFBindProto_PROTOTYPEID_nivFXMLHttpRequest,
    jsbFBindProto_PROTOTYPEID_nivFXMLHttpRequestConstructor,
    jsbFBindProto_PROTOTYPEID_nivFXMLHttpRequestTestWindow,
    jsbFBindProto_PROTOTYPEID_Enums
};

SII_END_C_LINKAGE

#endif
