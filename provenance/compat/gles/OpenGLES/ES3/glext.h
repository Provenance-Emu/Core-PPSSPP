// Fallback for SDKs without OpenGLES.framework (visionOS, watchOS); see gl.h.
#pragma once
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES 1
#endif
#include <GLES2/gl2ext.h>
