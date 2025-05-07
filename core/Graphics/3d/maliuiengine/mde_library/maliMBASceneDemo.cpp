/*
 * This proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007, 2009-2010 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

/*
* Basic draw example using non-interleaved streams.
*/

#include <mde/mde.h>

using namespace MDE;

#ifdef __cplusplus
	extern "C" {
#endif
//extern 	void UpdateOnScreenToEGLPrimarySurface(void);

int maliMBAScenedemo(int width, int height)
{
	try
		{
			Managed<System> system = create_system_backend();
			printf("BRB 0 creaFileSystem for path /NDS/data/ \n");
			Managed<FileSystem> filesystem = system->createFileSystem("/NDS/data");
			printf("BRB 0.5\n");
			Managed<Context> context = system->createContext(320, 240);
/* BRB - 772 - testing */
#if 0
		#ifdef MDE_OS_PC_LINUX
				Managed<Keyboard> keyboard = system->createKeyboard(context);
		#else
				Managed<Keyboard> keyboard = system->createKeyboard();
#endif /* #if 0 */
		#endif
			Managed<Timer> timer = system->createTimer();
			Proxy proxy(filesystem, context);
			printf("BRB 1\n");
			Program* program = proxy.getProgramAsset("default.vert;default.frag")->getProgram();

			printf("BRB 1.5\n");
			SceneAsset* scene = proxy.getSceneAsset("superpot.MBA");
			const char* exName = "Teapot01-mesh";
			printf("BRB 2.0\n");
				/* You can now access parts of the scene by name or id */
			GeometryAsset* mesh = (GeometryAsset*)scene->getAsset(Asset::TYPE_GEOMETRY, exName);
			glViewport(0,0,width, height);
				printf("BRB 3.0\n");
				/* You can also easily draw each individual geometry */
			for(unsigned int i = 0; i < scene->getAssetCount(Asset::TYPE_GEOMETRY); i++)
			{
			printf("BRB 4.0 i[%d]\n", i);
/* BRB - 772 - testing */
#if 0
				while(!keyboard->getSpecialKeyState(Keyboard::KEY_ESCAPE))
#else
				while(1)
#endif /* #if 0 */
				{
					float t = timer->getTime();
					printf("BRB t:%f\n", t);
					glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
					glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
					glEnable(GL_CULL_FACE);
					glCullFace(GL_BACK);
					glEnable(GL_DEPTH_TEST);


					//UpdateOnScreenToEGLPrimarySurface();


					context->setProgram(program);

					vec3 camPos(60.0f, 0.0f, 0.0f);
					context->setUniform("CAM_POS", camPos);
					mat4 world = mat4::rotation(t*30.0f, vec3(1,1,0))*mat4::rotation(t, vec3(1,0,1));
					mat4 view = mat4::lookAt( camPos, vec3(0.0f, 0.0f, 0.0f),
							vec3(0.0f, 0.0f, 1.0f) );
					mat4 proj = mat4::perspective(270.0f, 4.0f/3.0f, 1.0f, 500.0f);
					//mat4 projView = proj*view;
					context->setUniformMatrix("WORLD", 4, 1, world);
					//context->setUniformMatrix("VIEW", 4, 1, view);
					//context->setUniformMatrix("PROJECTION", 4, 1, proj);
					context->setUniformMatrix("PROJ_VIEW", 4, 1, proj*view);
					((GeometryAsset*)scene->getAsset(Asset::TYPE_GEOMETRY, i))->draw();
					context->update();
				}
			}
		}
		catch(Exception& e)
		{
			printf("An exception was thrown:\n%s\n", e.getMessage().getCharString() );
		}

}
#ifdef __cplusplus
};
#endif

