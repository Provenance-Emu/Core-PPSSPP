#pragma once
#include <TargetConditionals.h>
#if defined(TARGET_OS_VISION) && TARGET_OS_VISION
#include "../../../gles/OpenGLES/ES3/glext.h"
#else
#include_next <OpenGLES/ES3/glext.h>
#endif
