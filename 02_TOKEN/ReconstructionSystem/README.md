# 가설 선택과 경로 후보 확정

형태: **Excerpt** - 원본 클래스 전체가 아니라 담당이 확인된 메서드 두 개를 완전한 메서드 단위로 제공합니다.

## 문제와 구현

용의자 선택은 기존 route를 지우지 않고 선택 상태와 확인 상태만 갱신해야 했고, 노드 입력은 미리보기 후보를 실제 route data와 marker로 함께 commit해야 했습니다.

- [ReconstructionSequenceEditor.SelectionAndCommit.cs.txt](excerpts/ReconstructionSequenceEditor.SelectionAndCommit.cs.txt)
  - `SelectSuspect(int)` 원본 239-255줄 전체
  - `CommitCandidate()` 원본 831-854줄 전체

`SelectSuspect`는 index 범위와 null 후보를 검사한 뒤 편집 준비, 선택 용의자 반영, 기존 confirm 무효화, 상태 문구 갱신 순서로 동작합니다. `CommitCandidate`는 현재 편집 mode로 victim/suspect actor를 결정하고, append 후보면 runtime marker와 route point를 같은 index에 연결합니다.

## 의존성

`SuspectData`, `ReconstructionRoute`, `ReconstructionNode`, `ReconstructionRouteMarker`, `ReconstructionRoutePointData`, status UI가 원본 프로젝트에 있습니다. 발췌에는 이 팀/프로젝트 의존성을 복제하지 않았으므로 단독 컴파일되지 않습니다.

## 검증과 기여

두 구간의 Git blame은 `jangBBangjun`, 최초 구현 family `9e31d94`와 후속 `528d001`로 확인했습니다. 첨부 runtime validation에서 실제 mouse node click + Enter가 해당 `CommitCandidate` stack을 통과했습니다. 최초 실행의 Table 후보 확정 타이밍 실패도 함께 기록하며, 메서드가 항상 성공한다고 주장하지 않습니다.
