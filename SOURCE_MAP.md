# 공개 Source Map

절대 경로와 private remote는 제거했습니다. `Git author`는 커밋 메타데이터이며 법적 신원·저작권·공개 권리의 독립 증명이 아닙니다.

| 사례 | 원본 식별자 | 원본 상대 경로 / 줄 | 공개 후보 | Git author / 기여 | 권리·변경 | 검증 |
| --- | --- | --- | --- | --- | --- | --- |
| 스킬 데이터·실행 | `ProjectD-O-release`, `Bbangjun`, `8f2da900…` | `.../Skill/SkillData.cs` 1-64, `BaseSkill.cs` 1-34, `TestBasicSkillActive.cs` 1-487 | [SkillSystem/excerpts](01_GyeongHwaSuWol/SkillSystem/excerpts/) | `jangBBangjun`; 계정-사용자 대응은 사용자 제공 | LF 정규화 외 코드 변경 없음. 공개 권한 확인 필요 | Git history 확인, 새 Unity 빌드 SKIP |
| 대상별 피격 | 동일 | `.../Data/Damager.cs` 1-106, `Idamageable.cs` 1-27 | [Damager.cs.txt](01_GyeongHwaSuWol/SkillSystem/excerpts/Damager.cs.txt) | `jangBBangjun` | 현재 작업본 변경은 제외하고 HEAD 고정 | 기존 Play Mode 자료 PASS |
| 파티 태그 상태 | 동일 | `PartyManager.cs` 1-84, 171-203, 280-365, 372-466, 572-605, 879-885 | [PartyManager.Tagging.cs.txt](01_GyeongHwaSuWol/PartyTagSystem/excerpts/PartyManager.Tagging.cs.txt) | `jangBBangjun` | 명시적 구간 발췌. 현재 작업본 +2줄 제외 | 기존 태그 실측 PASS |
| 편성 적용 경계 | 동일 | `PartyFormationUI.cs` 1-507, `ModelManager.cs` 1-끝, `GameManager.cs` 1-끝 | [UIFramework/excerpts](01_GyeongHwaSuWol/UIFramework/excerpts/) | `jangBBangjun` | 코드 변경 없음. 팀 UI/씬 에셋 제외 | 기존 Apply 관찰 PASS |
| 대화 분기 | 동일 | `DialogueData.cs`, `DialogueRunner.cs`, `DialogueChoiceButton.cs` 전체 | [DialogueSystem/excerpts](01_GyeongHwaSuWol/DialogueSystem/excerpts/) | `jangBBangjun` | 코드 변경 없음. 대화 asset 제외 | 기존 3선택지 관찰 PASS |
| Unity Outline A/B | 첨부 포트폴리오 PDF SHA-256 `FF7251C4…AC9B` | PDF 4, 13쪽 | [RenderingOptimization](01_GyeongHwaSuWol/RenderingOptimization/README.md) | 장형준 실측 표기 | PDF/스크린샷 미포함, 수치만 인용 | 기존 자료 PASS, GPU 개선 주장 안 함 |
| T.O.K.E.N. 가설 편집 | `Token`, `upgrade/week1`, `a409235c…a58` | `ReconstructionSequenceEditor.cs` 239-255, 831-854 | [Reconstruction excerpt](02_TOKEN/ReconstructionSystem/excerpts/ReconstructionSequenceEditor.SelectionAndCommit.cs.txt) | 해당 줄 `jangBBangjun` | 메서드 전체 발췌, 나머지 생략 명시 | hash/history PASS |
| T.O.K.E.N. 흔적 | 동일 | `SimulationEvidenceSpawner.cs` 376-443, 464-477 | [Evidence excerpt](02_TOKEN/EvidenceSpawner/excerpts/SimulationEvidenceSpawner.Trails.cs.txt) | 해당 줄 `jangBBangjun` | 메서드 구간 발췌 | 기존 런타임 PASS |
| T.O.K.E.N. 초기화 | 동일 | `SimulationManager.cs` 205-232, 934-948 | [Lifecycle excerpt](02_TOKEN/SimulationLifecycle/excerpts/SimulationManager.Reset.cs.txt) | 해당 줄 `jangBBangjun` | 메서드 구간 발췌 | 기존 세 단계 reset PASS |
| T.O.K.E.N. 연결/판정 | 동일 | `SUB`의 Controller/AnswerData/StageFlow | [호출 흐름 문서](02_TOKEN/README.md) | `eGroul` 기반 + `jangBBangjun` 보강 혼합 | 미승인 공동 코드 원문 제외 | 기존 런타임 PASS |
| DX11 인스턴싱 | 첨부 ZIP SHA-256 `DAEB2D89…F27D` | `src`, `shaders`, `CMakeLists.txt` | [OutlineInstancing](03_CPP_DirectX11/OutlineInstancing/) | Codex 지원 구현, 장형준 실측 | README 갱신; exe/BMP/frames 제외 | 새 VS2022 build + smoke PASS |
| 라이브 패치 독립 모델 | 첨부 ZIP SHA-256 `ADF6AB75…970D` | `demo.cpp`, `summarize.py`, `results` | [LivePatchValidation](04_TechnicalCaseStudies/LivePatchValidation/) | 독립 C++ 모델, 회사 코드 아님 | 공개용 CMake 추가(Codex), 기존/새 결과 분리 | 새 Windows build/run PASS |

세부 절대경로, source blob/hash, 작업 트리 상태는 저장소 밖의 private `provenance.csv`에 보관합니다.
