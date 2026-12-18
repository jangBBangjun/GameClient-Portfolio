# 경로 재생 중 흔적 생성

형태: **Excerpt** - 보행/끌기 trail과 cleanup의 담당 구간입니다.

## 설계

```mermaid
flowchart LR
    A[BeginTrail] --> B[trail type/position 초기화]
    B --> C[UpdateTrail]
    C --> D{이동 거리 충분?}
    D -->|예| E[segment 방향 계산]
    E --> F[SpawnDragMarksForSegment]
    F --> G[생성 object 추적]
    H[ResetSimulation] --> I[ClearSpawnedEvidence]
    I --> G
```

[SimulationEvidenceSpawner.Trails.cs.txt](excerpts/SimulationEvidenceSpawner.Trails.cs.txt)은 원본 376-443줄의 `BeginTrail`, segment 생성, `UpdateTrail`과 464-477줄의 `ClearSpawnedEvidence`를 포함합니다. 선택한 각 메서드는 중간을 자르지 않았고, 클래스의 무관한 영역만 명시적으로 생략했습니다.

## 판단과 예외

- trail type이 `None`이면 시작하지 않습니다.
- 이전 위치와 현재 위치의 거리가 간격 기준보다 작으면 새 mark를 만들지 않습니다.
- segment의 이동 방향으로 회전시키고 일정 간격을 순회해 mark를 배치합니다.
- cleanup은 추적한 runtime object를 파괴하고 collection/active state를 초기화합니다.

prefab, material, map 좌표와 팀 asset은 포함하지 않았습니다. 따라서 시각 결과를 이 저장소만으로 재생할 수는 없습니다.

## 검증과 기여

해당 구간은 `jangBBangjun` 이력(`9e31d94`, `528d001`, `0ecd301`)으로 확인했습니다. 객실 101의 Table 부근 혈흔·이동/샤워실 흔적과 세 단계 중간 reset 후 흔적 제거는 첨부 캡처/로그의 기존 결과입니다. 캡처는 팀 에셋이 포함되어 공개 후보에서 제외했습니다.
