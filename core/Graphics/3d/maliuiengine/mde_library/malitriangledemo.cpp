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

int malitriangledemo(int width, int height)
{
	try
	{
	 int i=0;
		/*
		* In this example we will illustrate how to do some drawing using the basic features of the MDE Graphics Layer
		* As usual, we start by creating a system object and a context object.
		* We also need a keyboard object so we can draw until escape is pressed.
		*/
		printf("BRB:: MDE malitriangledemo 0\n");
		Managed<System> system = create_system_backend();
		printf("BRB:: MDE malitriangledemo 0.5\n");
		Managed<Context> context = system->createContext(320, 240);
		/* BRB - 772 - testing */
#if 0
		Managed<Timer> timer = system->createTimer();
		#ifdef MDE_OS_PC_LINUX
			Managed<Keyboard> keyboard = system->createKeyboard(context);
		#else
			Managed<Keyboard> keyboard = system->createKeyboard();
		#endif
#endif /* #if 0 */

		/*
		* Define the shader sources. The following GLSL shaders define a simple identity-transform vertex
		* shader and a fragment shader which always outputs white.
		*/

		const char* vertexsource =
			"attribute vec4 POSITION; \
			attribute vec4 COLOR;\
			varying vec4 col;\
			void main(void)\
			{\
			col = COLOR;\
			gl_Position = POSITION;\
			}";

		const char* fragmentsource =
                        "precision mediump float; \
                        varying vec4 col;\
                        void main(void)\
                        {\
                        gl_FragColor = col;\
                        }";

		printf("BRB:: MDE malitriangledemo 1\n");
		/*
		* Create Shader and Program objects. This is done using the createShader() and createProgram() functions
		* on the context object. We then set our newly created program active using setProgram().
		*/
		Managed<Shader> vertexshader = context->createShader(GL_VERTEX_SHADER, vertexsource);
		Managed<Shader> fragmentshader = context->createShader(GL_FRAGMENT_SHADER, fragmentsource);
		Managed<Program> program = context->createProgram(vertexshader, fragmentshader);
		context->setProgram(program);
		printf("BRB:: MDE malitriangledemo 2\n");

		/*
		* We now define the position and color data needed to draw the triangle.
		*/
		GLfloat vertexData[] =
		{
			-1.0, -1.0,
			 1.0, -1.0,
			 0.0,  1.0
		};

		GLubyte colorData[] =
		{
			255, 0, 0, 255,
			0, 255, 0, 255,
			0, 0, 255, 255
		};

		/*
		* Now that we have position and color data to use, we create two buffers. We define one buffer to hold
		* the position data and one buffer to hold the color data. After the buffers are created, we fill each buffer with
		* the appropriate data.
		*/
		Managed<Buffer> vertexBuffer = context->createBuffer(GL_ARRAY_BUFFER, sizeof(vertexData), sizeof(GLfloat)*2);
		vertexBuffer->setData(0, sizeof(vertexData), vertexData);
		printf("BRB:: MDE malitriangledemo 3\n");

		Managed<Buffer> colorBuffer = context->createBuffer(GL_ARRAY_BUFFER, sizeof(colorData), sizeof(GLubyte)*4);
		colorBuffer->setData(0, sizeof(colorData), colorData);
		printf("BRB:: MDE malitriangledemo 4\n");

		/*
		* Next, we need to create a VertexElement object for each of our vertex attributes. We've got two vertex
		* attributes (position and color), so we need two elements. Each VertexElement object is used to describe
		* one vertex attribute.
		*/
		VertexElement elements[2];
		elements[0].components = 2;
		elements[0].offset = 0;
		elements[0].semantic = POSITION;
		elements[0].stream = 0;
		elements[0].type = GL_FLOAT;
		elements[0].normalize = false;

		elements[1].components = 4;
		elements[1].offset = 0;
		elements[1].semantic = COLOR;
		elements[1].stream = 1;
		elements[1].type = GL_UNSIGNED_BYTE;
		elements[1].normalize = true;

		/*
		* We can now create a VertexDeclaration using the description we made above. We also set the new vertexDeclaration
		* as the current vertex delcaration using setVertexDeclaration().
		*/
		Managed<VertexDeclaration> vertexDeclaration = context->createVertexDeclaration(elements, 2);
		context->setVertexDeclaration(vertexDeclaration);
		printf("BRB:: MDE malitriangledemo 5\n");

		glViewport(0,0, width, height);

		/*
		* We are now ready to do some actual drawing.
		* Loop while the context is not requested to close by the operating system.
		*/
		for(int j=0; j<20; j++)
		{

			printf("BRB:: MDE new malitriangledemo Loop[%d] \n", i++);
			printf("BRB :: Running the mali triangle demo \n\n\n\n");
			glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

			/* Bind the buffers to apropriate streams */
			context->setVertexBuffer(0, vertexBuffer);
			context->setVertexBuffer(1, colorBuffer);

			/* Draw indexed triangles using the first 3 vertices of the buffers */
			context->drawArrays(GL_TRIANGLES, 0, 1);

			/* If the user presses ESC, then exit the rendering loop */
/* BRB - 772 - testing */
#if 0
			if(keyboard->getSpecialKeyState(Keyboard::KEY_ESCAPE)) break;
#endif /* #if 0 */
			context->update();
			printf("BRB:: MDE new malitriangledemo swapbuffer \n");

		}

		return 1;

	}
	catch(Exception& e)
	{
		printf("MDE \n%s\n\n", e.getMessage().getCharString());
	}
}
#ifdef __cplusplus
};
#endif

