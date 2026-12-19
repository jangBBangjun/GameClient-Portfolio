# T.O.K.E.N. - 사건 시뮬레이션과 흔적 연출

Unity 6 기반 3D 추리 퍼즐 팀 프로젝트에서 가설 편집, 사건 경로 재생, 흔적 생성, 재시도 초기화의 구현 근거를 연결합니다. 전체 프로젝트와 맵·씬·프리팹·캡처는 공개 후보에서 제외했습니다.

형태: **Excerpt + 공동 구현 호출 관계**

## Codex 작업 관리와 자동화

[7일 고도화 매뉴얼](AIWorkflow/README.md)에서 역할 분담과 중단 기준을 설명합니다. [작업표](AIWorkflow/PLAN.md)와 [세션 재개 절차](AIWorkflow/SKILL.md)에서 선행 작업, 검사 ID, 다음 작업을 연결한 방법을 볼 수 있습니다.

## 플레이 흐름과 실제 호출

```mermaid
flowchart LR
    A[실제 키보드/마우스 입력] --> B[SUB InputManager]
    B --> C[ReconstructionSequenceEditor]
    C --> D[SUB CaseSimulationController Confirm/Run]
    D --> E[경로 재생]
    E --> F[SimulationEvidenceSpawner]
    F --> G[SUB AnswerData 판정]
    G --> H[SUB StageFlow 결과]
    H -->|R 또는 다시 편집| I[SimulationManager.ResetSimulation]
    I --> C
```

| 단계 | 공개 코드 | 기여 경계 |
| --- | --- | --- |
| 용의자/경로 편집 | [ReconstructionSystem](ReconstructionSystem/README.md) | 선택·commit 핵심 줄은 `jangBBangjun` |
| 보행/끌기 흔적 | [EvidenceSpawner](EvidenceSpawner/README.md) | 선택 구간은 `jangBBangjun` |
| 실행 초기화 | [SimulationLifecycle](SimulationLifecycle/README.md) | reset/결과 정리 구간은 `jangBBangjun` |
| Confirm/Run/판정/결과 | 원문 미수록, 위 flow로 관계만 표시 | `eGroul` 기반 + `jangBBangjun` 보강 혼합 |

`Sub_CaseSimulationController`, `Sub_StageAnswerData`, `Sub_JunStageFlow`는 줄 단위로 저자가 섞여 있습니다. 공동 구현을 장형준 단독 코드로 보이지 않도록 원문을 공개 후보에 넣지 않았습니다. `jangBBangjun`이 사용자 제공 계정 대응이라는 사실도 법적 권리 증명은 아닙니다.

## 검증 결과

첨부 증거의 Unity runtime input validation을 코드와 대조했습니다. 상세 조건은 [VERIFICATION_SUMMARY.md](evidence/VERIFICATION_SUMMARY.md)에 있습니다.

| 사례 | 관찰 | 판정 |
| --- | --- | --- |
| 객실 101 정상 가설 | `run=10`, required/suspect/clear 모두 true, 다음 사건 해금 | PASS |
| 잘못된 도구 | `run=5`, required false, clear false | PASS |
| 세 재생 단계 중간 reset | 실행·결과·경로·오디오·늦은 완료 제거, TOKEN 1회분 유지 | PASS |
| 객실 202 사후 운반 반례 | 최종 위치 Bed지만 자력 이동 0, required/clear false | PASS |
| 첫 자동 검증 실행 | Table 후보 Enter 확정 타이밍에서 중단 | FAIL |
| 동일 명령 재시도 | 세 사건 전체 완료 | PASS |
| 20-30초 영상 | 인코더/영상 산출물 없음 | SKIP |

48개 항목은 작업 계획이며 전체 테스트 완료로 집계하지 않았습니다. 위 네 사례만 실제 실행 근거가 있는 결과입니다.

## 기준 버전과 제약

- Unity `6000.3.24f1`
- branch `upgrade/week1`
- HEAD `a409235c8e8d5209b7a21c7f165757d332652a58`
- 현재 작업 트리의 `Sub_StageAnswerData.cs` 미커밋 변경은 발췌와 판정 근거에서 제외했습니다.
- 원시 로그와 캡처는 로컬 private 증거 묶음에 보존하고 공개 후보에는 요약만 넣었습니다.
