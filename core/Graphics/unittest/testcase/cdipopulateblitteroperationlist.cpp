#include "stdafx.h"
#include "testcases.h"
#include "testblitter.h"

using namespace bmock;

namespace Blitter
{     
	
	
	struct blitter_cdipopulateblitteroperationlist
	{ 		
		blitter_cdipopulateblitteroperationlist()
			: dimension(720,576),
		    src1BitmapBuffer(0xc023, 0x0, 0x0, &data, 720 * 4, dimension),
			defaultBitmapBuffer(0,0,0,NULL,0,defaultDimension),
			src1(BLITTER_BUFFER_TYPE_BITMAP, TestBlitterBitmapEx(0xc023, 0x0, 0x0, &data, 720 * 4, dimension)),
			src2(BLITTER_BUFFER_TYPE_BITMAP, TestBlitterBitmapEx(0xc023, 0x0, 0x0, &data, 720 * 4, dimension)),
			dst(BLITTER_BUFFER_TYPE_BITMAP, TestBlitterBitmapEx(0xc023, 0x0, 0x0, &data, 720 * 4, dimension)),
			defaultSrc(0,TestBlitterBitmapEx(0,0,0,NULL,0,defaultDimension)),
			defaultDst(0,TestBlitterBitmapEx(0,0,0,NULL,0,defaultDimension)),
			position(20,20),
			defaultPosition(0,0),
			defaultDimension(100,100),
			src1Area(position, dimension),
			defaultArea(defaultPosition, defaultDimension),
			opArea(src1Area, src1Area, src1Area),
			color(0xff00ff00),
			global_blend_factor(0x80),
			blend_rule(BLITTER_ALPHA_BLEND_SRC_OVER),
			operation(BLITTER_OPERATION_COPY_AREA),
			operation_resize(BLITTER_OPERATION_RESIZE_AREA),
			expectblitterOp(BLITTER_OPERATION_COPY_AREA,TestBlitterCopyAreaOperation(src1, src1Area, dst, position, global_blend_factor)),
			expectErrorOp(0,TestBlitterCopyAreaOperation(defaultSrc, defaultArea, defaultDst, defaultPosition, 0)),
            copyOp(0, TestBlitterCopyAreaOperation(defaultSrc,defaultArea, defaultDst, defaultPosition, 0)),
			resizeCopyOp(0, TestBlitterResizeAreaOperation(defaultSrc,defaultArea,defaultDst, defaultArea, 0)),
			fillOp(0, TestBlitterFillAreaOperation(defaultDst,defaultArea, 0xff00000)),
			shadeOp(0,TestBlitterShadeAreaOperation(defaultDst, defaultArea, 0xff00000, 0)),
            blendOp(0,TestBlitterBlendAreaOperation(defaultSrc, defaultArea, defaultDst, defaultPosition, 0, 0)),
			rc(0),
			invalid(25)
			
			{ 
				 uint32_t tempArgument[750] ={
					 NULL,				(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&fillOp,	 SUCCESS,
					 (uint32_t)&src1,	NULL,				(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&fillOp,	 SUCCESS,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&fillOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&fillOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 NULL,				NULL,				(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&fillOp,	 SUCCESS,
					 (uint32_t)&src1,	NULL,				NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&fillOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&fillOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 NULL,				(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&fillOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&fillOp,	 FAILED,
					 NULL,				NULL,				NULL,			NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&fillOp,	 SUCCESS,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	invalid, 	(uint32_t)&fillOp,	 FAILED,

					 NULL,				(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&copyOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&copyOp,	 SUCCESS,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&copyOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&copyOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 NULL,				NULL,				(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&copyOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&copyOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&copyOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 NULL,				(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&copyOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&copyOp,	 FAILED,
					 NULL,				NULL,				NULL,			NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&copyOp,	 SUCCESS,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	invalid, 	(uint32_t)&copyOp,	 FAILED,

					 NULL,				(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&resizeCopyOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&resizeCopyOp,	 SUCCESS,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&resizeCopyOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&resizeCopyOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				         FAILED,
					 NULL,				NULL,				(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&resizeCopyOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&resizeCopyOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&resizeCopyOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				         FAILED,
					 NULL,				(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&resizeCopyOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				         FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&resizeCopyOp,	 FAILED,
					 NULL,				NULL,				NULL,			NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				         FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&resizeCopyOp,	 SUCCESS,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	invalid, 	(uint32_t)&resizeCopyOp,	 FAILED,

					 NULL,				(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&shadeOp,	 SUCCESS,
					 (uint32_t)&src1,	NULL,				(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&shadeOp,	 SUCCESS,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&shadeOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&shadeOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 NULL,				NULL,				(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&shadeOp,	 SUCCESS,
					 (uint32_t)&src1,	NULL,				NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&shadeOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&shadeOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 NULL,				(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&shadeOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&shadeOp,	 FAILED,
					 NULL,				NULL,				NULL,			NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&shadeOp,	 SUCCESS,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	invalid, 	(uint32_t)&shadeOp,	 FAILED,

					 NULL,				(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&blendOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&blendOp,	 SUCCESS,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&blendOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&blendOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 NULL,				NULL,				(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&blendOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&blendOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&blendOp,	 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 NULL,				(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&blendOp,	 FAILED,
					 (uint32_t)&src1,	NULL,				(uint32_t)&dst,	NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	NULL,			(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&blendOp,	 FAILED,
					 NULL,				NULL,				NULL,			NULL,				color,	global_blend_factor,	blend_rule, 	operation, 	NULL,				 FAILED,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	operation, 	(uint32_t)&blendOp,	 SUCCESS,
					 (uint32_t)&src1,	(uint32_t)&src2,	(uint32_t)&dst,	(uint32_t)&opArea,	color,	global_blend_factor,	blend_rule, 	invalid, 	(uint32_t)&blendOp,	 FAILED,



				  };

					memcpy(&argument,&tempArgument,sizeof(tempArgument));

					uint32_t tempblitterOperation[8]={BLITTER_OPERATION_FILL_AREA, BLITTER_OPERATION_COPY_AREA, BLITTER_OPERATION_RESIZE_AREA, BLITTER_OPERATION_SHADE_AREA, BLITTER_OPERATION_BLEND_AREA, BLITTER_OPERATION_RESIZE_AND_BLEND_AREA, BLITTER_OPERATION_2SRC_RESIZE_AND_BLEND_AREA, BLITTER_OPERATION_2SRC_SHADE_RESIZE_AND_BLEND_AREA};

					memcpy(&blitterOperation, &tempblitterOperation, sizeof(tempblitterOperation));
			}
			int rc,invalid;
			uint8_t data;
			uint32_t argument[750];
			uint32_t blitterOperation[8];
		    TestBlitterBitmapEx src1BitmapBuffer, defaultBitmapBuffer;
			TestDimension dimension, defaultDimension;
			TestPosition position, defaultPosition;
			TestBlitterArea src1Area, defaultArea;
			TestBlitterBufferEx <TestBlitterBitmapEx>src1;
			TestBlitterBufferEx <TestBlitterBitmapEx>src2;
			TestBlitterBufferEx <TestBlitterBitmapEx>dst;
			TestBlitterBufferEx <TestBlitterBitmapEx>defaultSrc;
			TestBlitterBufferEx <TestBlitterBitmapEx>defaultDst;
			TestOperationArea opArea;
			uint32_t color;
			uint8_t global_blend_factor;
			uint32_t blend_rule;
			uint32_t operation;
			TestBlitterOperation <TestBlitterCopyAreaOperation>copyOp;
			TestBlitterOperation <TestBlitterCopyAreaOperation>expectblitterOp;
			TestBlitterOperation <TestBlitterCopyAreaOperation>expectErrorOp;
			TestBlitterOperation <TestBlitterResizeAreaOperation>resizeCopyOp;
			TestBlitterOperation <TestBlitterFillAreaOperation>fillOp;
			TestBlitterOperation <TestBlitterShadeAreaOperation>shadeOp;
			TestBlitterOperation <TestBlitterBlendAreaOperation>blendOp;
			uint32_t operation_resize;

			void updateOperationInLUT(uint32_t operation_, uint16_t count)
			{
				if(argument[count + 7] != invalid)
					argument[count + 7] = operation_;
			}
	};


    /* Copy Functionality to be checked */
	BMOCK_TEST(blitter_cdipopulateblitteroperationlist, func_test)
	{	
		int count = 0;
		BMOCK_REPLAY;

		for( int j = 0; j < 5;j++)
		{				
			for(int i = 0; i < 150;)
			{	
				updateOperationInLUT(blitterOperation[j],count);
								
				BOOST_CHECK_NO_THROW(rc = blitter_populateOperations((BlitterBufferEx*)argument[i+(j*150)],
				            										   (BlitterBufferEx*)argument[i+(j*150)+1],
																	   (BlitterBufferEx*)argument[i+(j*150)+2],
																	   (OperationArea *)argument[i+(j*150)+3],
																	   argument[i+(j*150)+4],
																	   argument[i+(j*150)+5],
																	   argument[i+(j*150)+6],
																	   argument[i+(j*150)+7],
																	   (BlitterOperation*)argument[i+(j*150)+8]));
					
				BOOST_CHECK_EQUAL(argument[i+(j*150)+9], rc);
				i+=10;	
				count+=10;
			    
			}
			

			
		}
		BMOCK_VERIFY;

				
	}

	///* Copy Functionality with wrong input to be checked */
	//BMOCK_TEST(blitter_cdipopulateblitteroperationlist, error_func_test1)
	//{	

	//	BMOCK_REPLAY;
	//	BOOST_CHECK_NO_THROW(rc = blitter_populateOperations(NULL, NULL, NULL, &opArea,
	//														   color, global_blend_factor, blend_rule,
	//														   operation, &copyOp));

	//	BOOST_CHECK_EQUAL(FAILED, rc);
	//	BOOST_CHECK_EQUAL(expectErrorOp, copyOp );

	//	BMOCK_VERIFY;		
	//}

	///* Copy Functionality with wrong input to be checked */
	//BMOCK_TEST(blitter_cdipopulateblitteroperationlist, error_func_test2)
	//{	

	//	BMOCK_REPLAY;
	//	BOOST_CHECK_NO_THROW(rc = blitter_populateOperations(NULL, NULL, NULL, NULL,
	//														   color, global_blend_factor, blend_rule,
	//														   operation, &copyOp));
	//	BOOST_CHECK_EQUAL(FAILED, rc);
	//	BOOST_CHECK_EQUAL(expectErrorOp, copyOp );

	//	BMOCK_VERIFY;		
	//}

	///* Copy Functionality with wrong input to be checked */
	//BMOCK_TEST(blitter_cdipopulateblitteroperationlist, error_func_test4)
	//{	

	//	BMOCK_REPLAY;
	//	BOOST_CHECK_NO_THROW(rc = blitter_populateOperations(NULL, NULL, NULL, NULL,
	//														   color, global_blend_factor, blend_rule,
	//														   operation, NULL));
	//	BOOST_CHECK_EQUAL(FAILED, rc);
	//	//BOOST_CHECK_EQUAL(NULL, copyOp );

	//	BMOCK_VERIFY;		
	//}


}

