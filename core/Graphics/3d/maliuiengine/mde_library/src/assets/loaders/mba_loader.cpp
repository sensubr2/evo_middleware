/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <stdio.h>
#include <mde/mde.h>
#include <mde/assets/controller.h>
#include <mde/assets/constant_controller.h>
#include <mde/assets/linear_controller.h>
#include <mde/assets/bezier_controller.h>
#include <mde/system/file_system_union.h>



#undef MDE_DEBUG_MODE
#ifdef MDE_DEBUG_MODE
#define MALI_ENGINE_DBG(x) printf x
#else
#define MALI_ENGINE_DBG(x)	
#endif


namespace MDE
{

	class EmbeddedDataInputStream : public InputStream
	{
		unsigned int startPos;
		unsigned int maxPos;
		InputStream* str;
	public:
		// Creates an InpuStream that is a part of another inputstream.
		// It is initialized at the current position of the input stream,
		// and is limited to the position "maxPos" in the original stream
		EmbeddedDataInputStream(InputStream* s, unsigned int maxPos)
		{
			str = s;
			startPos = s->getPosition();	
			maxPos = maxPos;
		}
		virtual unsigned int read_libc(void* dst, unsigned int size1, unsigned int size2)
		{
			if ((str->getPosition() + size1 * size2) > maxPos) MDE_GENERAL_ERROR("Trying to read outside of stream");
			return str->read_libc(dst, size1, size2);
		}
		virtual unsigned int getLength()
		{
			return maxPos - startPos;
		}
		virtual unsigned int getPosition()
		{
			return str->getPosition() - startPos;
		}
		virtual void setPosition(unsigned int position)
		{
			if (position > getLength()) MDE_GENERAL_ERROR("Trying to set position outside of stream");
			str->setPosition(position + startPos);
		}	
		String getClassName()
		{
			return "EmbeddedDataInputStream";
		}
	};

	/*
		Reads a single unsigned int from the given input stream
	*/
	static unsigned int loadUInt32(InputStream* s)
	{
		unsigned int ret;
		s->read_libc(&ret, 4, 1);
		return ret;
	}

	/*
		Reads a single float from the given input stream
	*/
	static float loadFloat(InputStream* s)
	{
		float ret;
		s->read_libc(&ret, 4, 1);
		return ret;
	}
	
	/*
		Reads a single string from the given input stream.
	*/
	static String loadString(InputStream* s)
	{
		unsigned int len = loadUInt32(s);
		char* buf = new char[len+1];
		s->read_libc(buf, 1, len);
		buf[len] = '\0';
		String str(buf);
		delete[] buf;
		return str;
	}

	static GeometryAsset* loadGeometry(InputStream* s, Context* context)
	{
		String geometryID = loadString(s);
		String geometryName = loadString(s);
				
		// load geometry attribute
		unsigned int pType = loadUInt32(s);
		unsigned int vertexCount = loadUInt32(s);
		unsigned int attributeCount = loadUInt32(s);
		Map<Semantic, vec4> attributeScales;
		Map<Semantic, vec4> attributeBias;
		Array<Buffer*> vertexBuffers(attributeCount);
		VertexElement* elements = new VertexElement[attributeCount];
		try
		{
			for (unsigned int i = 0; i < attributeCount; i++)
			{
				unsigned int componentCount = loadUInt32(s);
				unsigned int sem = loadUInt32(s);
				unsigned int type = loadUInt32(s);
				unsigned int remapMethod = loadUInt32(s);
				
				//resolve semantic 
				if (sem >= (unsigned int)MAX_SEMANTICS) MDE_GENERAL_ERROR("Unknown semantic");
				Semantic semantic = static_cast<Semantic>(sem);

        //printf("mba_loader::loadGeometry remap method = %d\n", remapMethod);
				// is remap method scale&bias?
				if (remapMethod == 2)
				{	
          //printf("mba_loader::loadGeometry remap method scale & bias\n");
					float *scale = new float[componentCount];
					float *bias = new float[componentCount];
					s->read_libc(scale, 4, componentCount);
					s->read_libc(bias, 4, componentCount);

					vec4 tmpScale(0.0f, 0.0f, 0.0f, 0.0f);
					for (unsigned int i = 0; i < componentCount; i++) tmpScale.coord[i] = scale[i];
					attributeScales.add(semantic, tmpScale);

					vec4 tmpBias(0.0f, 0.0f, 0.0f, 0.0f);
					for (unsigned int i = 0; i < componentCount; i++) tmpBias.coord[i] = bias[i];
					attributeBias.add(semantic, tmpBias);

					delete[] scale;
					delete[] bias;
				}

				//read attribute data
				unsigned int attribElementSize;
				GLenum glType;
				void* attributeData = NULL;
				switch(type)
				{
				case 0:					// Precision.Byte
					{
            //printf("mba_loader::loadGeometry Precision.Byte\n");
						glType = GL_BYTE;
						attributeData = new char[componentCount * vertexCount];
						MDE_CHECK(NULL != attributeData, 
							"Out of memory when allocating Byte attribute array");
						attribElementSize = 1;
						s->read_libc(attributeData, 1, componentCount * vertexCount);
						break;
					}
					case 1:					// Precision.Short
					{
            //printf("mba_loader::loadGeometry Precision.Short\n");
						glType = GL_SHORT;
						short* shortAtt = new short[componentCount * vertexCount];
					    attributeData = shortAtt;
						// attributeData = new short[componentCount * vertexCount];
						MDE_CHECK(NULL != attributeData, 
							"Out of memory when allocating Short attribute array");
						attribElementSize = 2;
						s->read_libc(attributeData, 2, componentCount * vertexCount);
						break;
					}
					case 2:					// Precision.Fixed
					{
            //printf("mba_loader::loadGeometry Precision.Fixed\n");
						glType = GL_FIXED;
						attributeData = new int[componentCount * vertexCount];
						MDE_CHECK(NULL != attributeData, 
							"Out of memory when allocating Fixed attribute array");
						attribElementSize = 4;
						s->read_libc(attributeData, 4, componentCount * vertexCount);
						break;
					}
					case 3:					// Precision.Float
					{
            //printf("mba_loader::loadGeometry Precision.Float\n");
						glType = GL_FLOAT;
						//attributeData = new float[componentCount * vertexCount];
						float* floatAtt = new float[componentCount * vertexCount];
						attributeData = floatAtt;
						MDE_CHECK(NULL != attributeData, 
							"Out of memory when allocating Float attribute array");
						attribElementSize = 4;
						s->read_libc(attributeData, 4, componentCount * vertexCount);
					/* Bonnie: Sometimes the texcoord values are wrongly exported to collada.. 
	                                   Added this snippet to clamp the tex coords. */
						if(sem == TEXCOORD0)
						{
							for(int x = 0; x < componentCount *vertexCount; x+=2)
								{
									if(floatAtt[x] > 1.0)
                                                                            floatAtt[x] = 1.0; // floatAtt[x] -= 1.0;
                                                                        if(floatAtt[x] < 0.0)
                                                                            floatAtt[x] = 0.0;   // floatAtt[x] += 1.0;
									
                                                                        if(floatAtt[x+1] > 1.0)
                                                                            floatAtt[x+1] = 1.0;  //floatAtt[x+1] -= 1.0;
                                                                        if(floatAtt[x+1] < 0.0)
                                                                            floatAtt[x+1] = 0.0;  // floatAtt[x+1] += 1.0;
								}
						}
						break;
					}
				case 4:					// Precision.UnsignedByte
					{
            //printf("mba_loader::loadGeometry Precision.UnsignedByte\n");
						glType = GL_UNSIGNED_BYTE;
						unsigned char* ucharAtt = new unsigned char[componentCount * vertexCount];
						attributeData = ucharAtt;
						MDE_CHECK(NULL != attributeData, 
							"Out of memory when allocating UByte attribute array");
						attribElementSize = 1;
						s->read_libc(attributeData, 1, componentCount * vertexCount);
						break;
					}
				
				case 5:					// Precision.UnsignedShort
					{
            //printf("mba_loader::loadGeometry Precision.UnsignedShort\n");
						glType = GL_UNSIGNED_SHORT;
						attributeData = new unsigned short[componentCount * vertexCount];
						MDE_CHECK(NULL != attributeData, 
							"Out of memory when allocating UShort attribute array");
						attribElementSize = 2;
						s->read_libc(attributeData, 2, componentCount * vertexCount);
						break;
					}
				
				case 6:					// Precision.UnsignedInt
						{
              //printf("mba_loader::loadGeometry Precision.UnsignedInt\n");
							glType = GL_UNSIGNED_INT;
							attributeData = new unsigned int[componentCount * vertexCount];
							MDE_CHECK(NULL != attributeData, 
								"Out of memory when allocating UInt attribute array");
							attribElementSize = 4;
							s->read_libc(attributeData, 4, componentCount * vertexCount);
							break;
						}
				
				default:
					MDE_GENERAL_ERROR("Unknown attribute data type");
				}
					// create a vertex buffer for the attribute
				unsigned int attributeSizeInBytes = attribElementSize * componentCount * vertexCount;
				vertexBuffers[i] = context->createBuffer(GL_ARRAY_BUFFER, attributeSizeInBytes, attribElementSize * componentCount);
				vertexBuffers[i]->setData(0, attributeSizeInBytes, attributeData);
				elements[i].components = componentCount;
				elements[i].offset = 0;
				elements[i].semantic = semantic;
				elements[i].type = glType;
				elements[i].stream = i;
				if (remapMethod == 1) elements[i].normalize = true;
				else elements[i].normalize = false;

#if 0
        if(semantic == MDE::POSITION)
        {
          int componentIndex, vertexIndex;
          float * array = (float*)attributeData;
          printf("mba_loader::loadGeometry POSITION vertexCount %d componentCount %d\n", vertexCount, componentCount);
          for(vertexIndex=0; vertexIndex < vertexCount; vertexIndex++)
          {
            printf("[%d] :", vertexIndex);
            for(componentIndex=0; componentIndex < componentCount; componentIndex++)
            {
              printf(" %f", array[vertexIndex*componentCount + componentIndex]);
            }
            printf("\n");
          }
        }
#endif

				if (attributeData) delete [] (char*)attributeData;
			}
		}
		catch (Exception &e)
		{
			delete[] elements;
			throw e;
		}

		// create vertex declaration 
		Managed<VertexDeclaration> vertexDeclaration = context->createVertexDeclaration(elements, attributeCount);
	
		// load indices to indexbuffer "ib"
		unsigned int it = loadUInt32(s);// Precision index_type
		unsigned int indexCount = loadUInt32(s);
		GLenum indexType;
		unsigned int indexElementSize = 0;
		void* indexData;
		switch (it)
		{
		case 0:							// Precision.Byte  TODO: value 4 compatibility, remove later
			{
				indexType = GL_BYTE;
				indexElementSize = 1;
				indexData = new char[indexCount];
				MDE_CHECK(NULL != indexData, "Out of memory when allocating index array");
				s->read_libc(indexData, 1, indexCount);
				break;
			}
		case 4:							// Precision.UnsignedByte
			{
				indexType = GL_UNSIGNED_BYTE;
				indexElementSize = 1;
				indexData = new unsigned char[indexCount];
				MDE_CHECK(NULL != indexData, "Out of memory when allocating index array");
				s->read_libc(indexData, 1, indexCount);
				break;
			}
		case 1:							// Precision.Short  TODO: value 4 compatibility, remove later
			{
				indexType = GL_SHORT;
				indexElementSize = 2;
				indexData = new short[indexCount];
				MDE_CHECK(NULL != indexData, "Out of memory when allocating index array");
				s->read_libc(indexData, 2, indexCount);
				break;
			}
		case 5:							// Precision.UnsignedShort
			{
				indexType = GL_UNSIGNED_SHORT;
				indexElementSize = 2;
				unsigned short* shortData = new unsigned short[indexCount];
				indexData = shortData;
				MDE_CHECK(NULL != indexData, "Out of memory when allocating index array");
				s->read_libc(indexData, 2, indexCount);
				break;
			}
		default:
			MDE_GENERAL_ERROR("Unknown index format");
		}
		Managed<Buffer> ib = context->createBuffer(GL_ELEMENT_ARRAY_BUFFER, indexCount * indexElementSize, indexElementSize);
		delete[] elements;
		
		MDE_CHECK( NULL != ib, "Out of memory while creating buffer object");

		ib->setData(0, indexCount * indexElementSize, indexData);
		delete[] (char*)indexData;
		
		// convert primitive type to GLenum, calculate primitiveCount based on the primitive type
		unsigned int primitiveCount;
		GLenum primitiveType;
		switch (pType)
		{
		case 0:
			primitiveType = GL_POINTS;
			primitiveCount = indexCount;
			break;
		case 1:
			primitiveType = GL_LINES;
			primitiveCount = indexCount/2;
			break;
		case 2:
			primitiveType = GL_LINE_STRIP;
			primitiveCount = indexCount-1;
			break;
		case 3:
			primitiveType = GL_LINE_LOOP;
			if (indexCount < 2) primitiveCount = 0;
			else primitiveCount = indexCount;
			break;
		case 4:
			primitiveType = GL_TRIANGLES;
			primitiveCount = indexCount/3;
			break;
		case 5:
			primitiveType = GL_TRIANGLE_STRIP;
			primitiveCount = indexCount-2;
			break;
		case 6:
			primitiveType = GL_TRIANGLE_FAN;
			primitiveCount = indexCount-2;
			break;
		case 7: //GL_TRIANGLES_WITH_ADJACENCY, not yet supported
			MDE_GENERAL_ERROR("GL_TRIANGLES_WITH_ADJACENCY not supported");
			break;
		case 8: //GL_TRIANGLE_STRIP_WITH_ADJACENCY
			MDE_GENERAL_ERROR("GL_TRIANGLE_STRIP_WITH_ADJACENCY not supported");
			break;
		case 9: //GL_TRIANGLE_FAN_WITH_ADJACENCY
			MDE_GENERAL_ERROR("GL_TRIANGLE_FAN_WITH_ADJACENCY not supported");
			break;
		default:
			MDE_GENERAL_ERROR("Unknown primitive type");
		}
		
		GeometryAsset* geom = GeometryAsset::create(context, vertexBuffers, ib, vertexDeclaration, attributeScales, attributeBias, vertexCount, primitiveCount, primitiveType);

		// Release the unmanaged vertex buffers
		for (unsigned int i = 0; i < vertexBuffers.getSize(); i++)
		{
			vertexBuffers[i]->release();
		}

		MDE_CHECK(geom != NULL, "Out of memory when creating GeometryAsset");

		geom->id = geometryID;
		geom->name = geometryName;

		// Managed by receiver
		return geom;
	}


	static Animation* loadAnimation(InputStream* s, unsigned int componentCount)
	{
		Animation* anim = Animation::create(componentCount);

		MDE_CHECK(NULL != anim, "Out of memory when creating Animation");

		for (unsigned int i = 0; i < componentCount; i++)
		{
			unsigned int animType = loadUInt32(s);
			
			Controller* c = NULL;
			
			if (animType == 0)
			{
				// No Animation
				c = ConstantController::create(loadFloat(s)); 
			}
			else if (animType == 1)
			{
				// Bezier Animation
				unsigned int keyframeCount = loadUInt32(s);
				BezierController* ctrl = BezierController::create(keyframeCount);
				if (NULL != ctrl)
				{
					for (unsigned int k = 0; k < keyframeCount; k++)
					{
						float time = loadFloat(s);
						float value = loadFloat(s);
						float inTangentX = loadFloat(s);
						float inTangentY = loadFloat(s);
						float outTangentX = loadFloat(s);
						float outTangentY = loadFloat(s);
						ctrl->setKeyframeTime(k, time);
						ctrl->setKeyframeValue(k, value);
						ctrl->setKeyframeInTangent(k, inTangentX, inTangentY);
						ctrl->setKeyframeOutTangent(k, outTangentX, outTangentY);
					}
				}
				c = ctrl;
			}
			else if (animType == 2)
			{
				// Linear Animation
				unsigned int keyframeCount = loadUInt32(s);
				LinearController* ctrl = LinearController::create(keyframeCount);
				if (NULL != ctrl)
				{
					for (unsigned int k = 0; k < keyframeCount; k++)
					{
						float time = loadFloat(s);
						float value = loadFloat(s);
						ctrl->setKeyframeTime(k, time);
						ctrl->setKeyframeValue(k, value);
					}
				}
				c = ctrl;
			}

			if (NULL == c)
			{
				anim->release();
				MDE_GENERAL_ERROR("Unknown animation type (corrupt MBA file or out of memory)");
			}

			anim->setComponentController(i, c);
		}

		// managed by receiver
		return anim;
	}

	static Attribute* loadAttribute(InputStream* s)
	{
		String name = loadString(s);
		unsigned int compCount = loadUInt32(s);
		Attribute* attr = Attribute::create(compCount);
		MDE_CHECK(NULL != attr, "Out of memory when creating Attribute");
		attr->name = name;
		
		Managed<Animation> anim = loadAnimation(s, compCount);
		attr->setAnimation(anim);
		
		// managed by reciever
		return attr;
	}


	static LightAsset* loadLight(InputStream* s, Map<LightAsset*, String>& targetNodes)
	{
		LightAsset* light = LightAsset::create();
		MDE_CHECK(NULL != light, "Out of memory when creating LightAsset.");

		light->id = loadString(s);
		light->name = loadString(s);

		targetNodes[light] = loadString(s);

		//load light type
		unsigned int ltype = loadUInt32(s);

		MDE_CHECK(ltype < MAX_LIGHT_TYPES, "Unknown light type");

		light->setLightType(static_cast<LightType>(ltype));

		// load all light attributes
		unsigned int attributeCount = loadUInt32(s);

		//load all camera attributes
		for (unsigned int i = 0; i < attributeCount; i++)
		{
			Managed<Attribute> attr = loadAttribute(s);
			light->addAttribute(attr);
		}

		// Managed by receiver
		return light;
	}


	static CameraAsset* loadCamera(InputStream* s, Map<CameraAsset*, String>& targetNodes)
	{
		CameraAsset* cam = CameraAsset::create();
		MDE_CHECK(NULL != cam, "Out of memory when creating CameraAsset.");

		cam->id = loadString(s);
		cam->name = loadString(s);
		
		targetNodes[cam] = loadString(s);

		unsigned int attributeCount = loadUInt32(s);

		//load all camera attributes
		for (unsigned int i = 0; i < attributeCount; i++)
		{
			Managed<Attribute> attr = loadAttribute(s);
			cam->addAttribute(attr);
		}

		// Managed by receiver
		return cam;
	}

	static Bitmap2DAsset* loadBitmap2D(InputStream* s, Proxy* proxy, SceneAsset* scene)
	{
		String bitmapID = loadString(s);
		String bitmapName = loadString(s);
		unsigned int bitmapSourceType = loadUInt32(s);
		String fileName;
		EmbeddedDataInputStream* estr;
		unsigned int bitmapDataLength;
		Bitmap2DAsset* bitmapAsset;
		String uniqueBitmapIdentifier;

		switch (bitmapSourceType)
		{
		case 0: // bitmap located in an external file
			fileName = loadString(s);
			try
			{
				MALI_ENGINE_DBG(("BRB: <MbaPNG_loader.cpp> loadBitmap2D loadAsset <%s> 1 \n", fileName.getCharString()));
				bitmapAsset = (Bitmap2DAsset*)proxy->getAsset(Asset::TYPE_BITMAP2D, fileName);
			}
			catch(Exception e)
			{
				MALI_ENGINE_DBG(("BRB: Caught Exception while loading %s, so creating (1x1) texture\n", fileName.getCharString()));
				bitmapAsset = Bitmap2DAsset::create(1, 1, GL_RGBA);
				unsigned int color = 0xFFFFFFFF;
				bitmapAsset->setData(&color);
			}
			break;
		
		case 1: // bitmap embedded in MBA file
			bitmapDataLength = loadUInt32(s);
			estr = new EmbeddedDataInputStream(s, s->getPosition() + bitmapDataLength);

			uniqueBitmapIdentifier = scene->id + "." + bitmapID;
			bitmapAsset = (Bitmap2DAsset*)proxy->getAsset(Asset::TYPE_BITMAP2D, estr, bitmapID);
			break;
		default:
			MDE_GENERAL_ERROR("Unknown Bitmap2D source type");
		}
		bitmapAsset->id = bitmapID;
		bitmapAsset->name = bitmapName;		
		return bitmapAsset;
	}

	static Texture2DAsset* loadTexture2D(InputStream* s, SceneAsset* scene, Context* context)
	{
		MALI_ENGINE_DBG(("BRB: <MbaPNG_loader.cpp> loadTexture2D \n"));
		Managed<Texture2D> tex = context->createTexture2D();
		Texture2DAsset* texAsset = Texture2DAsset::create(tex);

		texAsset->id = loadString(s);
		texAsset->name = loadString(s);
		unsigned int mipLevels = loadUInt32(s);

	 //	mipLevels = 1;
                /* Bonnie: To reduce memory requirements. */
		MALI_ENGINE_DBG(("Bon: Forcefully setting the mipmap level to 1\n"));
		
		//upload eventual mipmap levels to the texture
		for (unsigned int i = 0; i < mipLevels-1; i++)
		{
			String mipLevelID = loadString(s);
			Bitmap2DAsset* bm2d = (Bitmap2DAsset*)scene->getAsset(Asset::TYPE_BITMAP2D, mipLevelID);
			texAsset->getTexture2D()->setData(i, bm2d->getWidth(), bm2d->getHeight(), bm2d->getPixelFormat(), bm2d->getPixels());
		}
		String lastLevelID = loadString(s);
		Bitmap2DAsset* bm2d2 = (Bitmap2DAsset*)scene->getAsset(Asset::TYPE_BITMAP2D, lastLevelID);
		texAsset->getTexture2D()->buildMipmaps(mipLevels-1, bm2d2->getWidth(), bm2d2->getHeight(), bm2d2->getPixelFormat(), bm2d2->getPixels());
		return texAsset;
	}

	static TextureCubeAsset* loadTextureCube(InputStream* s, SceneAsset* scene, Context* context)
	{
		Managed<TextureCube> tex = context->createTextureCube();
		
		String tcaID = loadString(s);
		String tcaName = loadString(s);

		GLenum cubeFaces[6] =
		{
			GL_TEXTURE_CUBE_MAP_POSITIVE_X, GL_TEXTURE_CUBE_MAP_NEGATIVE_X,
			GL_TEXTURE_CUBE_MAP_POSITIVE_Y, GL_TEXTURE_CUBE_MAP_NEGATIVE_Y,
			GL_TEXTURE_CUBE_MAP_POSITIVE_Z, GL_TEXTURE_CUBE_MAP_NEGATIVE_Z,
		};
		
		// load all mipmap names, for all six sides of the cubemap
		for (unsigned int i = 0; i < 6; i++)
		{
			unsigned int faceMipLevelCount = loadUInt32(s);
			for (unsigned int j = 0; j < faceMipLevelCount; j++)
			{
				String mipLevelID = loadString(s);
				Bitmap2DAsset* bitmap = (Bitmap2DAsset*)scene->getAsset(Asset::TYPE_BITMAP2D, mipLevelID);
				if (j < faceMipLevelCount-1)
				{
					tex->setData(cubeFaces[i], j, bitmap->getWidth(), bitmap->getHeight(), bitmap->getPixelFormat(), bitmap->getPixels());
				}
				else
				{
					tex->buildMipmaps(cubeFaces[i], j, bitmap->getWidth(), bitmap->getHeight(), bitmap->getPixelFormat(), bitmap->getPixels());
				}
			}
		}

		TextureCubeAsset* tcAsset = TextureCubeAsset::create(tex);
		tcAsset->id = tcaID;
		tcAsset->name = tcaName;

		// Managed by receiver
		return tcAsset;
	}
	
	static ShaderAsset* loadShader(InputStream* s, Proxy* proxy)
	{
		String shaderID = loadString(s);
		String shaderName = loadString(s);
		unsigned int type = loadUInt32(s);
		unsigned int source = loadUInt32(s);

		String fileNameOrData = loadString(s);
				
		TextAsset* shaderCode;
		Shader* shader; 
	
		// get shader source code
		switch (source)
		{
		case 0: // shader located in external resource
			MALI_ENGINE_DBG(("BRB: <MbaPNG_loader.cpp> (TextAsset*)proxy->getAsset  <%s> 1 \n", fileNameOrData.getCharString()));
			shaderCode = (TextAsset*)proxy->getAsset(Asset::TYPE_TEXT, fileNameOrData);
			shaderCode->addRef();	// Because we are releasing it later
			break;
		case 1://shader embedded in file
			MALI_ENGINE_DBG(("BRB: <MbaPNG_loader.cpp> TextAsset::create  <%s> 2 \n", fileNameOrData.getCharString()));
			shaderCode = TextAsset::create(fileNameOrData);
			break;
		default:
			MDE_GENERAL_ERROR("Invalid shader source location");
		}
		
		// resolve shader type, create shader object
		GLenum glType;
		switch (type)
		{
		case 0:
			glType = GL_VERTEX_SHADER;
			// Will be released later
			shader = proxy->getContext()->createShader(GL_VERTEX_SHADER, shaderCode->getString());
			break;
		case 1:
			glType = GL_FRAGMENT_SHADER;
			// Will be released later
			shader = proxy->getContext()->createShader(GL_FRAGMENT_SHADER, shaderCode->getString());
			break;
		case 2:
			// geometry shader not supported!
			MDE_GENERAL_ERROR("Geometry shaders are not supported");
			break;
		default:
			MDE_GENERAL_ERROR("Unknown shader type");
			break;
		}

		// create shader asset from shader and shader code
		ShaderAsset* shAsset = ShaderAsset::create(shader, shaderCode);
		MDE_CHECK(NULL != shAsset, "Out of memory while allocating memory for ShaderAsset");
		shAsset->id = shaderID;
		shAsset->name = shaderName;
		shaderCode->release();
		shader->release();

		// Managed by receiver
		return shAsset;
	}

	static ProgramAsset* loadProgram(InputStream* s, SceneAsset* scene, Context* context)
	{
		String programID = loadString(s);
		String programName = loadString(s);
		String vsID = loadString(s);
		String fsID = loadString(s);
		String geomID = loadString(s);

		Managed<Program> prog = context->createProgram(((ShaderAsset*)scene->getAsset(Asset::TYPE_VERTEX_SHADER ,vsID))->getShader(), ((ShaderAsset*)scene->getAsset(Asset::TYPE_FRAGMENT_SHADER, fsID))->getShader());
		ProgramAsset* progAsset = ProgramAsset::create(prog, (ShaderAsset*)scene->getAsset(Asset::TYPE_VERTEX_SHADER, vsID), (ShaderAsset*)scene->getAsset(Asset::TYPE_FRAGMENT_SHADER, fsID));
		MDE_CHECK(NULL != progAsset, "Out of memory when allocating memory for ProgramAsset");
		progAsset->id = programID;
		progAsset->name = programName;


		// Managed by receiver
		return progAsset;
	}

	static MaterialAsset* loadMaterial(InputStream* s, SceneAsset* scene)
	{
		MaterialAsset* matAsset = MaterialAsset::create();
		
		matAsset->id = loadString(s);
		matAsset->name = loadString(s);

		try 
		{
			//load all material maps
			unsigned int materialMapCount = loadUInt32(s);
			for (unsigned int i = 0; i < materialMapCount; i++)
			{
				String materialMapSemantic = loadString(s);
				String materialTexMapID = loadString(s);

				//attempt to resolve either texture2d or texturecube 
				TextureAsset* tex = (TextureAsset*)scene->getAsset(Asset::TYPE_TEXTURE2D, materialTexMapID);
				if (!tex) tex = (TextureAsset*)scene->getAsset(Asset::TYPE_TEXTURE_CUBE, materialTexMapID);

				matAsset->addMap(materialMapSemantic, tex);
			}

			//load all attributes
			unsigned int attributeCount = loadUInt32(s);
			for (unsigned int i = 0; i < attributeCount; i++)
			{
				Managed<Attribute> attr = loadAttribute(s);
				matAsset->addAttribute(attr);
			}

			//resolve the materials program reference
			String programID = loadString(s);
			if (programID != "")
			{
				ProgramAsset* prgAsset = (ProgramAsset*)scene->getAsset(Asset::TYPE_PROGRAM, programID);
				matAsset->setProgramAsset(prgAsset);
			}
		}
		catch (Exception &e)
		{
			matAsset->release();
			MDE_GENERAL_ERROR(e);
		}

		return matAsset;
	}


	static NodeAsset* loadNode(InputStream* s, SceneAsset* scene, Tree<NodeAsset*>* parent)
	{
		NodeAsset* a = NodeAsset::create();
		MDE_CHECK(NULL != a, "Out of memory while creating NodeAsset");

		a->id = loadString(s);
		a->name = loadString(s);

		try 
		{
			// load all batches
			unsigned int batchCount = loadUInt32(s);
			for (unsigned int i = 0; i < batchCount; i++)
			{
				String batchGeometryID = loadString(s);
				String batchMaterialID = loadString(s);
				GeometryAsset* geo = (GeometryAsset*)scene->getAsset(Asset::TYPE_GEOMETRY, batchGeometryID);
				MaterialAsset* mat = (MaterialAsset*)scene->getAsset(Asset::TYPE_MATERIAL, batchMaterialID);
				a->addBatch(geo, mat);
			}

			//load all light names
			unsigned int lightIDCount = loadUInt32(s);
			for (unsigned int i = 0; i < lightIDCount; i++)
			{
				String lightID = loadString(s);
				LightAsset* light = (LightAsset*)scene->getAsset(Asset::TYPE_LIGHT, lightID);
				a->addLight(light);
			}

			//load all camera names
			unsigned int camIDCount = loadUInt32(s);
			for (unsigned int i = 0; i < camIDCount; i++)
			{
				String cameraID = loadString(s);
				CameraAsset* cam = (CameraAsset*)scene->getAsset(Asset::TYPE_CAMERA, cameraID);
				a->addCamera(cam);
			}

			//load all transformations
			unsigned int transformationCount = loadUInt32(s);
			for (unsigned int i = 0; i < transformationCount; i++)
			{
				unsigned int transformationType = loadUInt32(s);
				Animation* anim;
				Transformation* transformation;
				switch (transformationType)
				{
				case 0: //LOOKAT
					anim = loadAnimation(s, 9);
					transformation = Transformation::create(Transformation::TYPE_LOOKAT, anim);
					break;
				case 1: //MATRIX
					anim = loadAnimation(s, 16);
					transformation = Transformation::create(Transformation::TYPE_MATRIX, anim);
					break;
				case 2: //ROTATE
					anim = loadAnimation(s, 4);
					transformation = Transformation::create(Transformation::TYPE_ROTATE, anim);
					break;
				case 3: //SCALE
					anim = loadAnimation(s, 3);
					transformation = Transformation::create(Transformation::TYPE_SCALE, anim);
					break;
				case 4: //SKEW
					anim = loadAnimation(s, 7);
					transformation = Transformation::create(Transformation::TYPE_SKEW, anim);
					break;
				case 5: //TRANSLATE
					anim = loadAnimation(s, 3);
					transformation = Transformation::create(Transformation::TYPE_TRANSLATE, anim);
					break;
				default:
					MDE_GENERAL_ERROR("Unknown transformation type");
          break;
				}
				a->addTransformation(transformation);
				anim->release();
				transformation->release();
			}
		}
		catch (Exception &e)
		{
			a->release();
			MDE_GENERAL_ERROR(e);
		}

		Tree<NodeAsset*>* thisNode = parent->addChild(a);

		//load all child nodes
		unsigned int childCount = loadUInt32(s);
		for (unsigned int c = 0; c < childCount; c++)
		{
			try
			{
				Managed<NodeAsset> n = loadNode(s, scene, thisNode);
				scene->addAsset(n);
			}
			catch (Exception &e)
			{
				parent->removeChild(thisNode);
				a->release();
				MDE_GENERAL_ERROR(e);
			}
		}

		return a;
	}


	MBALoader* MBALoader::create()
	{
		return new MBALoader();
	}


	bool MBALoader::canLoad(Asset::Type type)
	{
		return type == Asset::TYPE_SCENE;
	}

	Asset* MBALoader::loadAsset(Asset::Type type, String assetDescriptor, Proxy* proxy)
	{
		Array<String> parts;
		assetDescriptor.split(';', parts);

		// If additional search paths are provided
		if (parts.getSize() > 1)
		{
			// Store the orignal proxy file system
			FileSystem* fs = proxy->getFileSystem();

			// Create a new virtual file system as a union of all the provided paths
			// relative to the old file system. 
			Managed<FileSystemUnion> wrapperFs = new FileSystemUnion();
			wrapperFs->addFileSystem(fs);
			for (unsigned int i = 1; i < parts.getSize(); i++)
			{
				wrapperFs->addFileSystem(fs->createSubsetFileSystem(parts[i]));
			}

			// Replace the proxy file system temporarily.
			proxy->setFileSystem(wrapperFs);

			// Load the MBA file using the modified proxy
			Managed<InputStream> f = fs->createInputStream(parts[0]);
			MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> main loadAsset 1 \n"));
			Asset* a = loadAsset(type, f, proxy);

			// Restore the orignal proxy fs
			proxy->setFileSystem(fs);
			MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> main loadAsset 1.1 \n"));
			return a;
		}
		else
		{
			MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> main loadAsset 2 \n"));
			Managed<InputStream> f = proxy->getFileSystem()->createInputStream(assetDescriptor);
			
			Asset* a = loadAsset(type, f, proxy);
			MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> main loadAsset 2.1 \n"));
			return a;
		}
	}

	Asset* MBALoader::loadAsset(Asset::Type type, InputStream* s, Proxy* proxy)
	{
		const unsigned int MBA_FILE_VERSION = 0x00002004;

		if (!canLoad(type)) return NULL;
		SceneAsset* scene = SceneAsset::create();

		// verify that file tag is indeed "ARM_MBA"
		int filePos = s->getPosition();
		char tag[7];
		s->setPosition(0);
		MALI_ENGINE_DBG(("FILE Length [%d] \n", s->getLength()));
		unsigned int readCount = s->read_libc(tag, 1, 7);
		if(readCount != 7)
			{
				MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> verifySig readCount[%d] \n", readCount));

					for(int aa = 0;  aa < readCount ; aa++)
						{
							MALI_ENGINE_DBG(("tag[%c] \n", tag[aa]));
						}
			}
		const char* correctTag = "ARM_MBA";
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 1 \n"));
		for (int i=0; i<7; i++)
		{
			MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> verifySig tag[%c] correctTag[%c]  \n", tag[i], correctTag[i]));
			
			if (tag[i] != correctTag[i])
			{
				s->setPosition(filePos);
				MDE_GENERAL_ERROR("File was not an MBA file");
			}
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 2 \n"));
		// Read version number
		unsigned int version = loadUInt32(s);
		if (version != MBA_FILE_VERSION)
		{
			MDE_GENERAL_ERROR("Wrong MBA version number");
		}

		// read scene ID and name
		scene->id = loadString(s);
		scene->name = loadString(s);
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 3 \n"));
		// load all geometries
		unsigned int geometryCount = loadUInt32(s);
		for (unsigned int i=0; i< geometryCount; i++)
		{
			Managed<GeometryAsset> geom = loadGeometry(s, proxy->getContext());
			scene->addAsset(geom);
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 4 \n"));
		// load all lights
		Map<LightAsset*, String> lightTargets;
		unsigned int lightCount = loadUInt32(s);
		for (unsigned int i=0; i< lightCount; i++)
		{
			Managed<LightAsset> light = loadLight(s, lightTargets);
			scene->addAsset(light);
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 5 \n"));
		// load all cameras
		Map<CameraAsset*, String> cameraTargets;
		unsigned int cameraCount = loadUInt32(s);
		for (unsigned int i=0; i< cameraCount; i++)
		{
			Managed<CameraAsset> cam = loadCamera(s, cameraTargets);
			scene->addAsset(cam);
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 6 \n"));
		//load all bitmaps
		unsigned int bitmap2DCount = loadUInt32(s);
		for (unsigned int i=0; i< bitmap2DCount; i++)
		{
			Bitmap2DAsset *bitmap = loadBitmap2D(s, proxy, scene);
			scene->addAsset(bitmap);
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 7 \n"));
		// load all 2D textures
		unsigned int texture2DCount = loadUInt32(s);
		for (unsigned int i=0; i< texture2DCount; i++)
		{
			Managed<Texture2DAsset> tex = loadTexture2D(s, scene, proxy->getContext());
			scene->addAsset(tex);
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 8 \n"));
		// load all cube textures
		unsigned int textureCubeCount = loadUInt32(s);
		for (unsigned int i=0; i< textureCubeCount; i++)
		{
			Managed<TextureCubeAsset> tex = loadTextureCube(s, scene, proxy->getContext());
			scene->addAsset(tex);
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 9 \n"));
		// load all shaders
		unsigned int shaderCount = loadUInt32(s);
		for (unsigned int i=0; i< shaderCount; i++)
		{
			Managed<ShaderAsset> shader = loadShader(s, proxy);
			scene->addAsset(shader);
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 10 \n"));
		//load all programs
		unsigned int programCount = loadUInt32(s);
		for (unsigned int i=0; i< programCount; i++)
		{
			Managed<ProgramAsset> program = loadProgram(s, scene, proxy->getContext());
			scene->addAsset(program);
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 11 \n"));
		// load all materials
		unsigned int materialCount = loadUInt32(s);
		for (unsigned int i=0; i< materialCount; i++)
		{
			Managed<MaterialAsset> mat = loadMaterial(s, scene);
			scene->addAsset(mat);
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 12 \n"));
		// load all nodes
		unsigned int nodeCount = loadUInt32(s);
		Tree<NodeAsset*>* root = new Tree<NodeAsset*>();
		for (unsigned int i=0; i< nodeCount; i++)
		{			
			Managed<NodeAsset> node = loadNode(s, scene, root);
			scene->addAsset(node);
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 13 \n"));
		scene->addTree(root);

		// Link light targets
		for (unsigned int i = 0; i < lightTargets.keys.getSize(); i++)
		{
			if (lightTargets.values[i].getLength() > 0)
			{
				Asset* target = scene->getAsset(Asset::TYPE_NODE, lightTargets.values[i]);
				lightTargets.keys[i]->setTargetNode((NodeAsset*)target);
			}
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 14 \n"));
		// Link camera targets
		for (unsigned int i = 0; i < cameraTargets.keys.getSize(); i++)
		{
			if (cameraTargets.values[i].getLength() > 0)
			{
				Asset* target = scene->getAsset(Asset::TYPE_NODE, cameraTargets.values[i]);
				cameraTargets.keys[i]->setTargetNode((NodeAsset*)target);
			}
		}
		MALI_ENGINE_DBG(("BRB: <Mba_loader.cpp> loadAsset 15 \n"));
		return scene;
	}

	String MBALoader::getClassName()
	{
		return "MBALoader";
	}
}
