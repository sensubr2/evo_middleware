/**************************************************************************
 *
 * Copyright 2008 Tungsten Graphics, Inc., Cedar Park, Texas.
 * All Rights Reserved.
 *
 **************************************************************************/

/*
 * Draw a triangle with EGL and OpenGL ES 2.x
 */

#define USE_FULL_GL 0

/* #include "CdiDriver.h" */
/* #include "Profile.h" */
/* #include "toolkit.h" */
/* #include <surface.h> */

#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <GLES2/gl2.h>  /* use OpenGL ES 2.x */
#include <EGL/egl.h>
#include <EGL/eglext.h>

//#include <EGL/nds_eglext.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>

#define FLOAT_TO_FIXED(X)   ((X) * 65535.0)

static GLfloat view_rotx = 0.0, view_roty = 0.0;

static GLint u_matrix = -1;
static GLint attr_pos = 0, attr_color = 1;

/* to shut the compiler up. */
int RunApp(EGLDisplay *dpy, EGLSurface *surf, int width, int height,void *x);

static void
make_z_rot_matrix(GLfloat angle, GLfloat *m)
{
   float c = cos(angle * M_PI / 180.0);
   float s = sin(angle * M_PI / 180.0);
   int i;
   for (i = 0; i < 16; i++)
      m[i] = 0.0;
   m[0] = m[5] = m[10] = m[15] = 1.0;

   m[0] = c;
   m[1] = s;
   m[4] = -s;
   m[5] = c;
}

static void
make_scale_matrix(GLfloat xs, GLfloat ys, GLfloat zs, GLfloat *m)
{
   int i;
   for (i = 0; i < 16; i++)
      m[i] = 0.0;
   m[0] = xs;
   m[5] = ys;
   m[10] = zs;
   m[15] = 1.0;
}

static void
mul_matrix(GLfloat *prod, const GLfloat *a, const GLfloat *b)
{
#define A(row,col)  a[(col<<2)+row]
#define B(row,col)  b[(col<<2)+row]
#define P(row,col)  p[(col<<2)+row]
   GLfloat p[16];
   GLint i;
   for (i = 0; i < 4; i++) {
      const GLfloat ai0=A(i,0),  ai1=A(i,1),  ai2=A(i,2),  ai3=A(i,3);
      P(i,0) = ai0 * B(0,0) + ai1 * B(1,0) + ai2 * B(2,0) + ai3 * B(3,0);
      P(i,1) = ai0 * B(0,1) + ai1 * B(1,1) + ai2 * B(2,1) + ai3 * B(3,1);
      P(i,2) = ai0 * B(0,2) + ai1 * B(1,2) + ai2 * B(2,2) + ai3 * B(3,2);
      P(i,3) = ai0 * B(0,3) + ai1 * B(1,3) + ai2 * B(2,3) + ai3 * B(3,3);
   }
   memcpy(prod, p, sizeof(p));
#undef A
#undef B
#undef PROD
}

static void draw(void)
{
   static const GLfloat verts[3][2] = {
      { -1, -1 },
      {  1, -1 },
      {  0,  1 }
   };
   static const GLfloat colors[3][3] = {
      { 1, 0, 0 },
      { 0, 1, 0 },
      { 0, 0, 1 }
   };
   GLfloat mat[16], rot[16], scale[16];

   /* Set modelview/projection matrix */
   make_z_rot_matrix(view_rotx, rot);
   make_scale_matrix(0.5, 0.5, 0.5, scale);
   mul_matrix(mat, rot, scale);
   glUniformMatrix4fv(u_matrix, 1, GL_FALSE, mat);

   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

   {
      glVertexAttribPointer(attr_pos, 2, GL_FLOAT, GL_FALSE, 0, verts);
      glVertexAttribPointer(attr_color, 3, GL_FLOAT, GL_FALSE, 0, colors);
      glEnableVertexAttribArray(attr_pos);
      glEnableVertexAttribArray(attr_color);

      glDrawArrays(GL_TRIANGLES, 0, 3);

      glDisableVertexAttribArray(attr_pos);
      glDisableVertexAttribArray(attr_color);
   }
   glFlush();
}

static void
create_shaders(void)
{
   static const char *fragShaderText =
      "varying vec4 v_color;\n"
      "void main() {\n"
      "   gl_FragColor = v_color;\n"
      "}\n";
   static const char *vertShaderText =
      "uniform mat4 modelviewProjection;\n"
      "attribute vec4 pos;\n"
      "attribute vec4 color;\n"
      "varying vec4 v_color;\n"
      "void main() {\n"
      "   gl_Position = modelviewProjection * pos;\n"
      "   v_color = color;\n"
      "}\n";

   GLuint fragShader, vertShader, program;
   GLint stat;

   fragShader = glCreateShader(GL_FRAGMENT_SHADER);
   glShaderSource(fragShader, 1, (const char **) &fragShaderText, NULL);
   glCompileShader(fragShader);
   glGetShaderiv(fragShader, GL_COMPILE_STATUS, &stat);

   vertShader = glCreateShader(GL_VERTEX_SHADER);
   glShaderSource(vertShader, 1, (const char **) &vertShaderText, NULL);
   glCompileShader(vertShader);
   glGetShaderiv(vertShader, GL_COMPILE_STATUS, &stat);

   program = glCreateProgram();
   glAttachShader(program, fragShader);
   glAttachShader(program, vertShader);
   glLinkProgram(program);

   glGetProgramiv(program, GL_LINK_STATUS, &stat);
   if (!stat) {
      char log[1000];
      GLsizei len;
      glGetProgramInfoLog(program, 1000, &len, log);
   }

   glUseProgram(program);

   if (1) {
      /* test setting attrib locations */
      glBindAttribLocation(program, attr_pos, "pos");
      glBindAttribLocation(program, attr_color, "color");
      glLinkProgram(program);  /* needed to put attribs into effect */
   }
   else {
      /* test automatic attrib locations */
      attr_pos = glGetAttribLocation(program, "pos");
      attr_color = glGetAttribLocation(program, "color");
   }

   u_matrix = glGetUniformLocation(program, "modelviewProjection");
   printf("Uniform modelviewProjection at %d\n", u_matrix);
   printf("Attrib pos at %d\n", attr_pos);
   printf("Attrib color at %d\n", attr_color);
}
timer_t gTimerid;
void start_timer(void)
{
	struct itimerspec value;

	value.it_value.tv_sec = 1;//waits for 5 seconds before sending timer signal
	value.it_value.tv_nsec = 0;

	value.it_interval.tv_sec = 1;//sends timer signal every 5 seconds

	value.it_interval.tv_nsec = 0;

	timer_create (CLOCK_REALTIME, NULL, &gTimerid);

	timer_settime (gTimerid, 0, &value, NULL);

}

void stop_timer(void)
{
	struct itimerspec value;

	value.it_value.tv_sec = 0;
	value.it_value.tv_nsec = 0;

	value.it_interval.tv_sec = 0;
	value.it_interval.tv_nsec = 0;

	timer_settime (gTimerid, 0, &value, NULL);
}
void *native_pixmap = NULL;
	static int timer_started = 0;
int frams_per_sec = 0;
void timer_callback(int sig) {
	timer_started = 0;
	//stop_timer();
	printf("~~~~~~~~~~~~~ Number of Frame in Second = %d ~~~~~~~~~~~~\n",frams_per_sec);
	frams_per_sec = 0;
	//exit(1);
}
static void
animate(EGLDisplay *dpy, EGLSurface *surf)
{
	unsigned char *ptr = NULL;
	unsigned int loopCount = 0;
#define MAX_LOOP_ITERATION (200)
#if 0
	PFNEGLQUERYNATIVEPIXMAPNDSPROC eglQueryNativePixmapNDS = NULL;
#endif /* #if 0 */
	int fd = -1;
	int first = 1;
	int a =0;
	while (1) {
	printf("BrB:tri: animate   = %d\n", a++);
		draw();
		if(first){
			//(void) signal(SIGALRM, timer_callback);
			//start_timer();
			//timer_started = 1;
			first = 0;
		}
		eglSwapBuffers(*dpy, *surf);
		usleep(2000);
		if(loopCount < MAX_LOOP_ITERATION)
		{
		    loopCount++;
		    printf("BRB: opengl test loop[%d] \n", loopCount);
		}
		else
		{
		    printf("BRB: Exit opengl test loop \n");
		    break;
		}
		//if(timer_started)
			frams_per_sec++;
#if 0
		if(native_pixmap){
			eglQueryNativePixmapNDS = (PFNEGLQUERYNATIVEPIXMAPNDSPROC) eglGetProcAddress("eglQueryNativePixmapNDS");
			if(eglQueryNativePixmapNDS){
				eglQueryNativePixmapNDS(*dpy,native_pixmap,EGL_BITMAP_POINTER_KHR,&ptr);
				printf("Recived Pixmap Buffer is =%p\n",ptr);
			}
			if(ptr)
				fd = open("glapppixmap.rgba",O_RDWR|O_CREAT|S_IRWXU);
			if (fd >= 0 ){
				printf("File Creation Success with fd = %d\n",fd);
				write(fd,ptr,600*400*4);
			}
		}
#endif
		view_rotx += 1.0;
	}
}

int run_tri(EGLDisplay *dpy, EGLSurface *surf, int width, int height) /*,void * native)*/
{
   GLboolean printInfo = GL_TRUE;

/* BRB - 772 - testing */
#if 0
   native_pixmap = native;
#endif /* #if 0 */
   if (printInfo) {
      printf("tri: GL_RENDERER   = %s\n", (char *) glGetString(GL_RENDERER));
      printf("tri: GL_VERSION    = %s\n", (char *) glGetString(GL_VERSION));
      printf("tri: GL_VENDOR     = %s\n", (char *) glGetString(GL_VENDOR));
      printf("tri: GL_EXTENSIONS = %s\n", (char *) glGetString(GL_EXTENSIONS));
   }

   glClearColor(0.4, 0.4, 0.4, 0.0);

   create_shaders();
   
   glViewport(0, 0, (GLint) width, (GLint) height);

   animate(dpy, surf);

   return 0;
}


