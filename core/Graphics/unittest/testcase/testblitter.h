template<class T>
struct TestBlitterOperation : public BlitterOperation
{
	TestBlitterOperation(){}
	TestBlitterOperation( uint32_t operationID, const T parameters )
		:_parameters(parameters)
	{
		_parameters = parameters;
		BlitterOperation::parameters = &_parameters;
		BlitterOperation::operation = operationID;
	}

	operator void *() const
	{
		return out_raw_mem((const unsigned char*)this,sizeof(BlitterOperation));
	}

	T _parameters;
};
struct TestBlitterBitmapEx  : public BlitterBitmapEx
{
	TestBlitterBitmapEx(){}
	TestBlitterBitmapEx( uint32_t pixelFormat, uint32_t clutPixelFormat, const uint32_t *clut, uint8_t *data, uint32_t numBytesPerLine, Dimension  dimension)
	{
		BlitterBitmapEx::clut = clut;
		BlitterBitmapEx::clutPixelFormat = clutPixelFormat;
		BlitterBitmapEx::data = data;
		BlitterBitmapEx::dimension = dimension;
		BlitterBitmapEx::numBytesPerLine = numBytesPerLine;
		BlitterBitmapEx::pixelFormat = pixelFormat;
	}
};

struct TestOperationArea  : public OperationArea 
{
	TestOperationArea( BlitterArea src1Area, BlitterArea src2Area,BlitterArea dstArea )
	{
		OperationArea::src1Area = src1Area;
		OperationArea::src2Area = src2Area;
		OperationArea::dstArea = dstArea;				
	}		
};

struct TestDimension  : public Dimension 
{
	TestDimension( uint32_t width,uint32_t height)
	{
		Dimension::width = width;
		Dimension::height = height;							
	}		
};


struct TestPosition  : public Position
{
	TestPosition( uint32_t x, uint32_t y )
	{
		Position::x = x;
		Position::y = y;
	}
};

struct TestBlitterArea : public BlitterArea
{
	TestBlitterArea( Position position, Dimension dimension)
	{
		BlitterArea::dimension = dimension;
		BlitterArea::position = position;
	}
};



struct TestBlitterResizeAreaOperation : public BlitterResizeAreaOperation
{
	TestBlitterResizeAreaOperation(){}
	TestBlitterResizeAreaOperation(BlitterBufferEx  src, BlitterArea srcArea, BlitterBufferEx dst,	BlitterArea dstArea, uint8_t globalBlendingFactor)
	{			
		BlitterResizeAreaOperation::src = src;
		BlitterResizeAreaOperation::srcArea = srcArea;
		BlitterResizeAreaOperation::dst = dst;
		BlitterResizeAreaOperation::dstArea = dstArea;
		BlitterResizeAreaOperation::globalBlendingFactor = globalBlendingFactor;
	}		
};

struct TestBlitterShadeAreaOperation : public BlitterShadeAreaOperation
{
	TestBlitterShadeAreaOperation(){}
	TestBlitterShadeAreaOperation(BlitterBufferEx dst, BlitterArea area, uint32_t solidColourPixel,uint32_t blendingRule)
	{			
		BlitterShadeAreaOperation::dst = dst;
		BlitterShadeAreaOperation::area = area;
		BlitterShadeAreaOperation::solidColourPixel = solidColourPixel;
		BlitterShadeAreaOperation::blendingRule = blendingRule;
	}		
};

struct TestBlitterBlendAreaOperation : public BlitterBlendAreaOperation
{
	TestBlitterBlendAreaOperation(){}
	TestBlitterBlendAreaOperation(BlitterBufferEx src, BlitterArea srcArea, BlitterBufferEx dst, Position dstPosition, uint32_t blendingRule, uint8_t globalBlendingFactor)
	{		

		BlitterBlendAreaOperation::src = src;
		BlitterBlendAreaOperation::srcArea = srcArea;
		BlitterBlendAreaOperation::dst = dst;
		BlitterBlendAreaOperation::dstPosition = dstPosition;
		BlitterBlendAreaOperation::blendingRule = blendingRule;
		BlitterBlendAreaOperation::globalBlendingFactor = globalBlendingFactor;
	}		
};

struct TestBlitterFillAreaOperation : public BlitterFillAreaOperation
{
	TestBlitterFillAreaOperation(){}
	TestBlitterFillAreaOperation(BlitterBufferEx dst, BlitterArea area, uint32_t solidColourPixel)
	{			
		BlitterFillAreaOperation::dst = dst;
		BlitterFillAreaOperation::area = area;
		BlitterFillAreaOperation::solidColourPixel = solidColourPixel;
	}		
};

struct TestBlitterOperationList : public BlitterOperationList
{
	TestBlitterOperationList(){}
	TestBlitterOperationList(BlitterOperation *operationList, uint32_t operationListLength)
	{			
		BlitterOperationList::operationList = operationList; 
		BlitterOperationList::operationListLength = operationListLength;		
	}		
};

template<class T>
struct TestBlitterBufferEx : public BlitterBufferEx
{
	TestBlitterBufferEx(){}
	TestBlitterBufferEx( uint32_t operationID, const T parameters )
		:_parameters(parameters)
	{
		_parameters = parameters;
		BlitterBufferEx::type = operationID;
		BlitterBufferEx::buffer.bitmap = _parameters;
	}

	operator void *() const
	{
		return out_raw_mem((const unsigned char*)this,sizeof(BlitterBitmapEx));
	}

	T _parameters;
};


struct TestBlitterCopyAreaOperation : public BlitterCopyAreaOperation
{
	TestBlitterCopyAreaOperation(){}
	TestBlitterCopyAreaOperation ( BlitterBufferEx  src, BlitterArea srcArea, BlitterBufferEx  dst, Position dstPosition, uint8_t globalBlendingFactor)
	{
		BlitterCopyAreaOperation::src = src;
		BlitterCopyAreaOperation::srcArea = srcArea;
		BlitterCopyAreaOperation::dst = dst;
		BlitterCopyAreaOperation::dstPosition = dstPosition;
		BlitterCopyAreaOperation::globalBlendingFactor = globalBlendingFactor;
	}		
};
