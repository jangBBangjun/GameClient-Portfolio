#pragma once

#include <filesystem>

class Renderer;

struct BenchmarkPlan
{
    int warmup = 120;
    int frames = 300;
};

void RunBenchmark(Renderer& renderer, const std::filesystem::path& output,
                  const BenchmarkPlan& plan, bool warp, bool smoke, bool compareInstancing = false);
