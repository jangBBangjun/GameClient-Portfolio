# T.O.K.E.N. 실행 검증 요약

기존 증거 수집일: 2026-12-17. 이 문서는 원시 로그를 공개하지 않고 입력·기대·관찰·판정만 옮깁니다.

| ID | 입력 | 기대 | 관찰 | 판정 |
| --- | --- | --- | --- | --- |
| NORMAL-101 | WineBottle / Table / 피해자 자력 이동 / Shower 운반, C 후 Space | required/suspect/clear true, 다음 사건 해금 | `run=10`, `walked=2.795`, `carried=4.214`, `final=Shower`, 모두 true | PASS |
| INVALID-TOOL | 정상 경로에서 무기만 Knife | 도구 모순, clear false | `run=5`, required false, suspect true, clear false | PASS |
| RETRY-APPROACH | Approach 중 Space×2 후 R | 실행/흔적/결과/오디오 제거 | 모든 lifecycle 단언 false/null/0, 늦은 완료 없음 | PASS |
| RETRY-AFTER | AfterAttack 중 Space×2 후 R | 동일 | 동일 | PASS |
| RETRY-CARRY | Carry 중 Space×2 후 R | 동일 | 동일 | PASS |
| C05-202 | 정답 용의자, 자력 이동 없이 Bed 운반 | final Bed여도 required/clear false | `run=15`, `walked=0.000`, `carried=9.035`, `final=Bed` | PASS |
| FIRST-RUN | 동일 Unity 자동 검증 명령 첫 실행 | Table 후보 commit | `InvalidOperationException`으로 중단 | FAIL |
| RETRY-RUN | 깨끗한 동일 명령 재시도 | 세 사건 완료 | runtime validation finished PASS | PASS |
| VIDEO | 20-30초 대표 영상 | 영상 파일 | 인코더/기존 영상 산출물 없음 | SKIP |

자동 검증은 Unity Input System의 keyboard/mouse state event를 서로 다른 player frame에 보냈습니다. GUI 자동화의 키보드 주입 실패는 게임 실패가 아니라 도구 계층 제한으로 분리해 SKIP했습니다.
