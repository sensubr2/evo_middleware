/* WEBGL.h: interface for the WEBGL class.
   //
   /////////////////////////////////////////////////////////////////////*/
#if !defined(AFX_WEBGLCONST_H__BB1C9634_2756_4CE1_8578_EA32A3E0E6A3__INCLUDED_)
#define AFX_WEBGLCONST_H__BB1C9634_2756_4CE1_8578_EA32A3E0E6A3__INCLUDED_

enum TU_ENUM_ {
/* ClearBufferMask */
	WEBGL_DEPTH_BUFFER_BIT               = 0x00000100,
	WEBGL_STENCIL_BUFFER_BIT             = 0x00000400,
	WEBGL_COLOR_BUFFER_BIT               = 0x00004000,

/* BeginMode */
	WEBGL_POINTS                         = 0x0000,
	WEBGL_LINES                          = 0x0001,
	WEBGL_LINE_LOOP                      = 0x0002,
	WEBGL_LINE_STRIP                     = 0x0003,
	WEBGL_TRIANGLES                      = 0x0004,
	WEBGL_TRIANGLE_STRIP                 = 0x0005,
	WEBGL_TRIANGLE_FAN                   = 0x0006,

/* AlphaFunction (not supported in ES20) */
/*      NEVER */
/*      LESS */
/*      EQUAL */
/*      LEQUAL */
/*      GREATER */
/*      NOTEQUAL */
/*      GEQUAL */
/*      ALWAYS */

/* BlendingFactorDest */
	WEBGL_ZERO                           = 0,
	WEBGL_ONE                            = 1,
	WEBGL_SRC_COLOR                      = 0x0300,
	WEBGL_ONE_MINUS_SRC_COLOR            = 0x0301,
	WEBGL_SRC_ALPHA                      = 0x0302,
	WEBGL_ONE_MINUS_SRC_ALPHA            = 0x0303,
	WEBGL_DST_ALPHA                      = 0x0304,
	WEBGL_ONE_MINUS_DST_ALPHA            = 0x0305,

/* BlendingFactorSrc */
/*      ZERO */
/*      ONE */
	WEBGL_DST_COLOR                      = 0x0306,
	WEBGL_ONE_MINUS_DST_COLOR            = 0x0307,
	WEBGL_SRC_ALPHA_SATURATE             = 0x0308,
/*      SRC_ALPHA */
/*      ONE_MINUS_SRC_ALPHA */
/*      DST_ALPHA */
/*      ONE_MINUS_DST_ALPHA */

/* BlendEquationSeparate */
	WEBGL_FUNC_ADD                       = 0x8006,
	WEBGL_BLEND_EQUATION                 = 0x8009,
	WEBGL_BLEND_EQUATION_RGB             = 0x8009, /* same as BLEND_EQUATION */
	WEBGL_BLEND_EQUATION_ALPHA           = 0x883D,

/* BlendSubtract */
	WEBGL_FUNC_SUBTRACT                  = 0x800A,
	WEBGL_FUNC_REVERSE_SUBTRACT          = 0x800B,

/* Separate Blend Functions */
	WEBGL_BLEND_DST_RGB                  = 0x80C8,
	WEBGL_BLEND_SRC_RGB                  = 0x80C9,
	WEBGL_BLEND_DST_ALPHA                = 0x80CA,
	WEBGL_BLEND_SRC_ALPHA                = 0x80CB,
	WEBGL_CONSTANT_COLOR                 = 0x8001,
	WEBGL_ONE_MINUS_CONSTANT_COLOR       = 0x8002,
	WEBGL_CONSTANT_ALPHA                 = 0x8003,
	WEBGL_ONE_MINUS_CONSTANT_ALPHA       = 0x8004,
	WEBGL_BLEND_COLOR                    = 0x8005,

/* Buffer Objects */
	WEBGL_ARRAY_BUFFER                   = 0x8892,
	WEBGL_ELEMENT_ARRAY_BUFFER           = 0x8893,
	WEBGL_ARRAY_BUFFER_BINDING           = 0x8894,
	WEBGL_ELEMENT_ARRAY_BUFFER_BINDING   = 0x8895,

	WEBGL_STREAM_DRAW                    = 0x88E0,
	WEBGL_STATIC_DRAW                    = 0x88E4,
	WEBGL_DYNAMIC_DRAW                   = 0x88E8,

	WEBGL_BUFFER_SIZE                    = 0x8764,
	WEBGL_BUFFER_USAGE                   = 0x8765,

	WEBGL_CURRENT_VERTEX_ATTRIB          = 0x8626,

/* CullFaceMode */
	WEBGL_FRONT                          = 0x0404,
	WEBGL_BACK                           = 0x0405,
	WEBGL_FRONT_AND_BACK                 = 0x0408,

/* DepthFunction */
/*      NEVER */
/*      LESS */
/*      EQUAL */
/*      LEQUAL */
/*      GREATER */
/*      NOTEQUAL */
/*      GEQUAL */
/*      ALWAYS */

/* EnableCap */
	WEBGL_TEXTURE_2D                     = 0x0DE1,
	WEBGL_CULL_FACE                      = 0x0B44,
	WEBGL_BLEND                          = 0x0BE2,
	WEBGL_DITHER                         = 0x0BD0,
	WEBGL_STENCIL_TEST                   = 0x0B90,
	WEBGL_DEPTH_TEST                     = 0x0B71,
	WEBGL_SCISSOR_TEST                   = 0x0C11,
	WEBGL_POLYGON_OFFSET_FILL            = 0x8037,
	WEBGL_SAMPLE_ALPHA_TO_COVERAGE       = 0x809E,
	WEBGL_SAMPLE_COVERAGE                = 0x80A0,

/* ErrorCode */
	WEBGL_NO_ERROR                       = 0,
	WEBGL_INVALID_ENUM                   = 0x0500,
	WEBGL_INVALID_VALUE                  = 0x0501,
	WEBGL_INVALID_OPERATION              = 0x0502,
	WEBGL_OUT_OF_MEMORY                  = 0x0505,

/* FrontFaceDirection */
	WEBGL_CW                             = 0x0900,
	WEBGL_CCW                            = 0x0901,

/* GetPName */
	WEBGL_LINE_WIDTH                     = 0x0B21,
	WEBGL_ALIASED_POINT_SIZE_RANGE       = 0x846D,
	WEBGL_ALIASED_LINE_WIDTH_RANGE       = 0x846E,
	WEBGL_CULL_FACE_MODE                 = 0x0B45,
	WEBGL_FRONT_FACE                     = 0x0B46,
	WEBGL_DEPTH_RANGE                    = 0x0B70,
	WEBGL_DEPTH_WRITEMASK                = 0x0B72,
	WEBGL_DEPTH_CLEAR_VALUE              = 0x0B73,
	WEBGL_DEPTH_FUNC                     = 0x0B74,
	WEBGL_STENCIL_CLEAR_VALUE            = 0x0B91,
	WEBGL_STENCIL_FUNC                   = 0x0B92,
	WEBGL_STENCIL_FAIL                   = 0x0B94,
	WEBGL_STENCIL_PASS_DEPTH_FAIL        = 0x0B95,
	WEBGL_STENCIL_PASS_DEPTH_PASS        = 0x0B96,
	WEBGL_STENCIL_REF                    = 0x0B97,
	WEBGL_STENCIL_VALUE_MASK             = 0x0B93,
	WEBGL_STENCIL_WRITEMASK              = 0x0B98,
	WEBGL_STENCIL_BACK_FUNC              = 0x8800,
	WEBGL_STENCIL_BACK_FAIL              = 0x8801,
	WEBGL_STENCIL_BACK_PASS_DEPTH_FAIL   = 0x8802,
	WEBGL_STENCIL_BACK_PASS_DEPTH_PASS   = 0x8803,
	WEBGL_STENCIL_BACK_REF               = 0x8CA3,
	WEBGL_STENCIL_BACK_VALUE_MASK        = 0x8CA4,
	WEBGL_STENCIL_BACK_WRITEMASK         = 0x8CA5,
	WEBGL_VIEWPORT                       = 0x0BA2,
	WEBGL_SCISSOR_BOX                    = 0x0C10,
/*      SCISSOR_TEST */
	WEBGL_COLOR_CLEAR_VALUE              = 0x0C22,
	WEBGL_COLOR_WRITEMASK                = 0x0C23,
	WEBGL_UNPACK_ALIGNMENT               = 0x0CF5,
	WEBGL_PACK_ALIGNMENT                 = 0x0D05,
	WEBGL_MAX_TEXTURE_SIZE               = 0x0D33,
	WEBGL_MAX_VIEWPORT_DIMS              = 0x0D3A,
	WEBGL_SUBPIXEL_BITS                  = 0x0D50,
	WEBGL_RED_BITS                       = 0x0D52,
	WEBGL_GREEN_BITS                     = 0x0D53,
	WEBGL_BLUE_BITS                      = 0x0D54,
	WEBGL_ALPHA_BITS                     = 0x0D55,
	WEBGL_DEPTH_BITS                     = 0x0D56,
	WEBGL_STENCIL_BITS                   = 0x0D57,
	WEBGL_POLYGON_OFFSET_UNITS           = 0x2A00,
/*      POLYGON_OFFSET_FILL */
	WEBGL_POLYGON_OFFSET_FACTOR          = 0x8038,
	WEBGL_TEXTURE_BINDING_2D             = 0x8069,
	WEBGL_SAMPLE_BUFFERS                 = 0x80A8,
	WEBGL_SAMPLES                        = 0x80A9,
	WEBGL_SAMPLE_COVERAGE_VALUE          = 0x80AA,
	WEBGL_SAMPLE_COVERAGE_INVERT         = 0x80AB,

/* GetTextureParameter */
/*      TEXTURE_MAG_FILTER */
/*      TEXTURE_MIN_FILTER */
/*      TEXTURE_WRAP_S */
/*      TEXTURE_WRAP_T */

	WEBGL_NUM_COMPRESSED_TEXTURE_FORMATS = 0x86A2,
	WEBGL_COMPRESSED_TEXTURE_FORMATS     = 0x86A3,

/* HintMode */
	WEBGL_DONT_CARE                      = 0x1100,
	WEBGL_FASTEST                        = 0x1101,
	WEBGL_NICEST                         = 0x1102,

/* HintTarget */
	WEBGL_GENERATE_MIPMAP_HINT            = 0x8192,

/* DataType */
	WEBGL_BYTE                           = 0x1400,
	WEBGL_UNSIGNED_BYTE                  = 0x1401,
	WEBGL_SHORT                          = 0x1402,
	WEBGL_UNSIGNED_SHORT                 = 0x1403,
	WEBGL_INT                            = 0x1404,
	WEBGL_UNSIGNED_INT                   = 0x1405,
	WEBGL_FLOAT                          = 0x1406,
	WEBGL_FIXED							 = 0x140c,

/* PixelFormat */
	WEBGL_DEPTH_COMPONENT                = 0x1902,
	WEBGL_ALPHA                          = 0x1906,
	WEBGL_RGB                            = 0x1907,
	WEBGL_RGBA                           = 0x1908,
	WEBGL_LUMINANCE                      = 0x1909,
	WEBGL_LUMINANCE_ALPHA                = 0x190A,

/* PixelType */
/*      UNSIGNED_BYTE */
	WEBGL_UNSIGNED_SHORT_4_4_4_4         = 0x8033,
	WEBGL_UNSIGNED_SHORT_5_5_5_1         = 0x8034,
	WEBGL_UNSIGNED_SHORT_5_6_5           = 0x8363,

/* Shaders */
	WEBGL_FRAGMENT_SHADER                  = 0x8B30,
	WEBGL_VERTEX_SHADER                    = 0x8B31,
	WEBGL_MAX_VERTEX_ATTRIBS               = 0x8869,
	WEBGL_MAX_VERTEX_UNIFORM_VECTORS       = 0x8DFB,
	WEBGL_MAX_VARYING_VECTORS              = 0x8DFC,
	WEBGL_MAX_COMBINED_TEXTURE_IMAGE_UNITS = 0x8B4D,
	WEBGL_MAX_VERTEX_TEXTURE_IMAGE_UNITS   = 0x8B4C,
	WEBGL_MAX_TEXTURE_IMAGE_UNITS          = 0x8872,
	WEBGL_MAX_FRAGMENT_UNIFORM_VECTORS     = 0x8DFD,
	WEBGL_SHADER_TYPE                      = 0x8B4F,
	WEBGL_DELETE_STATUS                    = 0x8B80,
	WEBGL_LINK_STATUS                      = 0x8B82,
	WEBGL_VALIDATE_STATUS                  = 0x8B83,
	WEBGL_ATTACHED_SHADERS                 = 0x8B85,
	WEBGL_ACTIVE_UNIFORMS                  = 0x8B86,
	WEBGL_ACTIVE_UNIFORM_MAX_LENGTH        = 0x8B87,
	WEBGL_ACTIVE_ATTRIBUTES                = 0x8B89,
	WEBGL_ACTIVE_ATTRIBUTE_MAX_LENGTH      = 0x8B8A,
	WEBGL_SHADING_LANGUAGE_VERSION         = 0x8B8C,
	WEBGL_CURRENT_PROGRAM                  = 0x8B8D,

/* StencilFunction */
	WEBGL_NEVER                          = 0x0200,
	WEBGL_LESS                           = 0x0201,
	WEBGL_EQUAL                          = 0x0202,
	WEBGL_LEQUAL                         = 0x0203,
	WEBGL_GREATER                        = 0x0204,
	WEBGL_NOTEQUAL                       = 0x0205,
	WEBGL_GEQUAL                         = 0x0206,
	WEBGL_ALWAYS                         = 0x0207,

/* StencilOp */
/*      ZERO */
	WEBGL_KEEP                           = 0x1E00,
	WEBGL_REPLACE                        = 0x1E01,
	WEBGL_INCR                           = 0x1E02,
	WEBGL_DECR                           = 0x1E03,
	WEBGL_INVERT                         = 0x150A,
	WEBGL_INCR_WRAP                      = 0x8507,
	WEBGL_DECR_WRAP                      = 0x8508,

/* StringName */
	WEBGL_VENDOR                         = 0x1F00,
	WEBGL_RENDERER                       = 0x1F01,
	WEBGL_VERSION                        = 0x1F02,

/* TextureMagFilter */
	WEBGL_NEAREST                        = 0x2600,
	WEBGL_LINEAR                         = 0x2601,

/* TextureMinFilter */
/*      NEAREST */
/*      LINEAR */
	WEBGL_NEAREST_MIPMAP_NEAREST         = 0x2700,
	WEBGL_LINEAR_MIPMAP_NEAREST          = 0x2701,
	WEBGL_NEAREST_MIPMAP_LINEAR          = 0x2702,
	WEBGL_LINEAR_MIPMAP_LINEAR           = 0x2703,

/* TextureParameterName */
	WEBGL_TEXTURE_MAG_FILTER             = 0x2800,
	WEBGL_TEXTURE_MIN_FILTER             = 0x2801,
	WEBGL_TEXTURE_WRAP_S                 = 0x2802,
	WEBGL_TEXTURE_WRAP_T                 = 0x2803,

/* TextureTarget */
/*      TEXTURE_2D */
	WEBGL_TEXTURE                        = 0x1702,

	WEBGL_TEXTURE_CUBE_MAP               = 0x8513,
	WEBGL_TEXTURE_BINDING_CUBE_MAP       = 0x8514,
	WEBGL_TEXTURE_CUBE_MAP_POSITIVE_X    = 0x8515,
	WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_X    = 0x8516,
	WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Y    = 0x8517,
	WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Y    = 0x8518,
	WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Z    = 0x8519,
	WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Z    = 0x851A,
	WEBGL_MAX_CUBE_MAP_TEXTURE_SIZE      = 0x851C,


/* TextureUnit */
	WEBGL_TEXTURE0                       = 0x84C0,
	WEBGL_TEXTURE1                       = 0x84C1,
	WEBGL_TEXTURE2                       = 0x84C2,
	WEBGL_TEXTURE3                       = 0x84C3,
	WEBGL_TEXTURE4                       = 0x84C4,
	WEBGL_TEXTURE5                       = 0x84C5,
	WEBGL_TEXTURE6                       = 0x84C6,
	WEBGL_TEXTURE7                       = 0x84C7,
	WEBGL_TEXTURE8                       = 0x84C8,
	WEBGL_TEXTURE9                       = 0x84C9,
	WEBGL_TEXTURE10                      = 0x84CA,
	WEBGL_TEXTURE11                      = 0x84CB,
	WEBGL_TEXTURE12                      = 0x84CC,
	WEBGL_TEXTURE13                      = 0x84CD,
	WEBGL_TEXTURE14                      = 0x84CE,
	WEBGL_TEXTURE15                      = 0x84CF,
	WEBGL_TEXTURE16                      = 0x84D0,
	WEBGL_TEXTURE17                      = 0x84D1,
	WEBGL_TEXTURE18                      = 0x84D2,
	WEBGL_TEXTURE19                      = 0x84D3,
	WEBGL_TEXTURE20                      = 0x84D4,
	WEBGL_TEXTURE21                      = 0x84D5,
	WEBGL_TEXTURE22                      = 0x84D6,
	WEBGL_TEXTURE23                      = 0x84D7,
	WEBGL_TEXTURE24                      = 0x84D8,
	WEBGL_TEXTURE25                      = 0x84D9,
	WEBGL_TEXTURE26                      = 0x84DA,
	WEBGL_TEXTURE27                      = 0x84DB,
	WEBGL_TEXTURE28                      = 0x84DC,
	WEBGL_TEXTURE29                      = 0x84DD,
	WEBGL_TEXTURE30                      = 0x84DE,
	WEBGL_TEXTURE31                      = 0x84DF,
	WEBGL_ACTIVE_TEXTURE                 = 0x84E0,


/* TextureWrapMode */
	WEBGL_REPEAT                         = 0x2901,
	WEBGL_CLAMP_TO_EDGE                  = 0x812F,
	WEBGL_MIRRORED_REPEAT                = 0x8370,

/* Uniform Types */
	WEBGL_FLOAT_VEC2                     = 0x8B50,
	WEBGL_FLOAT_VEC3                     = 0x8B51,
	WEBGL_FLOAT_VEC4                     = 0x8B52,
	WEBGL_INT_VEC2                       = 0x8B53,
	WEBGL_INT_VEC3                       = 0x8B54,
	WEBGL_INT_VEC4                       = 0x8B55,
	WEBGL_BOOL                           = 0x8B56,
	WEBGL_BOOL_VEC2                      = 0x8B57,
	WEBGL_BOOL_VEC3                      = 0x8B58,
	WEBGL_BOOL_VEC4                      = 0x8B59,
	WEBGL_FLOAT_MAT2                     = 0x8B5A,
	WEBGL_FLOAT_MAT3                     = 0x8B5B,
	WEBGL_FLOAT_MAT4                     = 0x8B5C,
	WEBGL_SAMPLER_2D                     = 0x8B5E,
	WEBGL_SAMPLER_CUBE                   = 0x8B60,

/* Vertex Arrays */
	WEBGL_VERTEX_ATTRIB_ARRAY_ENABLED        = 0x8622,
	WEBGL_VERTEX_ATTRIB_ARRAY_SIZE           = 0x8623,
	WEBGL_VERTEX_ATTRIB_ARRAY_STRIDE         = 0x8624,
	WEBGL_VERTEX_ATTRIB_ARRAY_TYPE           = 0x8625,
	WEBGL_VERTEX_ATTRIB_ARRAY_NORMALIZED     = 0x886A,
	WEBGL_VERTEX_ATTRIB_ARRAY_POINTER        = 0x8645,
	WEBGL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING = 0x889F,

/* Shader Source */
	WEBGL_COMPILE_STATUS                 = 0x8B81,
	WEBGL_INFO_LOG_LENGTH                = 0x8B84,
	WEBGL_SHADER_SOURCE_LENGTH           = 0x8B88,

/* Shader Precision-Specified Types */
	WEBGL_LOW_FLOAT                      = 0x8DF0,
	WEBGL_MEDIUM_FLOAT                   = 0x8DF1,
	WEBGL_HIGH_FLOAT                     = 0x8DF2,
	WEBGL_LOW_INT                        = 0x8DF3,
	WEBGL_MEDIUM_INT                     = 0x8DF4,
	WEBGL_HIGH_INT                       = 0x8DF5,

/* Framebuffer Object. */
	WEBGL_FRAMEBUFFER                    = 0x8D40,
	WEBGL_RENDERBUFFER                   = 0x8D41,

	WEBGL_RGBA4                          = 0x8056,
	WEBGL_RGB5_A1                        = 0x8057,
	WEBGL_RGB565                         = 0x8D62,
	WEBGL_DEPTH_COMPONENT16              = 0x81A5,
	WEBGL_STENCIL_INDEX                  = 0x1901,
	WEBGL_STENCIL_INDEX8                 = 0x8D48,
	WEBGL_DEPTH_STENCIL                  = 0x84F9,

	WEBGL_RENDERBUFFER_WIDTH             = 0x8D42,
	WEBGL_RENDERBUFFER_HEIGHT            = 0x8D43,
	WEBGL_RENDERBUFFER_INTERNAL_FORMAT   = 0x8D44,
	WEBGL_RENDERBUFFER_RED_SIZE          = 0x8D50,
	WEBGL_RENDERBUFFER_GREEN_SIZE        = 0x8D51,
	WEBGL_RENDERBUFFER_BLUE_SIZE         = 0x8D52,
	WEBGL_RENDERBUFFER_ALPHA_SIZE        = 0x8D53,
	WEBGL_RENDERBUFFER_DEPTH_SIZE        = 0x8D54,
	WEBGL_RENDERBUFFER_STENCIL_SIZE      = 0x8D55,

	WEBGL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE           = 0x8CD0,
	WEBGL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME           = 0x8CD1,
	WEBGL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL         = 0x8CD2,
	WEBGL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE = 0x8CD3,

	WEBGL_COLOR_ATTACHMENT0              = 0x8CE0,
	WEBGL_DEPTH_ATTACHMENT               = 0x8D00,
	WEBGL_STENCIL_ATTACHMENT             = 0x8D20,
	WEBGL_DEPTH_STENCIL_ATTACHMENT       = 0x821A,

	WEBGL_NONE                           = 0,

	WEBGL_FRAMEBUFFER_COMPLETE                      = 0x8CD5,
	WEBGL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT         = 0x8CD6,
	WEBGL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT = 0x8CD7,
	WEBGL_FRAMEBUFFER_INCOMPLETE_DIMENSIONS         = 0x8CD9,
	WEBGL_FRAMEBUFFER_UNSUPPORTED                   = 0x8CDD,

	WEBGL_FRAMEBUFFER_BINDING            = 0x8CA6,
	WEBGL_RENDERBUFFER_BINDING           = 0x8CA7,
	WEBGL_MAX_RENDERBUFFER_SIZE          = 0x84E8,

	WEBGL_INVALID_FRAMEBUFFER_OPERATION  = 0x0506,

/* WebGL-specific enums */
	WEBGL_UNPACK_FLIP_Y_WEBGL            = 0x9240,
	WEBGL_UNPACK_PREMULTIPLY_ALPHA_WEBGL = 0x9241,
	WEBGL_CONTEXT_LOST_WEBGL             = 0x9242,
	WEBGL_UNPACK_COLORSPACE_CONVERSION_WEBGL = 0x9243,
	WEBGL_BROWSER_DEFAULT_WEBGL          = 0x9244,
	WEBGL_EXTENSIONS                     = 0x1F03
};
#define WEBGL_ARRAY_BUFFER_BINDED		  0x00000001
#define WEBGL_ELEMENT_ARRAY_BUFFER_BINDED 0x00000002
#define WEBGL_ANY_BUFFER_BINDED			  0x00000004

#define WEBGL_TEXTURE_2D_NPOT			  0x00000001
#define WEBGL_TEXTURE_CUBE_MAP_NPOT 	  0x00000002
#endif /* !defined(AFX_WEBGL_H__BB1C9634_2756_4CE1_8578_EA32A3E0E6A3__INCLUDED_) */
