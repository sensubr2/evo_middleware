
#ifndef WEBGL_INSTANCE_PEER__H__
#define WEBGL_INSTANCE_PEER__H__
#include <slim/slim.h>
#include <libwww/dom/slim_dom_ext_private.h>
#ifdef SLIM_CONFIG_USE_WEBGL


/*called by TWWWCanvas when new webgl context should be created */
slim_int WebGL_createWebGLInstancePeer(TBrowserPane* in_pane,slim_pix in_canvas_pix, slim_pix in_style_pix, slim_handle* out_hWebGLInstance, TDOMObj in_canvasObj,slim_int in_width,slim_int in_height);

/*called by TWWWCanvas wehn context should be removed*/
void WebGL_deleteWebGLInstancePeer(TWEBGLinstanceID *in_instance);

void WebGL_setWebGLInstancePosPeer(slim_handle in_instance, slim_int posx, slim_int posy,slim_int width,slim_int height);

/*peer for set current opengl context*/
void WebGL_setWebGLInstanceCtxPeer(TWEBGLinstanceID *in_instance);

void WebGL_onJSThreadFinished(TBrowserPane* in_instance);

/*notify webgl instance if redraw is needed*/
void WebGL_notifyWebGLInstancePeer(TWEBGLinstanceID* in_instance);

/*called when canvas removed fram draw*/
void WebGL_onCanvasRemovalPeer(slim_pix in_canvas_pix,TBrowserPane* pane);

/*notify webgl instance if redraw is needed*/
void WebGL_makeSwap();

#endif 
#endif
