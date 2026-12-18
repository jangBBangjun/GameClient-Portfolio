# 결과 구분

| 경로 | 환경 | 용도 |
| --- | --- | --- |
| `results/` | 첨부 Linux x86_64 / GCC 14.2.0 `-O2` | 포트폴리오 기존 실측, 정책당 15회 |
| `evidence/new_windows/` | 2026-12-19 Windows / MSVC 19.42 Release | 이번 새 실행, 정책당 15회 |

두 결과 모두 landing은 legacy 2/6, revalidate 6/6이며 payload peak는 preload/demand/prefetch 각각 96/24/24 MiB입니다. timing은 환경 종속이므로 서로 직접 비교하지 않습니다.
