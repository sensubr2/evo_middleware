/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/proxy.h>
#include <mde/platform.h>
#include <mde/system/managed.h>

#include <mde/assets/loaders/jpeg_loader.h>
#include <mde/assets/loaders/png_loader.h>
#include <mde/assets/loaders/etc_loader.h>
#include <mde/assets/loaders/texture2d_loader.h>
#include <mde/assets/loaders/text_loader.h>
#include <mde/assets/loaders/shader_loader.h>
#include <mde/assets/loaders/mba_loader.h>
#include <mde/assets/loaders/program_loader.h>
#include <mde/mde.h>


namespace MDE
{
	Proxy::~Proxy()
	{
		for (unsigned int i = 0; i < loaders.getSize(); i++) loaders[i]->release();
		for (unsigned int i = 0; i < assets.getSize(); i++) assets[i]->release();
		for (unsigned int i = 0; i < oldAssets.getSize(); i++) oldAssets[i]->release();
		context->release();
		fileSystem->release();
		MDE_CHECK_GL_ERROR
	}

	Proxy::Proxy(FileSystem* fileSystem, Context* context)
	{
		MDE_CHECK(fileSystem, "fileSystem was NULL");
		MDE_CHECK(context, "context was NULL");
		fileSystem->addRef();
		context->addRef();
		this->fileSystem = fileSystem;		
		this->context = context;
		addLoader(Managed<JPEGBitmap2DLoader>(JPEGBitmap2DLoader::create()));
		addLoader(Managed<PNGBitmap2DLoader>(PNGBitmap2DLoader::create()));
		addLoader(Managed<ETCBitmap2DLoader>(ETCBitmap2DLoader::create()));
		addLoader(Managed<Texture2DLoader>(Texture2DLoader::create()));
		addLoader(Managed<TextLoader>(TextLoader::create()));
		addLoader(Managed<ShaderLoader>(ShaderLoader::create()));
		addLoader(Managed<ProgramLoader>(ProgramLoader::create()));
		addLoader(Managed<MBALoader>(MBALoader::create()));
	}

	void Proxy::addLoader(Loader* loader)
	{
		MDE_CHECK(loader, "loader was NULL");
		loader->addRef();
		loaders.add(loader);
	}
	
	Asset* Proxy::getAsset(Asset::Type type, String assetDescriptor)
	{
		return getAsset(type, NULL, assetDescriptor);
	}

	Asset* Proxy::getAsset(Asset::Type type, InputStream* inputStream, String assetDescriptor)
	{
		// Check if the asset is allready loaded. If so, return it.
		for (unsigned int i = 0; i < assets.getSize(); i++)
		{
			if (assets[i]->getType() == type)
			{
				if (assets[i]->descriptor == assetDescriptor)
				{
					return assets[i];
				}
			}
		}

		// If not try to load it thorugh all loaders that suppports the type.
		Asset* a = NULL;
		String loaderLog;
		for (unsigned int n = 0; n < loaders.getSize(); n++)
		{
			if (loaders[n]->canLoad(type))
			{
				loaderLog += String("  ") + loaders[n]->getClassName() + ": ";
				try
				{
					if (inputStream) a = loaders[n]->loadAsset(type, inputStream, this);
					else a = loaders[n]->loadAsset(type, assetDescriptor, this);
					if (a) break;
				}
				catch(Exception &e)
				{
					loaderLog += e.getMessage() + "\n";
				}
				loaderLog += "\n";
			}
		}		

		// If the asset was successfully loaded, store and asset record for it and
		// return the asset
		if (a)
		{
			a->descriptor = assetDescriptor;
			assets.add(a);
			return a;
		}

		// If not, throw an exception describing the problem
		String err = String("Proxy could not load asset: ") + assetDescriptor + "\n";
		err += loaderLog;
		MDE_GENERAL_ERROR(err);
	}

	void Proxy::reloadAsset(Asset::Type type, String assetDescriptor, bool unloadOld)
	{
		for (unsigned int i = 0; i < assets.getSize(); i++)
		{
			if (assets[i]->getType() == type)
			{
				if (assets[i]->descriptor == assetDescriptor)
				{
					if (unloadOld)
					{
						assets[i]->release();
					}
					else
					{
						oldAssets.add(assets[i]);
					}
					assets.removeAt(i);
				}
			}
		}
		getAsset(type, assetDescriptor);
	}

	void Proxy::unloadAsset(Asset::Type type, String assetDescriptor)
	{
		for (unsigned int i = 0; i < assets.getSize(); i++)
		{
			if (assets[i]->getType() == type)
			{
				if (assets[i]->descriptor == assetDescriptor)
				{
					assets[i]->release();
					assets.removeAt(i);
				}
			}
		}
	}

	Bitmap2DAsset* Proxy::getBitmap2DAsset(String assetDescriptor)
	{
		return (Bitmap2DAsset*)getAsset(Asset::TYPE_BITMAP2D, assetDescriptor);
	}
	
	Texture2DAsset* Proxy::getTexture2DAsset(String assetDescriptor)
	{
		return (Texture2DAsset*)getAsset(Asset::TYPE_TEXTURE2D, assetDescriptor);
	}

	Texture2D* Proxy::getTexture2D(String assetDescriptor)
	{
		return ((Texture2DAsset*)getAsset(Asset::TYPE_TEXTURE2D, assetDescriptor))->getTexture2D();
	}

	TextAsset* Proxy::getTextAsset(String assetDescriptor)
	{
		return (TextAsset*)getAsset(Asset::TYPE_TEXT, assetDescriptor);
	}

	String Proxy::getString(String assetDescriptor)
	{
		return ((TextAsset*)getAsset(Asset::TYPE_TEXT, assetDescriptor))->getString();
	}

	ShaderAsset* Proxy::getVertexShaderAsset(String assetDescriptor)
	{
		return (ShaderAsset*)getAsset(Asset::TYPE_VERTEX_SHADER, assetDescriptor);
	}

	Shader* Proxy::getVertexShader(String assetDescriptor)
	{
		return ((ShaderAsset*)getAsset(Asset::TYPE_VERTEX_SHADER, assetDescriptor))->getShader();
	}

	ShaderAsset* Proxy::getFragmentShaderAsset(String assetDescriptor)	
	{
		return (ShaderAsset*)getAsset(Asset::TYPE_FRAGMENT_SHADER, assetDescriptor);
	}

	Shader* Proxy::getFragmentShader(String assetDescriptor)
	{
		return ((ShaderAsset*)getAsset(Asset::TYPE_FRAGMENT_SHADER, assetDescriptor))->getShader();
	}

	ProgramAsset* Proxy::getProgramAsset(String assetDescriptor)
	{
		return (ProgramAsset*)getAsset(Asset::TYPE_PROGRAM, assetDescriptor);
	}

	Program* Proxy::getProgram(String assetDescriptor)
	{
		return ((ProgramAsset*)getAsset(Asset::TYPE_PROGRAM, assetDescriptor))->getProgram();
	}

	CameraAsset* Proxy::getCameraAsset(String assetDescriptor)
	{
		return (CameraAsset*)getAsset(Asset::TYPE_CAMERA, assetDescriptor);
	}

	LightAsset* Proxy::getLightAsset(String assetDescriptor)
	{
		return (LightAsset*)getAsset(Asset::TYPE_LIGHT, assetDescriptor);
	}

	SceneAsset* Proxy::getSceneAsset(String assetDescriptor)
	{
		return (SceneAsset*)getAsset(Asset::TYPE_SCENE, assetDescriptor);
	}

	GeometryAsset* Proxy::getGeometryAsset(String assetDescriptor)
	{
		return (GeometryAsset*)getAsset(Asset::TYPE_GEOMETRY, assetDescriptor);
	}

	TextureCubeAsset* Proxy::getTextureCubeAsset(String assetDescriptor)
	{
		return (TextureCubeAsset*)getAsset(Asset::TYPE_TEXTURE_CUBE, assetDescriptor);
	}

	TextureCube* Proxy::getTextureCube(String assetDescriptor)
	{
		return ((TextureCubeAsset*)getAsset(Asset::TYPE_TEXTURE_CUBE, assetDescriptor))->getTextureCube();
	}

	MaterialAsset* Proxy::getMaterialAsset(String assetDescriptor)
	{
		return (MaterialAsset*)getAsset(Asset::TYPE_MATERIAL, assetDescriptor);
	}

	NodeAsset* Proxy::getNodeAsset(String assetDescriptor)
	{
		return (NodeAsset*)getAsset(Asset::TYPE_NODE, assetDescriptor);
	}

	FileSystem* Proxy::getFileSystem()
	{
		return fileSystem;
	}

	void Proxy::setFileSystem(FileSystem* fs)
	{
		if (this->fileSystem) this->fileSystem->release();
		fs->addRef();
		this->fileSystem = fs;
	}

	Context* Proxy::getContext()
	{
		return context;
	}
	
	String Proxy::getClassName()
	{
		return "Proxy";
	}


}
