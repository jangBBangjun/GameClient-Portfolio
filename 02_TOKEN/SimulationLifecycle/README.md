# 시뮬레이션 재시도 초기화

형태: **Excerpt** - reset과 결과 출력 정리 구간입니다.

## 문제

Approach, AfterAttack, Carry 어느 단계에서든 재시도를 누를 수 있습니다. 실행 coroutine만 멈추고 흔적·경로·결과·오디오·완료 callback을 남기면 다음 실행이 이전 상태에 오염됩니다.

## 구현 순서

[SimulationManager.Reset.cs.txt](excerpts/SimulationManager.Reset.cs.txt)은 원본 `ResetSimulation()` 205-232줄과 결과 UI/출력 정리 메서드 934-948줄을 제공합니다.

```mermaid
flowchart TD
    A[ResetSimulation] --> B[활성 coroutine 중지]
    B --> C[actor / phase / route 상태 초기화]
    C --> D[EvidenceSpawner cleanup]
    D --> E[result output 정리]
    E --> F[편집 가능한 상태]
```

SUB 결과 화면의 `ReeditFromResults()`는 reset을 호출하지만 공동 코드이므로 원문은 싣지 않았습니다.

## 검증

객실 101의 Approach/AfterAttack/Carry 각 단계에서 Space를 두 번 누른 뒤 R을 입력한 첨부 검증은 모두 다음을 관찰했습니다.

- `IsSimulating=False`
- `HasSimulationResults=False`
- `CompletedRun=null`
- route point 0
- audio 정지, clear되지 않음, 늦은 completion 없음
- TOKEN 소비는 1회분만 유지

세 사례는 PASS입니다. 원본 로그는 private 증거로 보존하고 요약만 공개합니다.

## 기여 경계

reset/cleanup 구간은 `jangBBangjun` 이력입니다. 결과 판정과 stage flow 전체는 혼합 기여이며 이 파일로 단독 구현을 주장하지 않습니다.
