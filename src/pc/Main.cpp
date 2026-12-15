// Audio output is OpenAL-soft (etapa 2 of the 2026-10 migration); gamepad
// input is SDL3 (etapa 3) and desktop sockets are native Winsock/BSD.
// Window, GL context and keyboard/mouse events are GLFW's job.

#include <cctype>
#include <cstring>
#if defined(OPTICRAFT_RETRO_ANSI_IO)
#if defined(__SSE__) || defined(__SSE2__)
#error "Win98 probe must be compiled with x87, without SSE/SSE2."
#endif
#include "pc/win32/RetroAnsiIo.h"
#else
#include <filesystem>
#endif
#include <fstream>
#include <string>
#include <cstdio>
#include <stdexcept>
#if defined(MC_WIN32)
#include <windows.h>
#include <d3d9.h>
#include "pc/render/d3d9/PcD3D9Context.h"
#endif

#include <GLFW/glfw3.h>

#include "client/Minecraft.h"
#include "net/minecraft/src/GameResources.h"
#include "net/minecraft/src/Tessellator.h"

#include "external/GlfwException.h"

#include "platform/Log.h"
#include "lwjgl/GLContext.h"
#include "pc/render/PcRenderBackend.h"

namespace
{
auto startupPath(const char* relative)
{
#if defined(OPTICRAFT_RETRO_ANSI_IO)
    const auto path = retroAnsi::join(GameResources::getExeDir(), relative);
    if (!retroAnsi::validPath(path)) throw std::runtime_error("Invalid retro startup path (use an ASCII installation path).");
    return path;
#else
    return std::filesystem::path(GameResources::getExeDir()) / relative;
#endif
}
std::string trimUsername(std::string value)
{
	if (value.size() >= 3 &&
		static_cast<unsigned char>(value[0]) == 0xef &&
		static_cast<unsigned char>(value[1]) == 0xbb &&
		static_cast<unsigned char>(value[2]) == 0xbf)
	{
		value.erase(0, 3);
	}

	const auto first = value.find_first_not_of(" \t\r\n");
	if (first == std::string::npos)
		return "";
	const auto last = value.find_last_not_of(" \t\r\n");
	return value.substr(first, last - first + 1);
}

PcRenderBackendType loadRenderBackendPreference()
{
	const auto path = startupPath(".minecraft/options.txt");
	std::ifstream input(path);
	std::string line;
	while (input && std::getline(input, line))
	{
		if (line.rfind("renderBackend:", 0) != 0)
			continue;
		return pcRenderBackendFromString(line.substr(14));
	}
	return PcRenderBackendType::OpenGL;
}

int loadOptiFineAaLevel()
{
	const auto path = startupPath(".minecraft/options.txt");
	std::ifstream input(path);
	std::string line;
	while (input && std::getline(input, line))
	{
		if (line.rfind("ofAaLevel:", 0) != 0)
			continue;
		try
		{
			const int value = std::stoi(line.substr(10));
			switch (value)
			{
			case 2: case 4: case 8: case 16: return value;
			default: return 0;
			}
		}
		catch (...)
		{
			return 0;
		}
	}
	return 0;
}

std::string loadUsername()
{
	const auto path = startupPath("username.txt");
	std::ifstream input(path);
	std::string username;
	if (input && std::getline(input, username))
		username = trimUsername(username);

	if (!username.empty())
		return username;

	username = "Player";
	std::ofstream output(path, std::ios::trunc);
	if (output)
		output << username << '\n';
	return username;
}
}

namespace {
bool smokeMode = false;
int startupError(const char* message)
{
    std::fprintf(stderr, "%s\n", message);
#if defined(MC_WIN32)
    if (!smokeMode) MessageBoxA(nullptr, message, "OptiCraft LowSpec", MB_OK | MB_ICONERROR);
#endif
    return 1;
}
}

int main(int argc, char *argv[])
{
#if defined(OPTICRAFT_RETRO_ANSI_IO)
    try { (void)startupPath(".minecraft/options.txt"); }
    catch (const std::exception& e) { return startupError(e.what()); }
#endif

	PcRenderBackendType requestedBackend = loadRenderBackendPreference();
	bool backendOverridden = false;
	bool requireD3D9 = false;
	int initialWidth = 854, initialHeight = 480;
	std::string parsedUsername;
	std::string parsedAuth;

	for (int i = 1; i < argc; ++i)
	{
		const char* rawArg = argv[i];
		if (rawArg == nullptr || rawArg[0] == '\0')
			continue;

		const std::string arg = rawArg;
		if (arg == "-gl" || arg == "--gl" || arg == "-opengl" || arg == "--opengl")
		{
			requestedBackend = PcRenderBackendType::OpenGL;
			backendOverridden = true;
		}
		else if (arg == "-d3d9" || arg == "--d3d9" || arg == "-dx9" || arg == "--dx9" || arg == "-directx9" || arg == "--directx9")
		{
			requestedBackend = PcRenderBackendType::Direct3D9;
			backendOverridden = true;
		}
		else if (arg == "-sw" || arg == "--sw" || arg == "-software" || arg == "--software" || arg == "-soft" || arg == "--soft")
		{
			requestedBackend = PcRenderBackendType::Software;
			backendOverridden = true;
		}
		else if (arg == "--d3d9-smoke")
		{
			smokeMode = true;
		}
		else if (arg == "--require-d3d9")
		{
			requireD3D9 = true;
		}
		else if (arg == "--window-size")
		{
			if (i + 1 >= argc || argv[i+1] == nullptr)
				return startupError("Missing --window-size WIDTHxHEIGHT.");
			char extra = 0;
			if (std::sscanf(argv[++i], "%5dx%5d%c", &initialWidth, &initialHeight, &extra) != 2 ||
			    initialWidth < 320 || initialWidth > 3840 || initialHeight < 240 || initialHeight > 2160)
				return startupError("Invalid --window-size; use WIDTHxHEIGHT (320x240 to 3840x2160).");
		}
		else if ((arg == "-u" || arg == "--username" || arg == "--user") && i + 1 < argc && argv[i + 1] != nullptr)
		{
			parsedUsername = argv[++i];
		}
		else if ((arg == "-a" || arg == "--auth" || arg == "--session") && i + 1 < argc && argv[i + 1] != nullptr)
		{
			parsedAuth = argv[++i];
		}
		else if (arg == "-h" || arg == "--help")
		{
			std::printf("OptiCraft Heritage (PC)\n");
			std::printf("Usage: OptiCraft [options] [username] [auth-token]\n\n");
			std::printf("Rendering Flags:\n");
			std::printf("  -gl, --gl              Use OpenGL backend\n");
			std::printf("  -d3d9, --d3d9          Use Direct3D 9 backend (Windows only)\n");
			std::printf("  -sw, --software        Use Software renderer (CPU rasterizer)\n");
			std::printf("  --d3d9-smoke          Test D3D9 context, clear and present without assets\n");
			std::printf("  --require-d3d9         Require Direct3D 9; no OpenGL fallback\n");
			std::printf("  --window-size WxH      Set initial window dimensions\n\n");
			return 0;
		}
		else if (arg[0] != '-' || arg == "-")
		{
			if (parsedUsername.empty() && arg != "-")
				parsedUsername = arg;
			else if (parsedAuth.empty())
				parsedAuth = arg;
		}
	}

	if (smokeMode) { requestedBackend=PcRenderBackendType::Direct3D9; requireD3D9=true; }
	if (backendOverridden)
	{
		MC_LOG_INFO("pc", "Command-line render backend flag selected: %s",
		            pcRenderBackendDisplayName(requestedBackend));
	}

	if (requireD3D9 && requestedBackend != PcRenderBackendType::Direct3D9)
		return startupError("--require-d3d9 requires the Direct3D 9 backend.");
	if (requireD3D9 && !pcRenderBackendIsSupported(requestedBackend))
		return startupError("This executable does not support Direct3D 9. Build gcc32-legacy-release.");
	if (!glfwInit())
		return startupError("GLFW initialization failed.");
	pcRenderBackendSetRequested(requestedBackend);
	lwjgl::GLContext::setInitialWindowSize(initialWidth, initialHeight);
	lwjgl::GLContext::setRequireDirect3D9(requireD3D9);
	lwjgl::GLContext::setRequestedSamples(loadOptiFineAaLevel());
	try { lwjgl::GLContext::instantiate(); }
	catch (const std::exception& e) { glfwTerminate(); return startupError(e.what()); }
	if (smokeMode)
	{
#if defined(MC_WIN32)
		// Actual HAL device from the production backend; no resource pack or game start.
		GLFWwindow* window=lwjgl::GLContext::detail::getWindow();
		glfwShowWindow(window);
		auto* device=pcD3D9GetDevice();
		if (!device || !pcRenderBackendIsDirect3D9()) return startupError("D3D9 smoke: device unavailable.");
		for (unsigned i=0;i<8;++i) {
			glfwPollEvents();
			if (FAILED(device->Clear(0,nullptr,D3DCLEAR_TARGET,D3DCOLOR_XRGB(20u+i*20u,80u,120u),1.0f,0)) || !pcD3D9Present())
				return startupError("D3D9 smoke: clear/present failed.");
			Sleep(20);
		}
		std::printf("D3D9 SMOKE PASS: 8 clear/present operations (not gameplay).\n");
		return 0;
#else
		return startupError("D3D9 smoke requires Windows.");
#endif
	}
#if PLATFORM_PC
	Tessellator::convertQuadsToTriangles = !pcRenderBackendIsDirect3D9();
#endif

	jstring username = parsedUsername.empty() ? loadUsername() : parsedUsername;
	jstring auth = parsedAuth.empty() ? "-" : parsedAuth;

	Minecraft::start(&username, &auth);

	return 0;
}
