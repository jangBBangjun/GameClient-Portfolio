#include "Benchmark.h"
#include "Renderer.h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace
{
struct Options
{
    bool warp = false;
    bool benchmark = false;
    bool smoke = false;
    bool sweep = false;
    UINT grid = 0;
    bool help = false;
    std::filesystem::path output;
};

Options ParseOptions(int argc, wchar_t** argv)
{
    Options options;
    for (int i = 1; i < argc; ++i)
    {
        const std::wstring_view arg = argv[i];
        if (arg == L"--warp") options.warp = true;
        else if (arg == L"--benchmark") options.benchmark = true;
        else if (arg == L"--smoke") options.smoke = true;
        else if (arg == L"--sweep") options.sweep = true;
        else if (arg == L"--grid" && i + 1 < argc)
        {
            const std::wstring_view grid = argv[++i];
            if (grid == L"6") options.grid = 6;
            else if (grid == L"12") options.grid = 12;
            else if (grid == L"24") options.grid = 24;
            else throw std::invalid_argument("--grid requires 6, 12, or 24.");
        }
        else if (arg == L"--help" || arg == L"-h") options.help = true;
        else if (arg == L"--out" && i + 1 < argc) options.output = argv[++i];
        else throw std::invalid_argument("Unknown or incomplete option. Use --help.");
    }
    if (options.benchmark && options.smoke)
        throw std::invalid_argument("Choose either --benchmark or --smoke.");
    if (options.sweep && options.benchmark)
        throw std::invalid_argument("Choose either --sweep or --benchmark.");
    if (options.grid && options.sweep)
        throw std::invalid_argument("--sweep already selects all grid sizes.");
    if (!options.output.empty() && !options.benchmark && !options.smoke && !options.sweep)
        throw std::invalid_argument("--out requires --benchmark, --smoke, or --sweep.");
    return options;
}

struct WindowState
{
    OutlineMode mode = OutlineMode::Off;
    bool redraw = true;
};

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM key, LPARAM detail)
{
    if (message == WM_NCCREATE)
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(detail);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }

    auto* state = reinterpret_cast<WindowState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    switch (message)
    {
        case WM_KEYDOWN:
            if (key == VK_ESCAPE)
            {
                DestroyWindow(window);
                return 0;
            }
            if (state && key == VK_SPACE && !(detail & (1L << 30)))
            {
                switch (state->mode)
                {
                    case OutlineMode::Off: state->mode = OutlineMode::Individual; break;
                    case OutlineMode::Individual: state->mode = OutlineMode::Instanced; break;
                    case OutlineMode::Instanced: state->mode = OutlineMode::Off; break;
                }
                state->redraw = true;
                return 0;
            }
            break;
        case WM_PAINT:
            ValidateRect(window, nullptr);
            if (state) state->redraw = true;
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, key, detail);
}

void RunPreview(Renderer& renderer)
{
    const auto instance = GetModuleHandleW(nullptr);
    constexpr wchar_t className[] = L"OutlineABPreview";
    WNDCLASSW wc{};
    wc.hInstance = instance;
    wc.lpfnWndProc = WindowProc;
    wc.lpszClassName = className;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    if (!RegisterClassW(&wc))
        throw std::runtime_error("RegisterClassW failed.");

    WindowState state;
    constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT size{0, 0, 1152, 648};
    AdjustWindowRect(&size, style, FALSE);
    const HWND window = CreateWindowExW(0, className, L"OutlineAB", style, CW_USEDEFAULT,
                                       CW_USEDEFAULT, size.right - size.left, size.bottom - size.top,
                                       nullptr, nullptr, instance, &state);
    if (!window)
        throw std::runtime_error("CreateWindowExW failed.");

    renderer.AttachWindow(window);
    ShowWindow(window, SW_SHOW);
    for (;;)
    {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            if (message.message == WM_QUIT)
                return;
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }

        if (state.redraw && !IsIconic(window))
        {
            const auto draws = renderer.RenderScene(state.mode);
            renderer.Present();
            const wchar_t* mode = state.mode == OutlineMode::Off ? L"OFF" :
                                  state.mode == OutlineMode::Individual ? L"ON / individual" : L"ON / instanced";
            const auto title = std::wstring(L"OutlineAB DX11 v2  |  ") + mode + L"  |  " +
                               std::to_wstring(renderer.backgroundCount()) + L" props  |  " +
                               std::to_wstring(draws.total()) + L" draws  |  Space to toggle";
            SetWindowTextW(window, title.c_str());
            state.redraw = false;
        }
        WaitMessage();
    }
}
}

int wmain(int argc, wchar_t** argv)
{
    try
    {
        const auto options = ParseOptions(argc, argv);
        if (options.help)
        {
            std::cout << "OutlineAB [--grid 6|12|24] [--warp]\n"
                         "OutlineAB --benchmark [--grid 6|12|24] [--warp] [--out new_directory]\n"
                         "OutlineAB --sweep [--smoke] [--warp] [--out new_directory]\n"
                         "OutlineAB --smoke [--grid 6|12|24] [--warp] [--out new_directory]\n";
            return 0;
        }

        Renderer renderer(options.warp);
        if (options.grid)
            renderer.SetGrid(options.grid);
        if (options.benchmark || options.smoke || options.sweep)
        {
            const auto stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
            const auto folder = options.output.empty()
                ? std::filesystem::path("outline_run_" + std::to_string(stamp)) : options.output;
            const BenchmarkPlan plan = options.smoke ? BenchmarkPlan{2, 3} : BenchmarkPlan{};
            if (options.sweep)
            {
                if (!std::filesystem::create_directory(folder))
                    throw std::runtime_error("Output directory already exists. Choose another name.");
                for (const UINT side : {6u, 12u, 24u})
                {
                    renderer.SetGrid(side);
                    RunBenchmark(renderer, folder / ("props_" + std::to_string(side * side)),
                                 plan, options.warp, options.smoke, true);
                }
            }
            else
                RunBenchmark(renderer, folder, plan, options.warp, options.smoke, options.grid != 0);
            std::wcout << L"Results: " << std::filesystem::absolute(folder).wstring() << L'\n';
        }
        else
            RunPreview(renderer);
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "OutlineAB: " << error.what() << '\n';
        return 1;
    }
}
