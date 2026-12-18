# Outline A/B v2 - C++ / Direct3D 11

형태: **Runnable Demo**

경화수월의 배경 Outline 제어를 외부 asset 없는 절차적 장면에서 재현한 별도 데모입니다. Unity 본편 코드나 수치가 아니며, **Codex 지원 구현·장형준 실측**입니다.

## 비교 대상

같은 mesh, instance buffer, camera, outline shell에서 배경 Outline 제출 방식만 바꿉니다.

| 배경 프롭 | Off | On / 개별 제출 | On / 인스턴싱 |
| ---: | ---: | ---: | ---: |
| 36 | 4 draws | 40 draws | 5 draws |
| 144 | 4 draws | 148 draws | 5 draws |
| 576 | 4 draws | 580 draws | 5 draws |

공통 4회는 바닥 1, 전경 opaque 1, 배경 opaque instanced 1, 전경 outline 1입니다. 인스턴싱 경로는 배경 shell을 `DrawIndexedInstanced(indexCount, count, ..., firstInstance)` 한 번으로 제출합니다.

## 코드 연결

- [Renderer.cpp](src/Renderer.cpp): grid 구성, 개별/인스턴싱 분기, draw count 집계
- [Benchmark.cpp](src/Benchmark.cpp): 픽셀 preflight, GPU timestamp, CPU submit wall time, CSV 기록
- [OutlineAB.hlsl](shaders/OutlineAB.hlsl): opaque/outline vertex path와 shell 확장
- [CMakeLists.txt](CMakeLists.txt): Windows D3D11 Release 빌드

```mermaid
flowchart LR
    A[동일 grid/instance buffer] --> B{OutlineMode}
    B -->|Off| C[배경 shell 생략]
    B -->|Individual| D[프롭마다 DrawIndexedInstanced count=1]
    B -->|Instanced| E[한 번에 count=N]
    C --> F[픽셀/드로우/timestamp 기록]
    D --> F
    E --> F
```

## 측정 전 preflight

각 규모에서 다음 세 조건을 먼저 검사하고 하나라도 실패하면 benchmark를 시작하지 않습니다.

1. Off 반복 캡처 차이 0픽셀
2. Off와 On 차이 1픽셀 이상
3. Individual On과 Instanced On 차이 0픽셀

첨부 RTX 2060 결과는 세 규모 모두 PASS입니다. `off_vs_on_changed_pixels`는 93,448 / 180,879 / 313,430이며 두 On 경로 차이는 모두 0입니다.

## 첨부 full sweep - RTX 2060

1920×1080 offscreen, D3D11 feature level 11_0, MSAA 1, Present 제외, 회차당 warm-up 120프레임 뒤 300프레임, 조건별 총 900 유효 GPU sample입니다. 모든 `run_info.txt`가 `status=complete`입니다.

| 프롭 | On → Instanced draws | CPU submit 중앙값 | GPU 중앙값 | GPU P95 |
| ---: | ---: | ---: | ---: | ---: |
| 36 | 40 → 5 | 0.4 → 0.2 µs | 0.040960 → 0.040960 ms | 0.042432 → 0.042368 ms |
| 144 | 148 → 5 | 1.1 → 0.2 µs | 0.031520 → 0.031392 ms | 0.032672 → 0.032448 ms |
| 576 | 580 → 5 | 3.6 → 0.2 µs | 0.042592 → 0.042496 ms | 0.063840 → 0.043008 ms |

원본 요약은 [evidence/attached_rtx2060](evidence/attached_rtx2060/)에 있습니다. CPU submit은 `RenderScene` 호출의 wall time이며 전체 게임 CPU frame이나 동기화 없는 순수 driver 비용과 같지 않습니다. GPU 일반 성능 향상을 단정하지 않습니다.

## 이번 새 빌드와 smoke

2026-12-19에 VS2022 17.12 / MSVC 19.42 / Windows SDK 10.0.22621로 Release 빌드했습니다. 새로 빌드한 실행 파일로 RTX 3080 Ti에서 세 규모 smoke를 실행했고 preflight, 기대 draw count, GPU query 유효 sample이 모두 PASS였습니다.

[새 smoke 결과](evidence/new_smoke_rtx3080ti/)는 회차당 3프레임뿐이므로 성능 비교 근거로 사용하지 않고 빌드·동작 검사로만 봅니다. exe, build cache, BMP는 커밋하지 않습니다.

## 재현

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
./build/Release/OutlineAB.exe --sweep --smoke --out ./outline_smoke_new
```

full sweep은 `--smoke`를 빼고 기존에 없는 output directory를 지정합니다. 기본 hardware device 생성이 실패하면 `--warp`를 쓸 수 있지만 hardware 실측과 구분해야 합니다.

## 제약

절차적 정육면체와 고정 직교 카메라의 제출 경로 실험입니다. Unity URP의 전체 renderer, material batching, shader variant, gameplay frame을 재현하지 않습니다. 첨부 실측의 GPU는 RTX 2060이고 이번 smoke의 GPU는 RTX 3080 Ti이므로 두 시간값을 직접 비교하지 않습니다.
