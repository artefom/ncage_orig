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

// ---------------------------------------------------------------------------
// Keyboard helpers.
// The game uses Windows virtual-key (VK_*) codes internally; see toVirtual()
// in glutfunc.h for the portable char -> VK mapping.
//
// Shift state: GLUT has no asynchronous key query and glutGetModifiers() is
// only valid inside keyboard/special/mouse callbacks, so every such callback
// in main.cpp calls UpdateModifierState() first and IsShiftDown() returns the
// state recorded at the most recent input event.
// ---------------------------------------------------------------------------
#ifdef _WIN32
	inline void UpdateModifierState() {}
	inline bool IsShiftDown() { return (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0; }
#else
	#define VK_BACK       0x08
	#define VK_TAB        0x09
	#define VK_RETURN     0x0D
	#define VK_SHIFT      0x10
	#define VK_CONTROL    0x11
	#define VK_MENU       0x12
	#define VK_ESCAPE     0x1B
	#define VK_SPACE      0x20
	#define VK_LEFT       0x25
	#define VK_UP         0x26
	#define VK_RIGHT      0x27
	#define VK_DOWN       0x28
	#define VK_DELETE     0x2E
	#define VK_OEM_1      0xBA  // ;:
	#define VK_OEM_PLUS   0xBB  // =+
	#define VK_OEM_COMMA  0xBC  // ,<
	#define VK_OEM_MINUS  0xBD  // -_
	#define VK_OEM_PERIOD 0xBE  // .>
	#define VK_OEM_2      0xBF  // /?
	#define VK_OEM_3      0xC0  // `~
	#define VK_OEM_4      0xDB  // [{
	#define VK_OEM_5      0xDC  // \|
	#define VK_OEM_6      0xDD  // ]}
	#define VK_OEM_7      0xDE  // '"

	inline bool& PlatformShiftState() { static bool shift = false; return shift; }
	inline void UpdateModifierState()
	{
		PlatformShiftState() = (glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0;
	}
	inline bool IsShiftDown() { return PlatformShiftState(); }
#endif
