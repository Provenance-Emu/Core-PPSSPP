// Smoke test for libppsspp: links the whole PPSSPP engine and drives its MIPS
// (Allegrex) interpreter headlessly.
//
// Booting a PSP program needs a memory arena, a GPU backend with a graphics
// context, flash0 assets and the HLE kernel, so this test stays on the CPU core.
// It initializes the interpreter, runs a generated integer program frame by
// frame and checks every register it writes against a C++ model (and that the
// others stay zero), saves the CPU state,
// records the following frames, loads the state, replays them and checks that
// the replay matches, then shuts the core down. Referencing the CPU core pulls
// in nearly every object of the archive, so the link also checks the full list
// of symbols the host has to supply; they are defined below as Provenance's
// bridge defines them.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <ppsspp/ppsspp_config.h>
#include <ppsspp/Common/CommonTypes.h>
#include <ppsspp/Common/Serialize/Serializer.h>
#include <ppsspp/Common/System/NativeApp.h>
#include <ppsspp/Common/System/System.h>
#include <ppsspp/Core/CoreParameter.h>
#include <ppsspp/Core/MIPS/MIPS.h>
#include <ppsspp/Core/MIPS/MIPSTables.h>
#include <ppsspp/Core/System.h>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#include <mach/mach.h>
#include <ppsspp/Common/File/Path.h>
#include <ppsspp/Common/MemArena.h>
#include <ppsspp/Common/Render/Text/draw_text_cocoa.h>
#include <ppsspp/Core/Util/DarwinFileSystemServices.h>
#endif

// ---------------------------------------------------------------------------
// Host functions. Provenance's bridge (PVPPSSPPCore.mm and friends) defines
// these; the engine calls them.

std::string System_GetProperty(SystemProperty) { return ""; }
std::vector<std::string> System_GetPropertyStringVec(SystemProperty) { return {}; }
int64_t System_GetPropertyInt(SystemProperty) { return -1; }
float System_GetPropertyFloat(SystemProperty) { return -1.0f; }
bool System_GetPropertyBool(SystemProperty) { return false; }
void System_Toast(std::string_view) {}
void System_AskForPermission(SystemPermission) {}
PermissionStatus System_GetPermissionStatus(SystemPermission) { return PERMISSION_STATUS_GRANTED; }
void System_Vibrate(int) {}
void System_Notify(SystemNotification) {}
bool System_MakeRequest(SystemRequestType, int, const std::string &, const std::string &, int64_t, int64_t) { return false; }
void System_LaunchUrl(LaunchUrlType, std::string_view) {}
AudioBackend *System_CreateAudioBackend() { return nullptr; }

#if PPSSPP_PLATFORM(IOS)
std::vector<std::string> System_GetCameraDeviceList() { return {}; }
void copyDeepLinkForPath(std::string_view) {}
void bindDefaultFBO() {}
#endif

#if PPSSPP_PLATFORM(MAC)
std::vector<std::string> __mac_getDeviceList() { return {}; }
int __mac_startCapture(int, int) { return 0; }
int __mac_stopCapture() { return 0; }
#endif

#if defined(__APPLE__)
// The memory arena (Provenance's MemArenaDarwin.cpp).
size_t MemArena::roundup(size_t x) { return x; }
bool MemArena::GrabMemSpace(size_t size) {
	vm_size = size;
	return vm_allocate(mach_task_self(), &vm_mem, size, VM_FLAGS_ANYWHERE) == KERN_SUCCESS;
}
void MemArena::ReleaseSpace() {
	vm_deallocate(mach_task_self(), vm_mem, vm_size);
	vm_size = 0;
	vm_mem = 0;
}
void *MemArena::CreateView(s64 offset, size_t size, void *base) {
	vm_address_t target = (vm_address_t)base;
	vm_prot_t cur = 0, max = 0;
	kern_return_t result = vm_remap(mach_task_self(), &target, size, 0, false, mach_task_self(),
		vm_mem + offset, false, &cur, &max, VM_INHERIT_DEFAULT);
	return result == KERN_SUCCESS ? (void *)target : nullptr;
}
void MemArena::ReleaseView(s64, void *view, size_t size) {
	vm_deallocate(mach_task_self(), (vm_address_t)view, size);
}
bool MemArena::NeedsProbing() { return false; }
u8 *MemArena::Find4GBBase() { return nullptr; }

// Text rendering (Provenance compiles upstream's draw_text_cocoa.mm).
struct TextDrawerContext {};
class TextDrawerFontContext {};
TextDrawerCocoa::TextDrawerCocoa(Draw::DrawContext *draw) : TextDrawer(draw), ctx_(nullptr) {}
TextDrawerCocoa::~TextDrawerCocoa() {}
void TextDrawerCocoa::SetOrCreateFont(const FontStyle &) {}
bool TextDrawerCocoa::DrawStringBitmap(std::vector<uint8_t> &, TextStringEntry &, Draw::DataFormat, std::string_view, int, bool) { return false; }
void TextDrawerCocoa::MeasureStringInternal(std::string_view, float *w, float *h) { *w = 0.0f; *h = 0.0f; }
void TextDrawerCocoa::ClearFonts() { fontMap_.clear(); }

// Security-scoped file access (Provenance's DarwinFileSystemServices.mm).
Path DarwinFileSystemServices::appropriateMemoryStickDirectoryToUse() { return Path(); }
Path DarwinFileSystemServices::defaultMemoryStickPath() { return Path(); }
void DarwinFileSystemServices::setUserPreferredMemoryStickDirectory(Path) {}
Path DarwinFileSystemServices::reauthorizeBookmarkByPath(const Path &) { return Path(); }
void DarwinFileSystemServices::stopAccessingPath(const Path &) {}
void DarwinFileSystemServices::terminate() {}
#endif

// ---------------------------------------------------------------------------
// Libraries the app links next to the engine: rcheevos (Provenance's CRcheevos),
// FFmpeg (PPSSPPFFmpeg.xcframework) and, on iOS, tvOS and Mac Catalyst,
// OpenGLES.framework. The smoke test never reaches them, so inert C stubs stand
// in. The assembler label keeps the stub's C++ name apart from any header
// declaration of the real function.

#if defined(__APPLE__)
#define SMOKE_SYMBOL(name) "_" #name
#else
#define SMOKE_SYMBOL(name) #name
#endif
#define SMOKE_STUB(name) \
	extern "C" long smoke_stub_##name(void) __asm__(SMOKE_SYMBOL(name)); \
	extern "C" long smoke_stub_##name(void) { return 0; }

// rcheevos
SMOKE_STUB(rc_client_abort_async)
SMOKE_STUB(rc_client_begin_fetch_leaderboard_entries)
SMOKE_STUB(rc_client_begin_fetch_leaderboard_entries_around_user)
SMOKE_STUB(rc_client_create_achievement_list)
SMOKE_STUB(rc_client_create_leaderboard_list)
SMOKE_STUB(rc_client_destroy_achievement_list)
SMOKE_STUB(rc_client_destroy_leaderboard_entry_list)
SMOKE_STUB(rc_client_destroy_leaderboard_list)
SMOKE_STUB(rc_client_get_achievement_info)
SMOKE_STUB(rc_client_get_game_info)
SMOKE_STUB(rc_client_get_leaderboard_info)
SMOKE_STUB(rc_client_get_subset_info)
SMOKE_STUB(rc_client_get_user_game_summary)
SMOKE_STUB(rc_client_get_user_info)
SMOKE_STUB(rc_client_get_user_subset_summary)
SMOKE_STUB(rc_client_leaderboard_entry_get_user_image_url)
SMOKE_STUB(rc_client_logout)
SMOKE_STUB(rc_client_reset)

// FFmpeg (libavcodec 57 ABI)
SMOKE_STUB(av_dict_free)
SMOKE_STUB(av_dict_set)
SMOKE_STUB(av_dict_set_int)
SMOKE_STUB(av_frame_alloc)
SMOKE_STUB(av_frame_free)
SMOKE_STUB(av_frame_get_best_effort_timestamp)
SMOKE_STUB(av_frame_get_pkt_duration)
SMOKE_STUB(av_frame_unref)
SMOKE_STUB(av_free)
SMOKE_STUB(av_image_fill_arrays)
SMOKE_STUB(av_image_fill_linesizes)
SMOKE_STUB(av_image_fill_pointers)
SMOKE_STUB(av_image_get_buffer_size)
SMOKE_STUB(av_init_packet)
SMOKE_STUB(av_log_get_level)
SMOKE_STUB(av_log_set_callback)
SMOKE_STUB(av_log_set_level)
SMOKE_STUB(av_malloc)
SMOKE_STUB(av_new_packet)
SMOKE_STUB(av_packet_unref)
SMOKE_STUB(av_read_frame)
SMOKE_STUB(av_register_all)
SMOKE_STUB(av_seek_frame)
SMOKE_STUB(av_version_info)
SMOKE_STUB(avcodec_alloc_context3)
SMOKE_STUB(avcodec_close)
SMOKE_STUB(avcodec_decode_audio4)
SMOKE_STUB(avcodec_decode_video2)
SMOKE_STUB(avcodec_find_decoder)
SMOKE_STUB(avcodec_flush_buffers)
SMOKE_STUB(avcodec_free_context)
SMOKE_STUB(avcodec_open2)
SMOKE_STUB(avcodec_register_all)
SMOKE_STUB(avformat_alloc_context)
SMOKE_STUB(avformat_close_input)
SMOKE_STUB(avformat_find_stream_info)
SMOKE_STUB(avformat_new_stream)
SMOKE_STUB(avformat_open_input)
SMOKE_STUB(avio_alloc_context)
SMOKE_STUB(swr_alloc_set_opts)
SMOKE_STUB(swr_convert)
SMOKE_STUB(swr_free)
SMOKE_STUB(swr_init)
SMOKE_STUB(sws_freeContext)
SMOKE_STUB(sws_getCachedContext)
SMOKE_STUB(sws_getColorspaceDetails)
SMOKE_STUB(sws_getContext)
SMOKE_STUB(sws_scale)
SMOKE_STUB(sws_setColorspaceDetails)

// OpenGL ES, where the app links the real OpenGLES.framework. (macOS, visionOS
// and watchOS have no OpenGL ES; the engine carries its own inert stubs there.)
#if defined(__APPLE__) && (TARGET_OS_IOS || TARGET_OS_TV)
#define SMOKE_GL_ES3 1
#elif defined(__linux__)
#define SMOKE_GL_DESKTOP_GLES2 1  // local Linux check: PPSSPP's non-iOS GLES path
#endif

#if SMOKE_GL_ES3 || SMOKE_GL_DESKTOP_GLES2
SMOKE_STUB(glActiveTexture)
SMOKE_STUB(glAttachShader)
SMOKE_STUB(glBindAttribLocation)
SMOKE_STUB(glBindBuffer)
SMOKE_STUB(glBindFramebuffer)
SMOKE_STUB(glBindRenderbuffer)
SMOKE_STUB(glBindTexture)
SMOKE_STUB(glBlendColor)
SMOKE_STUB(glBlendEquationSeparate)
SMOKE_STUB(glBlendFuncSeparate)
SMOKE_STUB(glBufferData)
SMOKE_STUB(glBufferSubData)
SMOKE_STUB(glCheckFramebufferStatus)
SMOKE_STUB(glClear)
SMOKE_STUB(glClearColor)
SMOKE_STUB(glClearDepthf)
SMOKE_STUB(glClearStencil)
SMOKE_STUB(glColorMask)
SMOKE_STUB(glCompileShader)
SMOKE_STUB(glCompressedTexImage2D)
SMOKE_STUB(glCreateProgram)
SMOKE_STUB(glCreateShader)
SMOKE_STUB(glCullFace)
SMOKE_STUB(glDeleteBuffers)
SMOKE_STUB(glDeleteFramebuffers)
SMOKE_STUB(glDeleteProgram)
SMOKE_STUB(glDeleteRenderbuffers)
SMOKE_STUB(glDeleteShader)
SMOKE_STUB(glDeleteTextures)
SMOKE_STUB(glDepthFunc)
SMOKE_STUB(glDepthMask)
SMOKE_STUB(glDepthRangef)
SMOKE_STUB(glDisable)
SMOKE_STUB(glDisableVertexAttribArray)
SMOKE_STUB(glDrawArrays)
SMOKE_STUB(glDrawElements)
SMOKE_STUB(glEnable)
SMOKE_STUB(glEnableVertexAttribArray)
SMOKE_STUB(glFramebufferRenderbuffer)
SMOKE_STUB(glFramebufferTexture2D)
SMOKE_STUB(glFrontFace)
SMOKE_STUB(glGenBuffers)
SMOKE_STUB(glGenFramebuffers)
SMOKE_STUB(glGenRenderbuffers)
SMOKE_STUB(glGenTextures)
SMOKE_STUB(glGenerateMipmap)
SMOKE_STUB(glGetError)
SMOKE_STUB(glGetFloatv)
SMOKE_STUB(glGetIntegerv)
SMOKE_STUB(glGetProgramInfoLog)
SMOKE_STUB(glGetProgramiv)
SMOKE_STUB(glGetShaderInfoLog)
SMOKE_STUB(glGetShaderPrecisionFormat)
SMOKE_STUB(glGetShaderiv)
SMOKE_STUB(glGetString)
SMOKE_STUB(glGetUniformLocation)
SMOKE_STUB(glLinkProgram)
SMOKE_STUB(glPixelStorei)
SMOKE_STUB(glReadPixels)
SMOKE_STUB(glRenderbufferStorage)
SMOKE_STUB(glScissor)
SMOKE_STUB(glShaderSource)
SMOKE_STUB(glStencilFunc)
SMOKE_STUB(glStencilMask)
SMOKE_STUB(glStencilOp)
SMOKE_STUB(glTexImage2D)
SMOKE_STUB(glTexParameterf)
SMOKE_STUB(glTexParameteri)
SMOKE_STUB(glTexSubImage2D)
SMOKE_STUB(glUniform1f)
SMOKE_STUB(glUniform1i)
SMOKE_STUB(glUniform1iv)
SMOKE_STUB(glUniform2fv)
SMOKE_STUB(glUniform2iv)
SMOKE_STUB(glUniform3fv)
SMOKE_STUB(glUniform3iv)
SMOKE_STUB(glUniform4fv)
SMOKE_STUB(glUniform4iv)
SMOKE_STUB(glUniformMatrix4fv)
SMOKE_STUB(glUseProgram)
SMOKE_STUB(glVertexAttribPointer)
SMOKE_STUB(glViewport)
#endif

#if SMOKE_GL_ES3
// OpenGL ES 3.0 entry points the iOS path calls directly.
SMOKE_STUB(glBindVertexArray)
SMOKE_STUB(glBlitFramebuffer)
SMOKE_STUB(glDeleteQueries)
SMOKE_STUB(glDeleteVertexArrays)
SMOKE_STUB(glDrawElementsInstanced)
SMOKE_STUB(glFlushMappedBufferRange)
SMOKE_STUB(glGenQueries)
SMOKE_STUB(glGenVertexArrays)
SMOKE_STUB(glGetAttribLocation)
SMOKE_STUB(glGetStringi)
SMOKE_STUB(glMapBufferRange)
SMOKE_STUB(glReadBuffer)
SMOKE_STUB(glTexImage3D)
SMOKE_STUB(glUniform1uiv)
SMOKE_STUB(glUniform2uiv)
SMOKE_STUB(glUniform3uiv)
SMOKE_STUB(glUniform4uiv)
SMOKE_STUB(glUnmapBuffer)
#endif

#if SMOKE_GL_DESKTOP_GLES2
SMOKE_STUB(eglGetCurrentDisplay)
SMOKE_STUB(eglGetProcAddress)
SMOKE_STUB(eglQueryString)
#endif

// ---------------------------------------------------------------------------
// The test program.

namespace {

int failures = 0;

void Check(bool ok, const char *what) {
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		failures++;
	}
}

constexpr u32 RType(int rs, int rt, int rd, int sa, int funct) {
	return (u32)(rs << 21) | (u32)(rt << 16) | (u32)(rd << 11) | (u32)(sa << 6) | (u32)funct;
}
constexpr u32 IType(int op, int rs, int rt, u32 imm) {
	return (u32)(op << 26) | (u32)(rs << 21) | (u32)(rt << 16) | (imm & 0xFFFF);
}

enum : int { T0 = 8, T1 = 9, S0 = 16, S1 = 17, S2 = 18, S3 = 19 };

// One step: a xorshift32 update of t0, then sums and a 64-bit product of it.
const u32 kStep[] = {
	RType(0, T0, T1, 13, 0x00),   // sll   t1, t0, 13
	RType(T0, T1, T0, 0, 0x26),   // xor   t0, t0, t1
	RType(0, T0, T1, 17, 0x02),   // srl   t1, t0, 17
	RType(T0, T1, T0, 0, 0x26),   // xor   t0, t0, t1
	RType(0, T0, T1, 5, 0x00),    // sll   t1, t0, 5
	RType(T0, T1, T0, 0, 0x26),   // xor   t0, t0, t1
	RType(S0, T0, S0, 0, 0x21),   // addu  s0, s0, t0
	RType(T0, S1, 0, 0, 0x19),    // multu t0, s1
	RType(0, 0, T1, 0, 0x12),     // mflo  t1
	RType(S2, T1, S2, 0, 0x26),   // xor   s2, s2, t1
	RType(0, 0, T1, 0, 0x10),     // mfhi  t1
	RType(S3, T1, S3, 0, 0x21),   // addu  s3, s3, t1
	IType(0x09, S1, S1, 3),       // addiu s1, s1, 3
};
constexpr int kStepsPerFrame = 64;
constexpr int kFrames = 12;
constexpr int kSaveFrame = 4;

struct Model {
	u32 t0, t1, s0, s1, s2, s3, hi, lo, pc;
	void Step() {
		t1 = t0 << 13; t0 ^= t1;
		t1 = t0 >> 17; t0 ^= t1;
		t1 = t0 << 5; t0 ^= t1;
		s0 += t0;
		u64 product = (u64)t0 * s1;
		lo = (u32)product; hi = (u32)(product >> 32);
		t1 = lo; s2 ^= t1;
		t1 = hi; s3 += t1;
		s1 += 3;
		pc += 4 * (u32)(sizeof(kStep) / sizeof(kStep[0]));
	}
	bool Matches(const MIPSState &cpu) const {
		for (int i = 0; i < 32; i++)
			if (i != T0 && i != T1 && i != S0 && i != S1 && i != S2 && i != S3 && cpu.r[i] != 0)
				return false;
		return cpu.r[T0] == t0 && cpu.r[T1] == t1 && cpu.r[S0] == s0 && cpu.r[S1] == s1 &&
			cpu.r[S2] == s2 && cpu.r[S3] == s3 && cpu.hi == hi && cpu.lo == lo && cpu.pc == pc;
	}
};

u64 Digest(const MIPSState &cpu) {
	u64 h = 1469598103934665603ULL;
	auto mix = [&](u32 v) { h = (h ^ v) * 1099511628211ULL; };
	for (int i = 0; i < 32; i++)
		mix(cpu.r[i]);
	mix(cpu.hi);
	mix(cpu.lo);
	mix(cpu.pc);
	return h;
}

// Runs one frame on the interpreter and returns the CPU digest after it.
u64 RunFrame(Model *model) {
	for (int step = 0; step < kStepsPerFrame; step++) {
		for (u32 op : kStep)
			MIPSInterpret(MIPSOpcode(op));
		if (model)
			model->Step();
	}
	return Digest(mipsr4k);
}

}  // namespace

int main() {
	PSP_CoreParameter().cpuCore = CPUCore::INTERPRETER;
	mipsr4k.Init();
	Check(currentMIPS == &mipsr4k, "Init makes the core current");
	Check(mipsr4k.pc == 0 && mipsr4k.r[T0] == 0, "Init clears the registers");

	const u32 seed = 0x2545F491u;
	mipsr4k.r[T0] = seed;
	mipsr4k.r[S1] = 7;
	mipsr4k.pc = 0x08804000;
	Model model{seed, 0, 0, 7, 0, 0, 0, 0, 0x08804000};

	std::vector<u8> state;
	std::vector<u64> recorded;
	Model saved{};
	for (int frame = 0; frame < kFrames; frame++) {
		if (frame == kSaveFrame) {
			if (CChunkFileReader::MeasureAndSavePtr(mipsr4k, &state) != CChunkFileReader::ERROR_NONE || state.empty()) {
				std::fprintf(stderr, "FAIL: save state\n");
				return 1;
			}
			saved = model;
		}
		u64 digest = RunFrame(&model);
		Check(model.Matches(mipsr4k), "interpreter matches the model");
		if (frame >= kSaveFrame)
			recorded.push_back(digest);
	}
	Check(mipsr4k.r[S0] != 0 && mipsr4k.r[S2] != 0 && mipsr4k.r[S3] != 0, "program produced values");

	// Disturb the CPU, then load the state and replay the recorded frames.
	u64 before = Digest(mipsr4k);
	std::memset(mipsr4k.r, 0xA5, sizeof(mipsr4k.r));
	mipsr4k.hi = mipsr4k.lo = 0xA5A5A5A5u;
	mipsr4k.pc = 0;
	std::string error;
	if (CChunkFileReader::LoadPtr(state.data(), mipsr4k, &error) != CChunkFileReader::ERROR_NONE) {
		std::fprintf(stderr, "FAIL: load state: %s\n", error.c_str());
		return 1;
	}
	// Every field the model tracks must come back before any instruction runs.
	Check(saved.Matches(mipsr4k), "load state restores every register");
	for (size_t i = 0; i < recorded.size(); i++)
		Check(RunFrame(nullptr) == recorded[i], "replay matches the recording");
	Check(Digest(mipsr4k) == before, "replay ends in the same state");

	mipsr4k.Shutdown();

	if (failures) {
		std::fprintf(stderr, "%d check(s) failed\n", failures);
		return 1;
	}
	std::printf("libppsspp smoke test passed: %d frames, state of %zu bytes replayed %zu frames\n",
		kFrames, state.size(), recorded.size());
	return 0;
}
