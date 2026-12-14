#include "../ppsspp/ppsspp_config.h"

// The x86 thunk emitter is only built for x86 and x86_64 slices, matching
// ABI.cpp's architecture guard. Copied from Provenance's
// Cores/PPSSPP/SwiftPM/Native/Thunk.cpp.
#if PPSSPP_ARCH(X86) || PPSSPP_ARCH(AMD64)
#include "../ppsspp/Common/Thunk.cpp"
#endif
