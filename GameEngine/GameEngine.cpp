#define _CRT_SECURE_NO_WARNINGS

// If exporting as dll
#define TPGE_EXPORTS

#ifdef TPGE_EXPORTS
#include "Exports.h"

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    {
        // DLL loaded into a process.
        // Good place for very small initialization only.

        DisableThreadLibraryCalls(hModule);
        break;
    }

    case DLL_PROCESS_DETACH:
    {
        // DLL unloaded from a process.
        // Good place for very small cleanup only.
        break;
    }

    case DLL_THREAD_ATTACH:
    {
        // New thread created in this process.
        break;
    }

    case DLL_THREAD_DETACH:
    {
        // Thread exiting.
        break;
    }
    }

    return TRUE;
}

#else
#include "MatXViewerScene.h"

int APIENTRY WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nShowCmd)
{
#ifdef _DEBUG
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	//_CrtSetBreakAlloc(1648658); // example: break at specific leak ID
#endif

	BrushPP ClearBrush = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
	WndCreatorW Wnd = WndCreatorW(CS_OWNDC, L"GameEngine", L"Game Engine", LoadCursorW(NULL, IDC_ARROW), NULL, ClearBrush, (DWORD)WndExModes::BorderLessEx, (DWORD)WndModes::BorderLess | (DWORD)WndModes::ClipChildren, 0, 0, TerraPGE::Renderer::sx, TerraPGE::Renderer::sy);

#ifdef _DEBUG
	TerraPGE::Renderer::RenderingUtils::OpenConsole();
#endif

	MatXViewerScene* ExScene = new MatXViewerScene();

	TerraPGE::Run(Wnd, ExScene);

	TerraPGE::Core::LogInfo("[APP]", "Exiting...");

	Wnd.Destroy();

#ifdef _DEBUG
	system("timeout \t 8");
#endif
}

#endif