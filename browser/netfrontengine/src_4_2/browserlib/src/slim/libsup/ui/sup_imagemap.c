/*
	sup_imagemap.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/sup/imagemap.h>

slim_int
TBrowserPane_Sup_ImageMapInfo(TBrowserPane *self, TRect *out_rect)
{
	TPageDepot *depot;
	slim_pix anchor_target, image_target, image_listener;
	TPageEventTarget *focus_target;
	slim_int target_flag;
	TPageEventListener *event_listener;

	TPageEditor *editor;
	slim_pix inline_pix, elem_pix, image_item_pix;
	TEditorItem *item;
	TPageEditorTraverse trav;
	slim_pix image_elem = slim_pix_nil;
	TEditorStyle_InlineEx *styleex;

	slim_int type = SUP_IMAGEMAP_NONE;

	anchor_target = self->fFocusedEventTarget;
	if (anchor_target == slim_pix_nil) return type;

	editor = TBrowserPane_PageEditor(self);
	depot = TBrowserPane_PageDepot(self);

	elem_pix = slim_pix_nil; target_flag = 0;
	focus_target = TPageDepot_LocateItem(depot, anchor_target);
	if (focus_target->fCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET) {
		elem_pix = focus_target->fEditorElement;
		target_flag = focus_target->fEventTargetFlag;
	}
	TPageDepot_UnlocateItem(depot, anchor_target);
	if (elem_pix == slim_pix_nil) return type;

	if (target_flag & SLIM_PAGEEVENT_TARGET_IMAGE_INPUT) {
		image_elem = elem_pix;
		type = SUP_IMAGEMAP_INPUT;
	} else if (target_flag & SLIM_PAGEEVENT_TARGET_HASIMAGE) {
		TPageEditorTraverse_Initialize(&trav, elem_pix, SLIM_DOWN);
		while (image_elem == slim_pix_nil) {
			slim_pix pix;
			slim_int dir;

			if (TPageEditorTraverse_Visited(&trav, elem_pix, SLIM_UP)) {
				break;
			}
			TPageEditorTraverse_Next(&trav, &editor->fTree.fBase, &pix, &dir);
			if (dir != SLIM_DOWN) continue;

			item = TPageEditor_LocateItem(editor, pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT &&
				(image_target = item->uElement.fEventTarget) != slim_pix_nil) {

				image_listener = TPageDepot_FirstChild(depot, image_target);
				while (image_listener != slim_pix_nil &&
					   image_elem == slim_pix_nil) {
					event_listener = TPageDepot_LocateItem(depot, image_listener);
					if (event_listener->uObject.fEventListenerType == 
						SLIM_PAGEEVENT_LISTENER_TYPE_ISMAPANCHOR) {
						image_elem = pix;
						type = SUP_IMAGEMAP_ISMAP;
					}
					TPageDepot_UnlocateItem(depot, image_listener);
					image_listener = TPageDepot_NextItem(depot, image_listener);
				}
			}
			TPageEditor_UnlocateItem(editor, pix);
		}
	}
	if (image_elem == slim_pix_nil) 
		return SUP_IMAGEMAP_NONE;

	item = TPageEditor_LocateItem(editor, image_elem);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
	inline_pix = item->uElement.fBox;
	TPageEditor_UnlocateItem(editor, image_elem);

	item = TPageEditor_LocateItem(editor, inline_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	image_item_pix = item->uInline.fParagraphItem;
	TPageEditor_UnlocateItem(editor, inline_pix);
	if (image_item_pix) slim_false;

	item = TPageEditor_LocateItem(editor, image_item_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_IMAGE);
	*out_rect = item->uImage.fRect;
	TPageEditor_UnlocateItem(editor, image_item_pix);

	styleex = TPageEditor_LocateInlineStyleEx(editor, inline_pix);
	TRect_InsetEdges(out_rect,
					 styleex->fBorderWidth[SLIM_STYLE_TOP] + 
					 styleex->fMargin[SLIM_STYLE_TOP] + 
					 styleex->fPadding[SLIM_STYLE_TOP],	
					 styleex->fBorderWidth[SLIM_STYLE_RIGHT] + 
					 styleex->fMargin[SLIM_STYLE_RIGHT] + 
					 styleex->fPadding[SLIM_STYLE_RIGHT],	
					 styleex->fBorderWidth[SLIM_STYLE_BOTTOM] + 
					 styleex->fMargin[SLIM_STYLE_BOTTOM] + 
					 styleex->fPadding[SLIM_STYLE_BOTTOM],	
					 styleex->fBorderWidth[SLIM_STYLE_LEFT] + 
					 styleex->fMargin[SLIM_STYLE_LEFT] + 
					 styleex->fPadding[SLIM_STYLE_LEFT]);
	TPageEditor_UnlocateInlineStyleEx(editor, inline_pix);

	TPageEditor_TransCoordToDoc(editor, image_item_pix, 
								&out_rect->fX, &out_rect->fY);
	return type;
}

void 
TBrowserPane_Sup_TransToViewport(TBrowserPane *self,
								 slim_int *inout_x, slim_int *inout_y)
{
	*inout_x -= self->fPageLayout.fDisplayLeft;
	*inout_y -= self->fPageLayout.fDisplayTop;
}
