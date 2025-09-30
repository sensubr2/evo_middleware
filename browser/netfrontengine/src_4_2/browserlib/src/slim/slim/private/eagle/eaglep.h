/*
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_eagle_base.c */

#ifdef SLIM_CONFIG_USE_EAGLE
slim_int slim_eagle_compute_ret(slim_int in_cur_ret, slim_int in_new_ret);
slim_bool slim_fxp_equals_err_x(slim_fxp in_x, slim_fxp in_y, slim_fxp in_err);
slim_bool slim_fxp_safe_to_mul_x(slim_fxp in_x, slim_fxp in_y);
slim_bool slim_fxp_safe_to_mul_safe_x(slim_fxp in_x, slim_fxp in_y);
void slim_fxp_mul_check_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_b);
void slim_fxp_div_check_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_b);
void slim_fxp_muldiv_check_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_b, slim_fxp in_c);
void slim_fxp_mul_safe_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_b);
void slim_fxp_div_safe_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_b);
void slim_fxp_sqrt_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_error);
void slim_fxp_h_mul_x(slim_fxp_h* out_x, slim_fxp_h in_a, slim_fxp_h in_b);
void slim_fxp_h_div_x(slim_fxp_h* out_x, slim_fxp_h in_a, slim_fxp_h in_b);
slim_bool slim_fxp_h_safe_to_mul_x(slim_fxp_h in_x, slim_fxp_h in_y);
void slim_fxp_d_set_int_x(slim_fxp_d* self, slim_int in_i);
void slim_fxp_d_set_frac_x(slim_fxp_d* self, slim_int in_numer, slim_int in_denom);
void slim_fxp_d_neg_x(slim_fxp_d* self, slim_fxp_d in_x);
void slim_fxp_d_add_x(slim_fxp_d* self, slim_fxp_d in_x, slim_fxp_d in_y);
void slim_fxp_d_sub_x(slim_fxp_d* self, slim_fxp_d in_x, slim_fxp_d in_y);
void slim_fxp_d_mul_x(slim_fxp_d* self, slim_fxp_d in_x, slim_fxp_d in_y);
void slim_fxp_d_shift_x(slim_fxp_d* self, slim_fxp_d in_x, slim_int in_shift);
void slim_fxp_d_mul_int_x(slim_fxp_d* self, slim_fxp_d in_x, slim_int in_iy);
void slim_fxp_d_div_x(slim_fxp_d* self, slim_fxp_d in_x, slim_int in_iy, slim_int in_shift);
void slim_fxp_imuldiv_safe_x(slim_fxp* self, slim_fxp in_x, slim_int in_iy, slim_int in_iz);
void slim_fxp_muldiv_safe_x(slim_fxp* self, slim_fxp in_x, slim_fxp in_y, slim_fxp in_z);
void TFXPTransform_SetX_Checked(TFXPTransform* self, slim_int in_i, slim_int in_j, slim_fxp_h in_x);
void TFXPTransform_GetX_Checked(TFXPTransform* self, slim_int in_i, slim_int in_j, slim_fxp_h* in_x);
void TFXPTransform_SetFXPX_Checked(TFXPTransform* self, slim_int in_i, slim_int in_j, slim_fxp in_x);
void TFXPTransform_GetFXPX_Checked(TFXPTransform* self, slim_int in_i, slim_int in_j, slim_fxp* out_x);
void TFXPTransform_SetIntX_Checked(TFXPTransform* self, slim_int in_i, slim_int in_j, slim_int in_x);
void TFXPTransform_SetAccumulate(TFXPTransform* self, TFXPTransform* in_t0, TFXPTransform* in_t1);
void TFXPTransform_SetIdentity(TFXPTransform* self);
void TFXPTransform_SetMatrix(TFXPTransform* self, slim_fxp in_0, slim_fxp in_1, slim_fxp in_2, slim_fxp in_3, slim_fxp in_4, slim_fxp in_5);
void TFXPTransform_GetMaxAbsMatrixElem(TFXPTransform* self, slim_fxp* out_max);
void TFXPTransform_SetMatrixFXPH(TFXPTransform* self, slim_fxp_h in_0, slim_fxp_h in_1, slim_fxp_h in_2, slim_fxp_h in_3, slim_fxp_h in_4, slim_fxp_h in_5);
void TFXPTransform_SetMatrixInt(TFXPTransform* self, slim_int in_0, slim_int in_1, slim_int in_2, slim_int in_3, slim_int in_4, slim_int in_5);
void TFXPTransform_SetTranslate(TFXPTransform* self, slim_fxp in_x, slim_fxp in_y);
void TFXPTransform_SetTranslateInt(TFXPTransform* self, slim_int in_x, slim_int in_y);
void TFXPTransform_SetScale(TFXPTransform* self, slim_fxp in_x, slim_fxp in_y);
void TFXPTransform_SetScaleFXPH(TFXPTransform* self, slim_fxp_h in_x, slim_fxp_h in_y);
void TFXPTransform_SetScaleInt(TFXPTransform* self, slim_int in_x, slim_int in_y);
void TFXPTransform_SetRotate(TFXPTransform* self, slim_fxp in_x);
void TFXPTransform_SetRotateInt(TFXPTransform* self, slim_int in_x);
void TFXPTransform_SetSkewX(TFXPTransform* self, slim_fxp in_x);
void TFXPTransform_SetSkewY(TFXPTransform* self, slim_fxp in_x);
void TFXPTransform_SetCenterRotate(TFXPTransform* self, slim_fxp in_r, slim_fxp in_cx, slim_fxp in_cy);
void TFXPTransform_MapTuplesX(TFXPTransform* self, TFXPTuple* in_t, TFXPTuple* out_t, slim_int in_len, slim_bool in_safe);
slim_int TFXPTransform_InvertTuplesX(TFXPTransform* self, TFXPTuple* in_t, TFXPTuple* out_t, slim_int in_len, slim_bool in_translate);
slim_bool TFXPTransform_Equals(TFXPTransform* self, TFXPTransform* other);
slim_bool FXPCode_Initialize(TFXPCodeClass* in_cls);
void FXPCode_Finalize(TFXPCodeClass* in_cls);
void FXPCode_Clear(TFXPCodeClass* in_cls);
void FXPCode_ClearSavePoint(TFXPCodeSavePoint* in_sp);
slim_bool FXPCode_IsSavePointUsed(TFXPCodeSavePoint* in_sp);
void FXPCode_Save(TFXPCodeClass* in_cls, TFXPCodeSavePoint* in_sp);
void FXPCode_Rollback(TFXPCodeClass* in_cls, TFXPCodeSavePoint* in_sp);
slim_bool TFXPCode_IsValid(TFXPCodeClass* in_cls, TFXPCode* self);
void TFXPCodeBuilder_Initialize(TFXPCodeBuilder* self, TFXPCodeClass* in_cls, TFXPCode* in_code);
void TFXPCodeBuilder_Finalize(TFXPCodeBuilder* self);
void TFXPCodeBuilder_Flush(TFXPCodeBuilder* self);
slim_bool TFXPCodeBuilder_IsCurrentItemValid(TFXPCodeBuilder* self);
slim_int TFXPCodeBuilder_AppendItem(TFXPCodeBuilder* self, slim_half in_type, slim_half in_flag);
slim_int TFXPCodeBuilder_RemoveItem(TFXPCodeBuilder* self);
slim_int TFXPCodeBuilder_AppendEmptyParams(TFXPCodeBuilder* self, slim_int in_size);
slim_int TFXPCodeBuilder_RemoveParams(TFXPCodeBuilder* self, slim_int in_size);
void TFXPCodeBuilder_LockCurrentParams(TFXPCodeBuilder* self, slim_fxp** out_p, slim_int *out_p_len);
void TFXPCodeBuilder_UnlockCurrentParams(TFXPCodeBuilder* self);
slim_bool TFXPCodeBuilder_StartAppend(TFXPCodeBuilder* self, TFXPCodeParamAppend* out_append, slim_int in_to_write);
void TFXPCodeBuilder_EndAppend(TFXPCodeBuilder* self, TFXPCodeParamAppend* in_append);
void TFXPCodeBuilder_AllocParamsX_Checked(TFXPCodeBuilder* self, TFXPCodeParamAppend* in_append, slim_int in_len, slim_fxp** out_buf);
void TFXPCodeBuilder_AppendParams(TFXPCodeBuilder* self, TFXPCodeParamAppend* in_append, slim_fxp* in_p, slim_int in_len);
slim_int TFXPCodeBuilder_AppendParam(TFXPCodeBuilder* self, slim_fxp in_param);
slim_int FXPCode_Copy(TFXPCodeClass* in_src_cls, TFXPCode* in_src, TFXPCodeClass* in_dst_cls, TFXPCode* out_dst, slim_bool in_copy_param);
slim_int FXPCode_Assign(TFXPCodeClass* in_src_cls, TFXPCode* in_src, TFXPCodeClass* in_dst_cls, TFXPCode* out_dst);
slim_bool FXPCode_Equals(TFXPCodeClass* in_cls0, TFXPCode* in_code0, TFXPCodeClass* in_cls1, TFXPCode* in_code1, slim_bool in_compare_param);
slim_int FXPCode_ItemTypeAt(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_int in_ii, slim_int* out_val);
slim_int FXPCode_ParamAt(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_int in_ii, slim_int in_pi, slim_fxp* out_val);
slim_int FXPCode_SetParamAt(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_int in_ii, slim_int in_pi, slim_fxp in_val);
slim_int FXPCode_SeekParam(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_int in_idx, slim_fxp* out_val);
slim_int FXPCode_ParamLen(TFXPCodeClass* in_cls, TFXPCode* in_code);
void FXPCode_Free(TFXPCodeClass* in_cls, TFXPCode* in_code);
void FXPCode_ReuseFreeList(TFXPCodeClass* in_cls, TFXPCode* in_code);
slim_int FXPCode_Normalization(TFXPCodeClass* in_src_cls, TFXPCode* in_src, TFXPCodeClass* in_dst_cls, TFXPCode* out_dst);
void TFXPCodeIterator_Initialize(TFXPCodeIterator* self, TFXPCodeClass* in_cls, TFXPCode* in_code);
void TFXPCodeIterator_InitByIter(TFXPCodeIterator* self, TFXPCodeIterator* in_src);
void TFXPCodeIterator_Finalize(TFXPCodeIterator* self);
slim_bool TFXPCodeIterator_Next(TFXPCodeIterator* self);
#ifdef SLIM_CONFIG_DEBUG
void FXPCode_DebugPrint(TFXPCodeClass* in_cls, TFXPCode* in_code);
slim_int FXPCode_DebugSize(TFXPCodeClass* in_cls);
#endif
void TFXPTuple_SetMirror(TFXPTuple* self, TFXPTuple* in_org, TFXPTuple* in_p);
void TFXPTuple_SetAdd(TFXPTuple* self, TFXPTuple* in_x, TFXPTuple* in_y);
void TFXPTuple_SetSub(TFXPTuple* self, TFXPTuple* in_x, TFXPTuple* in_y);
void TFXPTuple_SetNegate(TFXPTuple* self, TFXPTuple* in_x);
slim_int TFXPTuple_SetEnsureSafe(TFXPTuple* self, TFXPTuple* in_x);
void TFXPTuple_SetScaled(TFXPTuple* self, TFXPTuple* in_t, slim_fxp in_scale);
void TFXPTuple_SetScaledXY(TFXPTuple* self, TFXPTuple* in_t, slim_fxp in_scale_x, slim_fxp in_scale_y);
slim_bool TFXPTuple_SetNormalized(TFXPTuple* self, TFXPTuple* in_t);
void TFXPTuple_SetOrthoCW(TFXPTuple* self, TFXPTuple* in_t);
void TFXPTuple_SetOrthoCCW(TFXPTuple* self, TFXPTuple* in_t);
void TFXPTuple_SetEdgeNormal(TFXPTuple* self, TFXPTuple* in_from, TFXPTuple* in_to);
void TFXPTuple_SetRotate(TFXPTuple* self, TFXPTuple* in_src, slim_fxp in_angle);
void TFXPTuple_LengthSquared(TFXPTuple* self, slim_fxp* out_lensq);
void TFXPTuple_Length(TFXPTuple* self, slim_fxp* out_len);
void TFXPTuple_MLength(TFXPTuple* self, slim_fxp* out_len);
void FXPTuple_Dot(TFXPTuple* in_x, TFXPTuple* in_y, slim_fxp* out_n);
void FXPTuple_CrossZ(TFXPTuple* in_x, TFXPTuple* in_y, slim_fxp* out_n);
void FXPTuple_MDistance(TFXPTuple* in_t0, TFXPTuple* in_t1, slim_fxp* out_d);
void FXPTuple_Distance(TFXPTuple* in_t0, TFXPTuple* in_t1, slim_fxp* out_d);
slim_int TFXPCodeBuilder_AppendTuple(TFXPCodeBuilder* self, TFXPTuple* in_t);
slim_int TFXPCodeBuilder_AppendTupleInt(TFXPCodeBuilder* self, slim_int in_x, slim_int in_y);
void TFXPRect_SetNil(TFXPRect *self);
void TFXPRect_SetXYWH(TFXPRect* self, slim_fxp in_x, slim_fxp in_y, slim_fxp in_w, slim_fxp in_h);
void TFXPRect_SetXYWHInt(TFXPRect* self, slim_int in_x, slim_int in_y, slim_int in_w, slim_int in_h);
slim_bool TFXPRect_IsNil(TFXPRect *self);
slim_bool TFXPRect_IsEmpty(TFXPRect *self);
slim_bool TFXPRect_IsEqual(TFXPRect *self, TFXPRect *in_rect);
void TFXPRect_Rect(TFXPRect* self, TRect* out_rect);
void TTransformBuilder_Initialize(TTransformBuilder* self, TFXPTransform* in_target);
void TTransformBuilder_Finalize(TTransformBuilder* self);
slim_int TTransformBuilder_Append(TTransformBuilder* self, slim_int in_type, slim_fxp* in_params, slim_int in_plen);
slim_int TransformBuilder_Build(TFXPCodeClass* in_ccls, TFXPCode* in_code, TFXPTransform* out_trans);
void slim_trig_sin_cos(slim_fxp in_angle, slim_fxp_h *out_sin, slim_fxp_h *out_cos);
slim_bool TRect_EAGLE_IntersectRect(TRect *self, TRect *in_r, TRect *out_r);
void TRect_EAGLE_UnionRect(TRect *self, TRect *in_r, TRect *out_r);
void TRect_EAGLE_SetXYWHFxp(TRect* self, slim_fxp in_x, slim_fxp in_y, slim_fxp in_w, slim_fxp in_h);
#endif /* SLIM_CONFIG_USE_EAGLE */

/* slim_eagle_draw.c */

#ifdef SLIM_CONFIG_USE_EAGLE
void slim_eagle_compute_ring_radius(TFXPTuple* in_df, TFXPTuple* in_p, slim_fxp in_cr, slim_fxp* out_ring_radius);
slim_half slim_eagle_c2p_rgb12(TColor in_c);
slim_half slim_eagle_c2p_rgb16(TColor in_c);
slim_half slim_eagle_c2p_argb16(TColor in_c);
slim_bool WWWPixelMap_EAGLE_IsTypeCompatible(slim_int in_dst, slim_int in_src);
slim_int WWWPixelMap_EAGLE_ImageType(slim_int in_screen);
slim_byte* TPixelMapView_SeekX_Checked(TPixelMapView* self, slim_int in_x, slim_int in_y);
slim_bool TPixelMapView_IsSafe(TPixelMapView* self, slim_byte* in_addr);
void TPixelMapView_Set(TPixelMapView* self, slim_int in_type, slim_int in_width, slim_int in_height, slim_int in_rowbytes, slim_byte* in_head, TRect* in_src_rect, TRect* in_view_rect);
void TPixelMapView_LockPixelMapX(TPixelMapView* self, TWWWPixelMap* in_pixmap, TRect* in_map_rect, TRect* in_lock_rect);
void TPixelMapView_UnlockPixelMap(TPixelMapView* self, TWWWPixelMap* in_pixmap);
void TPixelMapView_LockPixelMapWhole(TPixelMapView* self, TWWWPixelMap* in_pixmap);
void TPixelMapView_CopyPartialToSameType(TPixelMapView *self, slim_int in_x, slim_int in_y, TPixelMapView *out_pixmap);
void TScreenBoundPixelMap_Initialize(TScreenBoundPixelMap *self, TWWWPixelMapClassPool *in_pool, slim_int in_x, slim_int in_y);
slim_int GradientTable_ComputePixelLength(TGradientStop* in_stops, slim_int in_stop_len);
slim_bool TGradientTable_Initialize(TGradientTable* self, TTree* in_allocator);
void TGradientTable_Clear(TGradientTable* self);
slim_int TGradientTable_Items(TGradientTable* self);
void TGradientTable_Finalize(TGradientTable* self);
slim_pix TGradientTable_NewItem(TGradientTable* self, TGradientStop* in_stops, slim_int in_stop_len, slim_int in_grad_type, slim_int in_pixel_type);
slim_bool TPixelWriter_Solid_Init(TPixelWriter_Solid* self, TPixelMapView* in_target, slim_int in_color, TWWWPixelMap* in_mask, TFXPTransform* in_tm, TFXPRect* in_rect);
void TPixelWriter_Solid_Tidy(TPixelWriter_Solid* self);
slim_bool TPixelWriter_Image_Init(TPixelWriter_Image* self, TPixelMapView* in_target, TWWWPixelMap* in_source, TFXPTransform* in_tm, TFXPRect* in_rect);
void TPixelWriter_Image_Tidy(TPixelWriter_Image* self);
slim_bool TPixelWriter_LGrad_Init(TPixelWriter_LGrad* self, TPixelMapView* in_target, slim_int in_spread, TWWWPixelMap* in_table, TFXPTuple* in_origin, TFXPTuple* in_dir, TFXPTransform* in_tm, TColor in_first_stop_color, TColor in_last_stop_color);
void TPixelWriter_LGrad_Tidy(TPixelWriter_LGrad* self);
void TMonoSegment_Set(TMonoSegment* self, TFXPTuple* in_head, TFXPTuple* in_tail);
void TMonoSegment_Update(TMonoSegment* self, slim_fxp in_iy);
slim_bool MonoSegment_ArrayAppend(TLinearArray* in_segs, TFXPTuple* in_points, slim_int in_len);
slim_bool MonoSegment_PtrArrayAppend(TLinearArray* inout_seg_ptrs, TMonoSegment* in_seg, slim_int in_seg_len);
slim_fxp MonoSegment_PtrArrayMaxY(TLinearArray* in_segs);
slim_fxp MonoSegment_PtrArrayMinY(TLinearArray* in_segs);
slim_bool MonoSegment_SortPtrsX(TMonoSegment **in_seg, slim_int in_len, slim_int in_offset);
void TActiveSegList_Set(TActiveSegList* self, TMonoSegment** in_head, slim_int in_len);
void TActiveSegList_UpdateSegments(TActiveSegList* self, slim_fxp in_y);
slim_bool TActiveSegList_UpdateList(TActiveSegList* self, slim_fxp in_y, slim_fxp* out_next);
slim_bool TActiveSegList_PrepareScan(TActiveSegList* self, slim_fxp in_start_y, slim_fxp in_step);
slim_bool TRasterizeCookie_Initialize(TRasterizeCookie* self);
void TRasterizeCookie_Finalize(TRasterizeCookie* self);
slim_bool TRasterizeCookie_SetClip(TRasterizeCookie* self, TRect* in_clip);
slim_bool TRasterizeCookie_SetScreenWidth(TRasterizeCookie* self, slim_int in_width);
void TRasterizeCookie_Clear(TRasterizeCookie* self);
slim_bool TRasterizeCookie_PushPolygon(TRasterizeCookie* self, TFXPTuple* in_p, slim_int in_p_len);
slim_bool TRasterizeCookie_Start(TRasterizeCookie* self);
void TRasterizeCookie_End(TRasterizeCookie* self);
void TRasterizeCookie_ClearLineBuffer(TRasterizeCookie* self);
void TRasterizeCookie_ClearScanBuffer(TRasterizeCookie* self);
slim_int TPainter_RasterizeSimple(TPainter *self, TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_opacity in_opacity, TRect *in_clip, slim_word in_wc_mask, slim_int in_obj_x, slim_int in_obj_y);
slim_int TPainter_RasterizeMiddle(TPainter *self, TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_opacity in_opacity, TRect *in_clip, slim_word in_wc_mask, slim_int in_obj_x, slim_int in_obj_y);
slim_int TPainter_RasterizeSmooth(TPainter *self, TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_opacity in_opacity, TRect *in_clip, slim_word in_wc_mask, slim_int in_obj_x, slim_int in_obj_y);
slim_bool Painter_Initialize(TPainterClass* in_cls, TTree* in_allocator);
void Painter_Finalize(TPainterClass* in_cls);
void Painter_ClearCookie(TPainterClass* in_cls);
void Painter_ClearGradientTable(TPainterClass* in_cls);
void Painter_SetPixelMapClasses(TPainterClass* in_cls, TWWWPixelMapClassPool* in_clses);
slim_bool TPainter_Initialize(TPainterClass* in_cls, TPainter* self);
void TPainter_Finalize(TPainter* self);
slim_bool TPainter_PushPolygon(TPainter* self, TFXPTuple* in_p, slim_int in_len);
slim_bool TPainter_StartPaint(TPainter* self);
void TPainter_EndPaint(TPainter* self);
slim_int TPainter_Paint(TPainter *self, TPaintSpecifier *in_spec, TPixelMapView *in_target, TPixelMapView *in_cache, slim_int in_x, slim_int in_y);
slim_bool PathTess_HandleMiter(TFXPTuple* in_n0, TFXPTuple* in_n1, slim_fxp in_limit, TFXPTuple* out_nm);
slim_int TPathLiner_Tesselate(TPathLiner* self, TLineSpecifier* in_spec, TFXPCodeIterator* in_path_iter, TFXPCodeBuilder* in_vert_buider);
slim_fxp PathLiner_MakeDash_Distance(TFXPVertex* in_v, slim_int in_i, slim_int in_j);
slim_int PathLiner_MakeDash_Forward(TFXPVertex* in_v, slim_int in_v_len, slim_fxp in_fwd, slim_int in_vi, slim_fxp in_imod, slim_int* out_vj, slim_fxp* out_jmod);
slim_int PathLiner_MakeDash_VertPrev(TFXPVertex* in_v, slim_int in_vi);
void PathLiner_ZapDuplicate(TFXPVertex** inout_v, slim_int* inout_vlen);
slim_bool PathLiner_Initialize(TPathLinerClass* in_cls, slim_int in_depth_limit, slim_fxp in_vert_distance);
void PathLiner_Finalize(TPathLinerClass* in_cls);
slim_bool TPathLiner_Initialize(TPathLinerClass* in_cls, TPathLiner* self, TFXPTransform* in_tm, slim_bool in_split_segs, slim_bool in_need_normal);
void TPathLiner_Finalize(TPathLiner* self);
slim_int TPathLiner_Translate(TPathLiner* self, TLineSpecifier* in_spec, TPathLinerStream* in_strm);
slim_bool EAGLEDraw_Initialize(TEAGLEDrawClass* in_cls);
void EAGLEDraw_Finalize(TEAGLEDrawClass* in_cls);
void EAGLEDraw_SetPixelMapClasses(TEAGLEDrawClass* in_cls, TWWWPixelMapClassPool* in_clses);
void EAGLEDraw_SetTextDraw(TEAGLEDrawClass* in_cls, TEAGLETextDraw* in_draw);
void EAGLEDraw_ClearGradientTable(TEAGLEDrawClass* in_cls);
slim_int PathLiner_MakePathVerts(TPathLinerClass* in_cls, TFXPCodeClass* in_pcls, TFXPCode* in_path, slim_bool in_split, TFXPCodeClass* out_vcls, TFXPCode* out_verts);
void PathLiner_DeletePathVerts(TPathLinerClass* in_cls, TFXPCodeClass* in_vcls, TFXPCode* in_verts);
slim_bool TEAGLEDraw_Initialize(TEAGLEDrawClass* in_cls, TEAGLEDraw* self);
void TEAGLEDraw_Finalize(TEAGLEDraw* self);
void EAGLEDraw_TRect_IncludeTuples(TFXPTuple* in_t, slim_int in_len, TRect* out_rect);
slim_bool EAGLEDraw_TRect_IsSafeRange(TRect* in_rect, TFXPTransform* in_trfm);
void EAGLEDraw_TRect_IncludeMapped(TRect* in_rect, TFXPTransform* in_trfm, TRect* out_rect);
void EAGLEDraw_TRect_IncludePolygons(TFXPCodeClass* in_cls, TFXPCode* in_code, TRect* out_rect);
slim_int TEAGLEDraw_TranslatePath(TEAGLEDraw* self, TPathLinerStream* in_strm);
slim_int TEAGLEDraw_PathLocalBound(TEAGLEDraw* self, TFXPCodeClass* in_ccls, TFXPCode* in_code, TFXPTransform *in_tm, TRect* out_fill_bound, TRect* out_strk_bound, TRect* out_trfm_fill_bound, TRect* out_trfm_strk_bound);
slim_int TEAGLEDraw_DrawPath(TEAGLEDraw* self, TFXPCodeClass* in_ccls, TFXPCode* in_code, TPixelMapView* in_targets, slim_int in_target_len, TRect* out_dirty);
slim_int TEAGLEDraw_DrawPath_Opacity(TEAGLEDraw* self, TFXPCodeClass* in_ccls, TFXPCode* in_code, TPixelMapView* in_targets, slim_int in_target_len, TScreenBoundPixelMap *in_cache, TRect* out_dirty);
slim_int TEAGLEDraw_DrawRect(TEAGLEDraw *self, TRect *in_rect, TPixelMapView *in_targets, slim_int in_target_len, TRect *out_dirty);
slim_int TEAGLEDraw_TextLocalBound(TEAGLEDraw* self, TEAGLETextDrawContext in_dc, slim_int in_charset, slim_fxp in_x, slim_fxp in_y, slim_fxp in_r, slim_char* in_s, slim_int in_len, TRect* out_bound, slim_int* out_width);
slim_fxp EAGLEDraw_ComputeScreenFont(TFXPTransform* in_tm, slim_int in_size);
slim_int TEAGLEDraw_DrawText(TEAGLEDraw* self, TEAGLETextDrawContext in_dc, slim_int in_charset, slim_fxp in_x, slim_fxp in_y, slim_fxp in_r, slim_char* in_s, slim_int in_len, TPixelMapView* in_targets, slim_int in_target_len, TRect* out_dirty);
void TEAGLEDraw_SetPaint_None(TEAGLEDraw* self, slim_int in_target);
void TEAGLEDraw_SetPaint_Solid(TEAGLEDraw* self, slim_int in_target, TColor in_color);
void TEAGLEDraw_SetPaint_Image(TEAGLEDraw* self, slim_int in_target, TWWWPixelMap* in_pixmap, TFXPTransform* in_tm, TFXPRect* in_rect);
void TEAGLEDraw_SetPaint_MaskSolid(TEAGLEDraw* self, slim_int in_target, TWWWPixelMap* in_pixmap, TFXPTransform* in_tm, TFXPRect* in_rect, TColor in_color);
void TEAGLEDraw_SetPaint_LGrad(TEAGLEDraw* self, slim_int in_target, slim_int in_spread, TGradientStop* in_stops, slim_int in_stop_len, TFXPTuple* in_origin, TFXPTuple* in_dir, TFXPTransform* in_tm);
void TEAGLEDraw_SetPaint_RGrad(TEAGLEDraw* self, slim_int in_target, slim_int in_spread, TGradientStop* in_stops, slim_int in_stop_len, TFXPTuple* in_origin, slim_fxp in_radius, TFXPTuple* in_focal, TFXPTransform* in_tm, slim_int in_num);
slim_int TEAGLEDraw_PointInPath(TEAGLEDraw* self, TFXPCodeClass* in_ccls, TFXPCode* in_code, slim_fxp in_x, slim_fxp in_y);
#endif /* SLIM_CONFIG_USE_EAGLE */

/* slim_eagle_nf_textdraw.c */

