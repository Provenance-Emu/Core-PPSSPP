// Fallback for SDKs without OpenGLES.framework (visionOS, watchOS). It is on
// the -idirafter path, so the real framework header wins wherever it exists.
#pragma once
#include <GLES3/gl3.h>
