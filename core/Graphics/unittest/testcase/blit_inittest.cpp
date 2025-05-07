#include "stdafx.h"
#include "testcases.h"
#include "canvasstructure.h"
#include "BaseBlitterStruct.cpp"

using namespace bmock;

namespace Blitter
{
    char blittername[NDS_MAX_DEV_LENGTH]= "/dev/nds/blitter";

    struct TestBlitterCapsV1 : public BlitterCapsV1
    {
    	TestBlitterCapsV1( uint32_t feature, uint32_t  srcFormats, uint32_t  clutPixelFormats, uint32_t  blendingRules, uint32_t  operations, uint32_t  operationListMax )
    	{
    		BlitterCapsV1::features = feature;
    		BlitterCapsV1::srcFormats = srcFormats;
    		BlitterCapsV1::clutPixelFormats = clutPixelFormats;
    		BlitterCapsV1::blendingRules = blendingRules;
    		BlitterCapsV1::operations = operations;
    		BlitterCapsV1::operationListMax = operationListMax;
    	}
    };

	struct TestBlitterCapsEx : public BlitterCapsEx
	{
		TestBlitterCapsEx( uint32_t version, void *capability, uint32_t capabilitySize )
		{
			BlitterCapsEx::version = version;
			BlitterCapsEx::capability = capability;
			BlitterCapsEx::capabilitySize = capabilitySize;
		}
	};

	struct TestBlitterPixelFormatConstraints : public BlitterPixelFormatConstraints
	{
		TestBlitterPixelFormatConstraints( uint32_t  srcFormat, uint32_t  xAlignment, uint32_t  yAlignment, uint32_t  baseAlignment, uint32_t  numBytesPerLineAlignment)
		{
			BlitterPixelFormatConstraints::srcFormat = srcFormat;
			BlitterPixelFormatConstraints::xAlignment = xAlignment;
			BlitterPixelFormatConstraints::yAlignment = yAlignment;
			BlitterPixelFormatConstraints::baseAlignment = baseAlignment;
			BlitterPixelFormatConstraints::numBytesPerLineAlignment = numBytesPerLineAlignment;
		}
	};

	template<class T>
	struct TestBlitterOperationCaps : public BlitterOperationCaps
	{
		TestBlitterOperationCaps(){}
		TestBlitterOperationCaps(uint32_t operationID, const T capability )
			:_capability(capability), tmpDesc(NULL, 0, NULL, 0)
		{
			_capability = capability;
			BlitterOperationCaps::capability = &_capability;
			BlitterOperationCaps::operation = operationID;

		}

		operator void *() //const
		{
			tmpDesc = out_raw_mem((unsigned char*)this,sizeof(BlitterOperationCaps));
			return const_cast<unsigned char*>(tmpDesc.get_ptr());
		}

		T _capability;
	    private:
		in_out_raw_mem_descr<unsigned char> tmpDesc;
	};

	struct TestBlitterFillAreaOperation : public BlitterFillAreaOperationCaps
	{
		TestBlitterFillAreaOperation(){}
		TestBlitterFillAreaOperation( uint32_t dstFormats )
		{
			BlitterFillAreaOperationCaps::dstFormats = dstFormats;
		}
	};

	struct TestBlitterCopyAreaOperation : public BlitterCopyAreaOperationCaps
	{
		TestBlitterCopyAreaOperation(){}
		TestBlitterCopyAreaOperation( uint32_t srcFormat, uint32_t srcClutFormat, uint32_t dstFormatsNoGlobalBlending,
			uint32_t dstFormatsGlobalBlending )
		{
			BlitterCopyAreaOperationCaps::srcFormat = srcFormat;
			BlitterCopyAreaOperationCaps::srcClutFormat = srcClutFormat;
			BlitterCopyAreaOperationCaps::dstFormatsNoGlobalBlending = dstFormatsNoGlobalBlending;
			BlitterCopyAreaOperationCaps::dstFormatsGlobalBlending = dstFormatsGlobalBlending;
		}
	};

	struct TestBlitterResizeAreaOperation : public BlitterResizeAreaOperationCaps
	{
		TestBlitterResizeAreaOperation(){}
		TestBlitterResizeAreaOperation( uint32_t srcFormat, uint32_t srcClutFormat, uint32_t dstFormatsNoGlobalBlending,
			uint32_t dstFormatsGlobalBlending, BlitterScalingCaps scalingCaps )
		{
			BlitterResizeAreaOperationCaps::srcFormat = srcFormat;
			BlitterResizeAreaOperationCaps::srcClutFormat = srcClutFormat;
			BlitterResizeAreaOperationCaps::dstFormatsNoGlobalBlending = dstFormatsNoGlobalBlending;
			BlitterResizeAreaOperationCaps::dstFormatsGlobalBlending = dstFormatsGlobalBlending;
			BlitterResizeAreaOperationCaps::scalingCaps.horizontalDownScaleFactorMax =  scalingCaps.horizontalDownScaleFactorMax;
			BlitterResizeAreaOperationCaps::scalingCaps.horizontalUpScaleFactorMax =  scalingCaps.horizontalUpScaleFactorMax;
			BlitterResizeAreaOperationCaps::scalingCaps.verticalDownScaleFactorMax =  scalingCaps.verticalDownScaleFactorMax;
			BlitterResizeAreaOperationCaps::scalingCaps.verticalUpScaleFactorMax =  scalingCaps.verticalUpScaleFactorMax;
		}
	};

	struct TestBlitterShadeAreaOperation : public BlitterShadeAreaOperationCaps
	{
		TestBlitterShadeAreaOperation(){}
		TestBlitterShadeAreaOperation( uint32_t blendingRule, uint32_t dstFormats )
		{
			BlitterShadeAreaOperationCaps::blendingRule = blendingRule;
			BlitterShadeAreaOperationCaps::dstFormats = dstFormats;
		}
	};

	struct TestBlitterBlendAreaOperation : public BlitterBlendAreaOperationCaps
	{
		TestBlitterBlendAreaOperation(){}
		TestBlitterBlendAreaOperation( uint32_t srcFormat, uint32_t srcClutFormat, uint32_t blendingRule,
			uint32_t dstFormatsNoGlobalBlending, uint32_t dstFormatsGlobalBlending )
		{
			BlitterBlendAreaOperationCaps::srcFormat = srcFormat;
			BlitterBlendAreaOperationCaps::srcClutFormat = srcClutFormat;
			BlitterBlendAreaOperationCaps::blendingRule = blendingRule;
			BlitterBlendAreaOperationCaps::dstFormatsNoGlobalBlending = dstFormatsNoGlobalBlending;
			BlitterBlendAreaOperationCaps::dstFormatsGlobalBlending = dstFormatsGlobalBlending;
		}
	};

	struct TestBlitterScalingCaps : public BlitterScalingCaps
	{
		TestBlitterScalingCaps(){}
		TestBlitterScalingCaps( uint32_t horizontalDownScaleFactorMax, uint32_t horizontalUpScaleFactorMax,
			uint32_t verticalDownScaleFactorMax, uint32_t verticalUpScaleFactorMax )
		{
			BlitterScalingCaps::horizontalDownScaleFactorMax = horizontalDownScaleFactorMax;
			BlitterScalingCaps::horizontalUpScaleFactorMax = horizontalUpScaleFactorMax;
			BlitterScalingCaps::verticalDownScaleFactorMax = verticalDownScaleFactorMax;
			BlitterScalingCaps::verticalUpScaleFactorMax  = verticalUpScaleFactorMax;
		}
	};

	struct TestBlitterResizeAndBlendAreaOpeation : public BlitterResizeAndBlendAreaOperationCaps
	{
		TestBlitterResizeAndBlendAreaOpeation(){}
		TestBlitterResizeAndBlendAreaOpeation( uint32_t srcFormat, uint32_t srcClutFormat, uint32_t blendingRule,
			uint32_t dstFormatsNoGlobalBlending, uint32_t dstFormatsGlobalBlending,
			BlitterScalingCaps scalingCaps )
		{
			BlitterResizeAndBlendAreaOperationCaps::srcFormat = srcFormat;
			BlitterResizeAndBlendAreaOperationCaps::srcClutFormat = srcClutFormat;
			BlitterResizeAndBlendAreaOperationCaps::blendingRule = blendingRule;
			BlitterResizeAndBlendAreaOperationCaps::dstFormatsNoGlobalBlending = dstFormatsNoGlobalBlending;
			BlitterResizeAndBlendAreaOperationCaps::dstFormatsGlobalBlending = dstFormatsGlobalBlending;
			BlitterResizeAndBlendAreaOperationCaps::scalingCaps = scalingCaps;
		}
	};

	struct TestBlitter2SrcResizeAndBlendAreaOpeation : public Blitter2SrcResizeAndBlendAreaOperationCaps
	{
		TestBlitter2SrcResizeAndBlendAreaOpeation(){}
		TestBlitter2SrcResizeAndBlendAreaOpeation( uint32_t src1Format, uint32_t src1ClutFormat, uint32_t src2Format,
			uint32_t src2ClutFormat, uint32_t blendingRule, uint32_t dstFormatsNoGlobalBlending,
			uint32_t dstFormatsGlobalBlending, BlitterScalingCaps  scalingCaps)
		{
			Blitter2SrcResizeAndBlendAreaOperationCaps::src1Format = src1Format;
			Blitter2SrcResizeAndBlendAreaOperationCaps::src1ClutFormat = src1ClutFormat;
			Blitter2SrcResizeAndBlendAreaOperationCaps::src2Format = src2Format;
			Blitter2SrcResizeAndBlendAreaOperationCaps::src2ClutFormat = src2ClutFormat;
			Blitter2SrcResizeAndBlendAreaOperationCaps::blendingRule = blendingRule;
			Blitter2SrcResizeAndBlendAreaOperationCaps::dstFormatsNoGlobalBlending = dstFormatsNoGlobalBlending;
			Blitter2SrcResizeAndBlendAreaOperationCaps::dstFormatsGlobalBlending = dstFormatsGlobalBlending;
			Blitter2SrcResizeAndBlendAreaOperationCaps::scalingCaps.horizontalDownScaleFactorMax = scalingCaps.horizontalDownScaleFactorMax;
		}
	};

	struct TestBlitter2SrcShadeResizeAndBlendAreaOperationCaps : public Blitter2SrcShadeResizeAndBlendAreaOperationCaps
	{
		TestBlitter2SrcShadeResizeAndBlendAreaOperationCaps(){}
		TestBlitter2SrcShadeResizeAndBlendAreaOperationCaps( uint32_t src1Format, uint32_t src1ClutFormat, uint32_t src2Format,
			uint32_t src2ClutFormat, uint32_t blendingRule, uint32_t dstFormatsNoGlobalBlending,
			uint32_t dstFormatsGlobalBlending, BlitterScalingCaps  scalingCaps)
		{
			Blitter2SrcShadeResizeAndBlendAreaOperationCaps::src1Format = src1Format;
			Blitter2SrcShadeResizeAndBlendAreaOperationCaps::src1ClutFormat = src1ClutFormat;
			Blitter2SrcShadeResizeAndBlendAreaOperationCaps::src2Format = src2Format;
			Blitter2SrcShadeResizeAndBlendAreaOperationCaps::src2ClutFormat = src2ClutFormat;
			Blitter2SrcShadeResizeAndBlendAreaOperationCaps::blendingRule = blendingRule;
			Blitter2SrcShadeResizeAndBlendAreaOperationCaps::dstFormatsNoGlobalBlending = dstFormatsNoGlobalBlending;
			Blitter2SrcShadeResizeAndBlendAreaOperationCaps::dstFormatsGlobalBlending = dstFormatsGlobalBlending;
			Blitter2SrcShadeResizeAndBlendAreaOperationCaps::scalingCaps = scalingCaps;
		}
	};
 
	struct blitter_test:BaseBlitterStruct
	{
		blitter_test()
			: capability(1, 0xc0a3, 0, 0x3f, 0xFF, 0x1000),
			caps(BLITTER_CAP_V1, &capability, sizeof(BlitterCapsV1)),
			pixelFormatConstraints(PIXEL_FORMAT_ARGB_8888_PACKED, 1, 1, 4, 4),
			blitterScaleCaps(8, 16384, 8, 16384),
			fillOp(BLITTER_OPERATION_FILL_AREA, TestBlitterFillAreaOperation(0xC0A3)),
			copyOp(BLITTER_OPERATION_COPY_AREA, TestBlitterCopyAreaOperation(0x4000, 0, 0xC080, 0xC080)),
			resizeOp(BLITTER_OPERATION_RESIZE_AREA, TestBlitterResizeAreaOperation(0x4000, 0x0, 0xC080, 0xC080, blitterScaleCaps)),
			shadeOp(BLITTER_OPERATION_SHADE_AREA,TestBlitterShadeAreaOperation(0x00, 0x00)),
			blendOp(BLITTER_OPERATION_BLEND_AREA,TestBlitterBlendAreaOperation(0x4000, 0x0,0x1, 0xC080, 0xC080)),
			resizeBlendOp(BLITTER_OPERATION_RESIZE_AND_BLEND_AREA, TestBlitterResizeAndBlendAreaOpeation(0x4000, 0x0,0x1, 0xC080, 0xC080, blitterScaleCaps)),
			twosrcResizeblendOp(BLITTER_OPERATION_2SRC_RESIZE_AND_BLEND_AREA, TestBlitter2SrcResizeAndBlendAreaOpeation(0x4000, 0x0, 0x4000, 0x0, 0x1, 0xC080, 0xC080, blitterScaleCaps)),
			twosrcShadeOp(BLITTER_OPERATION_2SRC_SHADE_RESIZE_AND_BLEND_AREA, TestBlitter2SrcShadeResizeAndBlendAreaOperationCaps(0x4000, 0x0, 0x4000, 0x0, 0x1, 0xC080, 0xC080, blitterScaleCaps)),
			rc(0),
			expect_fd(3),
			expect_err_fd(-1),
			expect_sem(new(OS_EVENT)),
			expect_err_sem(NULL),
			expect_alloc((void *)malloc(1612)),
			expect_err_alloc(NULL),
			versions(BLITTER_CAP_V1),
			versions0(BLITTER_CAP_V0),
			ver_illegal(5)
		 {
			f_davinciBlit->caps.v1.capsV1.operations = 0xff;
			f_davinciBlit->caps.v1.capsV1.srcFormats = 2;
			f_davinciBlit->caps.v1.capsV1.clutPixelFormats = 0;
			f_davinciBlit->caps.v1.capsV1.blendingRules = 0xFF;
		}
		int rc;
		int expect_fd;
        int expect_err_fd;
        OS_EVENT* expect_sem;
        OS_EVENT* expect_err_sem;
		void *expect_err_alloc;
		void *expect_alloc;
		unsigned int versions, versions0, ver_illegal;
		TestBlitterCapsV1 capability;
		TestBlitterCapsEx caps;
		TestBlitterScalingCaps blitterScaleCaps;

		TestBlitterPixelFormatConstraints pixelFormatConstraints;
		TestBlitterOperationCaps<TestBlitterFillAreaOperation> fillOp;
		TestBlitterOperationCaps<TestBlitterShadeAreaOperation> shadeOp;
		TestBlitterOperationCaps<TestBlitterCopyAreaOperation> copyOp;
		TestBlitterOperationCaps<TestBlitterResizeAreaOperation> resizeOp;
		TestBlitterOperationCaps<TestBlitterBlendAreaOperation> blendOp;
		TestBlitterOperationCaps<TestBlitterResizeAndBlendAreaOpeation> resizeBlendOp;
		TestBlitterOperationCaps<TestBlitter2SrcResizeAndBlendAreaOpeation> twosrcResizeblendOp;
		TestBlitterOperationCaps<TestBlitter2SrcShadeResizeAndBlendAreaOperationCaps> twosrcShadeOp;
	};
/*For Complete source coverage enable this -This requires commenting ioctl calls in updateBlitterCapability*/
#if 0
    BMOCK_TEST(blitter_test, AllSuccess)
    {
		
        BMOCK_EXPECT_RETURN(expect_fd,open(blittername,2));
		BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
        BMOCK_EXPECT_RETURN(0,ioctl(expect_fd,BLITTER_GET_CAPS_EX_VERSIONS,out_raw_mem((const unsigned char*)&versions, sizeof(versions))));
        BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));

        BMOCK_REPLAY;

        BOOST_CHECK_NO_THROW(rc = Blitter_Init());

        BOOST_CHECK_EQUAL(SUCCESS, rc);

        BMOCK_VERIFY;
    }


	BMOCK_TEST(blitter_test, AllSuccess_Rule0)
    {
        f_davinciBlit->caps.v1.capsV1.blendingRules = 0;
        f_davinciBlit->caps.v1.capsV1.srcFormats = 0xff;
        f_davinciBlit->caps.v1.capsV1.clutPixelFormats = 0xff;

        BMOCK_EXPECT_RETURN(expect_fd,open(blittername,2));
		BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
        BMOCK_EXPECT_RETURN(0,ioctl(expect_fd,BLITTER_GET_CAPS_EX_VERSIONS,out_raw_mem((const unsigned char*)&versions, sizeof(versions))));
        BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
        BMOCK_REPLAY;
        BOOST_CHECK_NO_THROW(rc = Blitter_Init());
        BOOST_CHECK_EQUAL(SUCCESS, rc);
        BMOCK_VERIFY;
    }

    
	BMOCK_TEST(blitter_test, AllSuccess_srcclut0)
    {
        f_davinciBlit->caps.v1.capsV1.blendingRules = 0;
		f_davinciBlit->caps.v1.capsV1.srcFormats = 0xff;
		f_davinciBlit->caps.v1.capsV1.clutPixelFormats = 0xf;
        BMOCK_EXPECT_RETURN(expect_fd,open(blittername,2));
		BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
        BMOCK_EXPECT_RETURN(0,ioctl(expect_fd,BLITTER_GET_CAPS_EX_VERSIONS,out_raw_mem((const unsigned char*)&versions, sizeof(versions))));
     	BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
        BMOCK_REPLAY;
        BOOST_CHECK_NO_THROW(rc = Blitter_Init());
        BOOST_CHECK_EQUAL(SUCCESS, rc);
        BMOCK_VERIFY;
    }
  #endif
    BMOCK_TEST(blitter_test, open_F)
    {
        BMOCK_EXPECT_RETURN(expect_err_fd,open(blittername,2));
        BMOCK_REPLAY;
        BOOST_CHECK_NO_THROW(rc = Blitter_Init());
        BOOST_CHECK_EQUAL(FAILED, rc);
        BMOCK_VERIFY;
    }

    BMOCK_TEST(blitter_test, open_P_sem_F)
    {
        BMOCK_EXPECT_RETURN(expect_fd,open(blittername,2));
		BMOCK_EXPECT_RETURN(expect_err_sem,OSSemCreate(1));
        BMOCK_REPLAY;
        BOOST_CHECK_NO_THROW(rc = Blitter_Init());
        BOOST_CHECK_EQUAL(FAILED, rc);
        BMOCK_VERIFY;
    }
/*For Complete source coverage enable this -This requires commenting ioctl calls in updateBlitterCapability*/
#if 0
    BMOCK_TEST(blitter_test, BI_F)
    {
       BMOCK_EXPECT_RETURN(expect_fd,open(blittername,2));
       BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
       BMOCK_EXPECT_RETURN(0,ioctl(expect_fd,BLITTER_GET_CAPS_EX_VERSIONS,out_raw_mem((const unsigned char*)&versions, sizeof(versions))));
       BMOCK_EXPECT_RETURN(expect_err_sem,OSSemCreate(1));
       BMOCK_REPLAY;
       BOOST_CHECK_NO_THROW(rc = Blitter_Init());
       BOOST_CHECK_EQUAL(FAILED, rc);
       BMOCK_VERIFY;
    }
#endif
    
    BMOCK_TEST(blitter_test, CAPEX_F)
    {
        BMOCK_EXPECT_RETURN(expect_fd,open(blittername,2));
		BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
        BMOCK_EXPECT_RETURN(-1,ioctl(expect_fd,BLITTER_GET_CAPS_EX_VERSIONS,out_raw_mem((const unsigned char*)&versions, sizeof(versions))));
        BMOCK_REPLAY;
        BOOST_CHECK_NO_THROW(rc = Blitter_Init());
        BOOST_CHECK_EQUAL(FAILED, rc);
        BMOCK_VERIFY;
    }

    BMOCK_TEST(blitter_test, VER0_F)
    {
	    BMOCK_EXPECT_RETURN(expect_fd,open(blittername,2));
		BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
        BMOCK_EXPECT_RETURN(0,ioctl(expect_fd,BLITTER_GET_CAPS_EX_VERSIONS,out_raw_mem((const unsigned char*)&versions0, sizeof(versions))));
        BMOCK_REPLAY;
        BOOST_CHECK_NO_THROW(rc = Blitter_Init());
        BOOST_CHECK_EQUAL(FAILED, rc);
        BMOCK_VERIFY;
    }
    
    BMOCK_TEST(blitter_test, VER_ILLEGAL_F)
    {
        BMOCK_EXPECT_RETURN(expect_fd,open(blittername,2));
        BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
        BMOCK_EXPECT_RETURN(0,ioctl(expect_fd,BLITTER_GET_CAPS_EX_VERSIONS,out_raw_mem((const unsigned char*)&ver_illegal, sizeof(versions))));
        BMOCK_REPLAY;
        BOOST_CHECK_NO_THROW(rc = Blitter_Init());
        BOOST_CHECK_EQUAL(FAILED, rc);
        BMOCK_VERIFY;
    }
/*For Complete source coverage enable this -This requires commenting ioctl calls in updateBlitterCapability*/
#if 0
    BMOCK_TEST(blitter_test, INVALID_OP_RULE)
    {
		f_davinciBlit->caps.v1.capsV1.operations = 0;
	    f_davinciBlit->caps.v1.capsV1.blendingRules = 0;

        BMOCK_EXPECT_RETURN(expect_fd,open(blittername,2));
		BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
        BMOCK_EXPECT_RETURN(0,ioctl(expect_fd,BLITTER_GET_CAPS_EX_VERSIONS,out_raw_mem((const unsigned char*)&versions, sizeof(versions))));
		BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
        BMOCK_REPLAY;
        BOOST_CHECK_NO_THROW(rc = Blitter_Init());
        BOOST_CHECK_EQUAL(SUCCESS, rc);
        BMOCK_VERIFY;
    }
#endif
}

