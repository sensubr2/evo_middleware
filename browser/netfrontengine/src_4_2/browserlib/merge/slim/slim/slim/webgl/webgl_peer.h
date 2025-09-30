
#include <slim/libwww.h>
#include <slim/webgl/webgl_const.h>

#include <libwww/dom/slim_dom_ext_private.h>
#ifdef SLIM_CONFIG_USE_WEBGL
/*webgl function peer delcaration*/

slim_int webglGetContextAttrPremultipledAlphaPeer(TWEBGLinstanceID* in_instanceID);
slim_int webglGetContextAttrAlphaPeer(TWEBGLinstanceID* in_instanceID);
slim_int webglGetContextAttrDepthPeer(TWEBGLinstanceID* in_instanceID);
slim_int webglGetContextAttrStencilPeer(TWEBGLinstanceID* in_instanceID);
slim_int webglGetContextAttrAntialiasPeer(TWEBGLinstanceID* in_instanceID);
slim_int webglGetContextAttrPreserveDrawingBufferPeer(TWEBGLinstanceID* in_instanceID);
void webGLIgetSupportedExtensionsPeer(slim_char* out_extensions);
slim_int webGLgetExtensionPeer(TWEBGLinstanceID* in_instanceID,slim_char* name);
slim_int webGLisContextLostPeer(TWEBGLinstanceID* in_instanceID);
void webGLbindBufferPeer(TWEBGLinstanceID* in_instanceID,slim_int target, slim_int buffer);
void webGLdrawArraysPeer(TWEBGLinstanceID* in_instanceID,slim_int mode, slim_int first, slim_int count);
void webGLdrawElementsPeer(TWEBGLinstanceID* in_instanceID,slim_int mode, slim_int count, slim_int type, slim_int offset);
#endif
