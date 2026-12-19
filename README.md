# 장형준 - 게임 클라이언트 구현 포트폴리오

Unity 팀 프로젝트의 전체 저장소를 공개하지 않고, 제가 맡은 전투·상태·사건 재생 구현을 검토 가능한 단위로 발췌한 저장소입니다. 원본 프로젝트의 Git 이력과 첨부 실행 자료를 대조했고, 실행형 C++ 데모는 소스에서 다시 빌드해 검증했습니다.

> 현재 상태: **공개 GitHub 포트폴리오**. 2026-12-19 사용자 검수와 별도 공개 승인을 거쳐 public으로 전환했습니다. 라이선스는 권리 범위를 임의로 확대하지 않기 위해 추가하지 않았습니다.

## 30초 요약

| 사례 | 핵심 | 형태 | 검증 |
| --- | --- | --- | --- |
| [경화수월 스킬·피격](01_GyeongHwaSuWol/SkillSystem/README.md) | 데이터와 실행 책임 분리, 대상별 Once/Cooldown 중복 피격 제어 | Excerpt | Git 이력 + 기존 Play Mode 자료 |
| [경화수월 파티 태그](01_GyeongHwaSuWol/PartyTagSystem/README.md) | HP·스킬 쿨다운 종료 시각 저장/복원, 사망·전멸 분기 | Excerpt | Git 이력 + 기존 태그 실측 |
| [T.O.K.E.N. 사건 재생](02_TOKEN/README.md) | 가설 편집 → 경로 재생 → 흔적 생성 → 재시도 초기화 | Excerpt / 혼합 구현 경계 표기 | 런타임 입력 검증 자료 |
| [DX11 Outline 인스턴싱](03_CPP_DirectX11/OutlineInstancing/README.md) | 개별 Outline 제출을 `DrawIndexedInstanced` 한 번으로 통합 | Runnable Demo | RTX 2060 900프레임 실측 + 새 RTX 3080 Ti smoke |
| [Unity Outline A/B](01_GyeongHwaSuWol/RenderingOptimization/README.md) | GPU 향상이 아닌 Batches/SetPass 제출 카운터 변화 확인 | Measurement Case | 조건당 300프레임 × 3회 기존 자료 |
| [라이브 패치 가설 모델](04_TechnicalCaseStudies/LivePatchValidation/README.md) | 공식 공지의 증상을 일반화한 독립 C++17 모델 | Runnable Demo | 첨부 결과 + 새 Windows 실행 |

## 기술 스택

- Unity 6, C#, URP, Input System, ScriptableObject
- C++17, Direct3D 11, HLSL, GPU timestamp query, CMake/VS2022
- Git history/blame, SHA-256, PowerShell 기반 링크·기밀·출처 검증

## 프로젝트별 담당 범위

### 경화수월

클라이언트 프로그래밍 중 스킬 실행/피격, 파티 태그 상태 복원, 파티 편성, 대화 흐름을 담당한 것으로 Git author 이력을 확인했습니다. 저장소 계정 문자열은 법적 신원이나 공개 권리를 증명하지 않으므로, 이 저장소는 사용자 제공 대응 관계와 공개 승인에 의존합니다.

### T.O.K.E.N.

`JUN` 경로의 가설 편집, 흔적 생성, 시뮬레이션 초기화 핵심 구간은 `jangBBangjun` 작성 이력으로 확인했습니다. `SUB` 경로의 실행·판정·결과 흐름은 `eGroul` 기반 코드와 후속 보강이 섞인 공동 구현이므로 원문을 싣지 않고 호출 관계만 설명합니다.

## 자료를 읽는 기준

- **Excerpt**: 원본 메서드/클래스의 읽기용 발췌입니다. 단독 빌드 가능하다고 주장하지 않습니다.
- **Runnable Demo**: 이 저장소의 소스만으로 빌드·실행할 수 있습니다.
- **Measurement Case**: 첨부 실측을 해석한 사례입니다. 새 실행과 기존 실행을 구분합니다.
- Unity 원본 프로젝트, 구매 Asset, 팀 에셋, 씬/프리팹, 원시 로그, 개인정보는 포함하지 않습니다.
- 저장소에는 라이선스를 임의로 부여하지 않았습니다. 재사용·배포 권한은 별도 확인이 필요합니다.

## 검증 상태

- 전체 판정: [검증 보고서](docs/VerificationReport.md)
- 공개 출처 및 파일 매핑: [SOURCE_MAP.md](SOURCE_MAP.md)
- PPT 페이지 연결: [docs/PortfolioLinks.md](docs/PortfolioLinks.md)
- 로컬 검사: PowerShell에서 `./tools/verify_repository.ps1`

## AI 지원 범위

Unity 발췌는 원본 코드를 수정하지 않았습니다. README 구조화, 발췌 자동화, 검수 스크립트, CMake 보조 파일은 Codex가 작성했습니다. DX11 데모는 **Codex 지원 구현·장형준 실측**이며 장형준 단독 직접 작성으로 표현하지 않습니다. 라이브 패치 모델도 회사 내부 코드가 아닌 독립 검증 모델입니다.
