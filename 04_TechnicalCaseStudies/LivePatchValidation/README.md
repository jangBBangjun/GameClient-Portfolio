# 라이브 패치 가설 검증 - 독립 C++17 모델

형태: **Runnable Demo / Technical Case Study**

공식 공지에서 관찰한 증상을 작은 상태 모델과 합성 파일 I/O로 재현했습니다. KOG/Nexon의 실제 코드, 내부 자료, 게임 resource, 실제 적용 성능이 아닙니다.

## 사례 A - 발판 파괴와 착지 재검증

[엘소드 2026-12-17 공식 수정/개선 사항](https://elsword.nexon.com/Community/Free/View?n4ArticleSN=5123105)의 “패턴과 동시에 발판이 파괴될 경우 보스가 지형 아래로 이동” 문제에서 출발했습니다.

`demo.cpp`는 계획 전, 계획 후, 착지 확정과 같은 tick 직전, 확정 직후, fallback 없음, 정상 상태 여섯 가지를 비교합니다. 기존 모델은 계획 시점 지지만 보고, 재검증 모델은 commit과 다음 tick의 지지를 다시 확인합니다.

| 정책 | 통과 |
| --- | ---: |
| 기존 | 2/6 |
| 착지 재검증 | 6/6 |

통과 조건은 기대 상태 일치, 지지 여부 true, 높이 0 이상입니다. 물리 적분, network, 실제 collision mesh와 frame 순서는 모델에 없습니다.

## 사례 B - 선적재와 제한 cache

[GrandChase 공식 Steam 뉴스](https://steamcommunity.com/app/985810/allnews#:~:text=Memory%20Usage%20Improvements)의 저메모리 환경 freeze와 시작 시 선적재 축소 설명에서 출발했습니다.

합성 asset 12개 × 8 MiB, 방문 순서 `0→1→2→3→4→5→0`, 정책당 15회입니다.

| 정책 | 보유 payload peak | 첨부 Linux startup / transition / first / repeat 중앙값 |
| --- | ---: | --- |
| 시작 시 전부 적재 | 96 MiB | 16.18 / <0.01 / <0.01 / <0.01 ms |
| 필요 시 적재 + LRU 3 | 24 MiB | <0.01 / <0.01 / 1.03 / 0.89 ms |
| 전환 중 1개 선적재 + LRU 3 | 24 MiB | <0.01 / 0.89 / <0.01 / 1.06 ms |

payload 합계는 process RSS나 OS cache가 아닙니다. 첨부 timing은 Linux x86_64/GCC 14.2.0이며 실제 게임 frame time이 아닙니다.

## 코드와 결과

- [demo.cpp](demo.cpp): 착지 상태 모델, 96 MiB 합성 fixture, LRU 정책, timing 출력
- [summarize.py](summarize.py): 행 수/통과 수/정책별 trial 수를 assert하고 중앙값 집계
- [results](results/): 첨부 Linux 결과. `python summarize.py`로 다시 검산 가능
- [evidence/new_windows](evidence/new_windows/): 이번 Windows 새 빌드 실행 결과
- [CMakeLists.txt](CMakeLists.txt): 공개 후보에서 추가한 Codex 작성 build 보조 파일이며 과거 구현 증거가 아닙니다.

## Windows 재현

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
New-Item -ItemType Directory -Path run/results
./build/Release/live_patch_demo.exe landing | Set-Content -Encoding utf8 run/results/landing.csv
./build/Release/live_patch_demo.exe loading run/fixture_local | Set-Content -Encoding utf8 run/results/loading.csv
```

`loading`은 지정한 새 directory에 96 MiB 합성 파일을 만듭니다. 기존 결과를 덮어쓰지 말고 새 경로를 사용합니다.

## 이번 검증

2026-12-19 Windows/VS2022 Release에서 두 mode를 새로 실행했습니다. landing 2/6→6/6과 payload 96→24 MiB는 다시 PASS했습니다. Windows timing은 첨부 Linux 값보다 컸으며 OS·compiler·storage 조건이 다르므로 별도 결과로 보존하고 수치 대체에 사용하지 않습니다.

## 권리와 표현 경계

공식 공지는 문제 인식의 출처일 뿐 해결 코드의 출처가 아닙니다. 이 데모는 패치 원리를 검토하기 위한 독립 모델이며 회사 적용·내부 구현·실서비스 실측으로 표현하지 않습니다. 저장소에는 라이선스를 임의로 부여하지 않았습니다.
