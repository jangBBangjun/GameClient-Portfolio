#include "Benchmark.h"
#include "Renderer.h"
#include "Statistics.h"

#include <array>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <stdexcept>
#include <thread>

namespace
{
struct FrameQuery
{
    ComPtr<ID3D11Query> begin;
    ComPtr<ID3D11Query> end;
    DrawCounts draws;
    double cpuSubmitMs = 0;
};

using Clock = std::chrono::steady_clock;

const char* Condition(OutlineMode mode)
{
    switch (mode)
    {
        case OutlineMode::Off: return "Off";
        case OutlineMode::Individual: return "On";
        case OutlineMode::Instanced: return "OnInstanced";
    }
    throw std::invalid_argument("Invalid outline mode.");
}

ComPtr<ID3D11Query> CreateQuery(ID3D11Device* device, D3D11_QUERY type)
{
    D3D11_QUERY_DESC desc{type, 0};
    ComPtr<ID3D11Query> query;
    Check(device->CreateQuery(&desc, query.GetAddressOf()), "Create GPU query");
    return query;
}

template<class T>
T ReadQuery(ID3D11DeviceContext* context, ID3D11Query* query, Clock::time_point deadline)
{
    T result{};
    for (;;)
    {
        const HRESULT status = context->GetData(query, &result, static_cast<UINT>(sizeof(result)),
                                                D3D11_ASYNC_GETDATA_DONOTFLUSH);
        if (status == S_OK)
            return result;

        Check(status, "Read GPU query");
        if (Clock::now() >= deadline)
            throw std::runtime_error("GPU query timeout. This run is incomplete.");
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

std::ofstream OpenFile(const std::filesystem::path& file)
{
    std::ofstream stream;
    stream.exceptions(std::ios::failbit | std::ios::badbit);
    stream.open(file, std::ios::binary);
    stream.imbue(std::locale::classic());
    return stream;
}

void SaveBitmap(const std::filesystem::path& path, const std::vector<std::uint8_t>& rgba)
{
    auto stream = OpenFile(path);
    BITMAPFILEHEADER file{};
    BITMAPINFOHEADER info{};
    file.bfType = 0x4d42;
    file.bfOffBits = sizeof(file) + sizeof(info);
    info.biSize = sizeof(info);
    info.biWidth = renderWidth;
    info.biHeight = -static_cast<LONG>(renderHeight);
    info.biPlanes = 1;
    info.biBitCount = 32;
    info.biCompression = BI_RGB;
    info.biSizeImage = static_cast<DWORD>(rgba.size());
    file.bfSize = file.bfOffBits + info.biSizeImage;
    stream.write(reinterpret_cast<const char*>(&file), sizeof(file));
    stream.write(reinterpret_cast<const char*>(&info), sizeof(info));

    auto bgra = rgba;
    for (size_t i = 0; i < bgra.size(); i += 4)
        std::swap(bgra[i], bgra[i + 2]);
    stream.write(reinterpret_cast<const char*>(bgra.data()), static_cast<std::streamsize>(bgra.size()));
    stream.close();
}

size_t ChangedPixels(const std::vector<std::uint8_t>& left, const std::vector<std::uint8_t>& right)
{
    size_t changed = 0;
    for (size_t i = 0; i < left.size(); i += 4)
    {
        if (left[i] != right[i] || left[i + 1] != right[i + 1] || left[i + 2] != right[i + 2])
            ++changed;
    }
    return changed;
}

void WriteStatistics(std::ostream& output, const std::vector<double>& values)
{
    if (values.empty())
        output << ",,";
    else
    {
        const auto [mean, median, p95] = Summarize(values);
        output << mean << ',' << median << ',' << p95;
    }
}

void WriteSummary(std::ostream& output, OutlineMode condition, int repeat, int requested,
                  const std::vector<double>& gpu, const std::vector<double>& cpu, DrawCounts draws)
{
    output << Condition(condition) << ',' << repeat << ',' << requested << ',' << gpu.size() << ','
           << draws.opaque << ',' << draws.foregroundOutline << ',' << draws.backgroundOutline
           << ',' << draws.total() << ',';
    WriteStatistics(output, gpu);
    output << ',';
    WriteStatistics(output, cpu);
    output << '\n';
}

void RequireExpectedDraws(DrawCounts draws, DrawCounts expected)
{
    if (draws.opaque != expected.opaque || draws.foregroundOutline != expected.foregroundOutline ||
        draws.backgroundOutline != expected.backgroundOutline)
        throw std::runtime_error("Draw submission preflight failed.");
}
}

void RunBenchmark(Renderer& renderer, const std::filesystem::path& output,
                  const BenchmarkPlan& plan, bool warp, bool smoke, bool compareInstancing)
{
    if (!std::filesystem::create_directory(output))
        throw std::runtime_error("Output directory already exists. Choose another name.");

    using Mode = OutlineMode;
    const auto capture = [&](Mode mode)
    {
        RequireExpectedDraws(renderer.RenderScene(mode), renderer.ExpectedDraws(mode));
        return renderer.ReadPixels();
    };
    const auto off = capture(Mode::Off);
    const auto offRepeat = capture(Mode::Off);
    const auto on = capture(Mode::Individual);
    const auto instanced = compareInstancing ? capture(Mode::Instanced) : std::vector<std::uint8_t>{};
    const size_t stability = ChangedPixels(off, offRepeat);
    const size_t outline = ChangedPixels(off, on);
    const size_t instancingDifference = compareInstancing ? ChangedPixels(on, instanced) : 0;
    const bool preflightPassed = stability == 0 && outline > 0 && instancingDifference == 0;
    {
        auto preflight = OpenFile(output / "preflight.txt");
        preflight << "resolution=1920x1080\n"
                  << "off_vs_off_changed_pixels=" << stability << '\n'
                  << "off_vs_on_changed_pixels=" << outline << '\n';
        if (compareInstancing)
            preflight << "on_vs_instanced_changed_pixels=" << instancingDifference << '\n';
        preflight << "status=" << (preflightPassed ? "pass" : "fail") << '\n';
        preflight.close();
    }
    SaveBitmap(output / "outline_off.bmp", off);
    SaveBitmap(output / "outline_on.bmp", on);
    if (compareInstancing)
        SaveBitmap(output / "outline_instanced.bmp", instanced);
    if (!preflightPassed)
        throw std::runtime_error("Pixel preflight failed. See preflight.txt and captures.");

    const std::vector<Mode> sequence = compareInstancing
        ? std::vector<Mode>{Mode::Off, Mode::Individual, Mode::Instanced,
                            Mode::Individual, Mode::Instanced, Mode::Off,
                            Mode::Instanced, Mode::Off, Mode::Individual}
        : std::vector<Mode>{Mode::Off, Mode::Individual, Mode::Individual,
                            Mode::Off, Mode::Off, Mode::Individual};

    auto frames = OpenFile(output / "frames.csv");
    auto summary = OpenFile(output / "summary.csv");
    frames << "condition,repeat,frame,opaque_draws,foreground_outline_draws,"
              "background_outline_draws,total_draws,gpu_valid,gpu_ms,cpu_submit_ms\n";
    summary << "condition,repeat,requested_frames,valid_gpu_frames,opaque_draws,"
               "foreground_outline_draws,background_outline_draws,total_draws,"
               "mean_gpu_ms,median_gpu_ms,p95_gpu_ms,mean_cpu_submit_ms,"
               "median_cpu_submit_ms,p95_cpu_submit_ms\n";
    frames << std::fixed << std::setprecision(6);
    summary << std::fixed << std::setprecision(6);

    std::array<std::vector<double>, 3> allGpu;
    std::array<std::vector<double>, 3> allCpu;
    auto* context = renderer.context();
    auto round = CreateQuery(renderer.device(), D3D11_QUERY_TIMESTAMP_DISJOINT);
    std::vector<FrameQuery> queries(static_cast<size_t>(plan.frames));
    for (auto& frame : queries)
    {
        frame.begin = CreateQuery(renderer.device(), D3D11_QUERY_TIMESTAMP);
        frame.end = CreateQuery(renderer.device(), D3D11_QUERY_TIMESTAMP);
    }

    int repeat = 0;
    for (const Mode mode : sequence)
    {
        ++repeat;
        for (int i = 0; i < plan.warmup; ++i)
            renderer.RenderScene(mode);

        context->Begin(round.Get());
        for (auto& frame : queries)
        {
            context->End(frame.begin.Get());
            const auto cpuStart = Clock::now();
            frame.draws = renderer.RenderScene(mode);
            frame.cpuSubmitMs = std::chrono::duration<double, std::milli>(Clock::now() - cpuStart).count();
            context->End(frame.end.Get());
        }
        context->End(round.Get());
        context->Flush();
        const auto deadline = Clock::now() + std::chrono::seconds(60);
        const auto timing = ReadQuery<D3D11_QUERY_DATA_TIMESTAMP_DISJOINT>(context, round.Get(), deadline);

        std::vector<double> gpu;
        std::vector<double> cpu;
        gpu.reserve(queries.size());
        cpu.reserve(queries.size());
        const DrawCounts expected = renderer.ExpectedDraws(mode);
        int index = 0;
        for (const auto& frame : queries)
        {
            ++index;
            const UINT64 start = ReadQuery<UINT64>(context, frame.begin.Get(), deadline);
            const UINT64 finish = ReadQuery<UINT64>(context, frame.end.Get(), deadline);
            const bool usable = !timing.Disjoint && timing.Frequency != 0 && finish >= start;
            RequireExpectedDraws(frame.draws, expected);
            frames << Condition(mode) << ',' << repeat << ',' << index << ',' << frame.draws.opaque
                   << ',' << frame.draws.foregroundOutline << ',' << frame.draws.backgroundOutline
                   << ',' << frame.draws.total() << ',' << (usable ? 1 : 0) << ',';
            if (usable)
            {
                const double milliseconds = static_cast<double>(finish - start) * 1000.0 /
                                            static_cast<double>(timing.Frequency);
                gpu.push_back(milliseconds);
                frames << milliseconds;
            }
            frames << ',' << frame.cpuSubmitMs << '\n';
            cpu.push_back(frame.cpuSubmitMs);
        }
        WriteSummary(summary, mode, repeat, plan.frames, gpu, cpu, expected);
        const auto slot = static_cast<size_t>(mode);
        allGpu[slot].insert(allGpu[slot].end(), gpu.begin(), gpu.end());
        allCpu[slot].insert(allCpu[slot].end(), cpu.begin(), cpu.end());
        std::cout << renderer.backgroundCount() << " background objects | round " << repeat << '/'
                  << sequence.size() << ' ' << Condition(mode) << " | " << expected.total()
                  << " draws | " << gpu.size() << '/' << plan.frames << " valid GPU samples" << std::endl;
    }
    for (size_t slot = 0; slot < allCpu.size(); ++slot)
    {
        if (allCpu[slot].empty())
            continue;
        const Mode mode = static_cast<Mode>(slot);
        WriteSummary(summary, mode, 0, static_cast<int>(allCpu[slot].size()), allGpu[slot], allCpu[slot],
                     renderer.ExpectedDraws(mode));
    }
    frames.close();
    summary.close();

    auto notes = OpenFile(output / "run_info.txt");
    const auto& adapter = renderer.adapterName();
    const int utf8Length = WideCharToMultiByte(CP_UTF8, 0, adapter.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string utf8Adapter(static_cast<size_t>(utf8Length), '\0');
    if (utf8Length > 0)
    {
        WideCharToMultiByte(CP_UTF8, 0, adapter.c_str(), -1, utf8Adapter.data(), utf8Length, nullptr, nullptr);
        utf8Adapter.pop_back();
    }
    notes << "mode=" << (smoke ? "smoke" : "benchmark") << '\n'
          << "driver_requested=" << (warp ? "WARP" : "hardware") << '\n'
          << "adapter=" << utf8Adapter << '\n'
          << "api=D3D11 feature level 11_0\n"
          << "resolution=1920x1080\nmsaa=1\npresent=excluded\n"
          << "background_objects=" << renderer.backgroundCount() << '\n'
          << "cpu_submit=steady_clock_wall_time_of_RenderScene\n"
          << "sequence=";
    for (size_t i = 0; i < sequence.size(); ++i)
        notes << (i == 0 ? "" : ",") << Condition(sequence[i]);
    notes << '\n'
          << "warmup_frames_per_round=" << plan.warmup << '\n'
          << "measured_frames_per_round=" << plan.frames << '\n'
          << "summary_repeat_0=pooled_condition_samples\n"
          << "status=complete\n";
    notes.close();
}
