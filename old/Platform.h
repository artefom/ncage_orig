#pragma once
// Platform abstraction: GL/GLUT/GLEW includes and minimal Win32 stand-ins.

#ifdef _WIN32
	#include <GL/glew.h>
	#include <GL/gl.h>
	#include <GL/freeglut.h>
	#include <GL/freeglut_ext.h>
	#include <windows.h>
#else
	#ifndef GL_SILENCE_DEPRECATION
		#define GL_SILENCE_DEPRECATION
	#endif
	#include <GL/glew.h>
	#ifdef __APPLE__
		#include <OpenGL/gl.h>
		#include <GLUT/glut.h>
	#else
		#include <GL/gl.h>
		#include <GL/freeglut.h>
	#endif

	#include <stdint.h>
	#include <unistd.h>

	typedef uint32_t DWORD;

	inline void Sleep(unsigned int ms) { usleep(ms * 1000); }

	#define SM_CXSCREEN 0
	#define SM_CYSCREEN 1
	inline int GetSystemMetrics(int which)
	{
		return glutGet(which == SM_CXSCREEN ? GLUT_SCREEN_WIDTH : GLUT_SCREEN_HEIGHT);
	}
#endif
