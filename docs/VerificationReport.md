# 검증 보고서

기준일: 2026-12-19 (Asia/Seoul)

| 대상 | 판정 | 근거 | 구분 |
| --- | --- | --- | --- |
| 경화수월 원본 식별 | PASS | branch `Bbangjun`, HEAD `8f2da900…`, Unity 프로젝트 확인 | 신규 정적 확인 |
| 경화수월 Unity 재빌드 | SKIP | 원본 작업 트리가 광범위하게 수정되어 있고 안전한 전체 Unity 복제/재임포트는 이번 공개 후보 검수 범위 밖 | 신규 실행 |
| 경화수월 스킬/태그/편성/대화 | PASS | PDF의 Play Mode·관찰 결과와 커밋 코드 흐름 대조 | 기존 증거 |
| Unity Outline A/B | PASS | Batches 412→381, SetPass 184→125, GPU 평균 5.254→5.343 ms; GPU 회차 범위 겹침 | 기존 증거 |
| T.O.K.E.N. 원본 식별 | PASS | `upgrade/week1`, HEAD `a409235c…`, Unity `6000.3.24f1` | 신규 정적 확인 |
| T.O.K.E.N. 정상/무효/재시도/C05 | PASS | 첨부 런타임 입력 검증 로그와 코드/호출 흐름 대조 | 기존 증거 |
| T.O.K.E.N. 최초 실행 | FAIL | Table 후보 확정 타이밍에서 1회 중단; 동일 명령의 깨끗한 재시도 PASS | 기존 증거, 숨기지 않음 |
| T.O.K.E.N. 대표 영상 | SKIP | 첨부 환경에 인코더·영상 캡처 결과 없음 | 기존 증거 |
| DX11 첨부 full sweep | PASS | RTX 2060, 1920×1080, 규모/조건당 900프레임, `status=complete` | 기존 증거 |
| DX11 새 빌드 | PASS | VS2022 17.12, MSVC 19.42, Windows SDK 10.0.22621, Release | 신규 실행 |
| DX11 새 smoke | PASS | RTX 3080 Ti, 세 규모 preflight PASS, 기대 draw count 일치 | 신규 실행 |
| 라이브 패치 모델 새 실행 | PASS | Windows 빌드, landing 2/6→6/6, payload 96→24 MiB | 신규 실행 |
| README 상대 링크·금칙 파일·크기 | `tools/verify_repository.ps1` 결과 참조 | 커밋 직전 재실행 | 신규 자동 검사 |

`Excerpt`는 빌드 PASS로 표시하지 않습니다. 첨부된 기존 실측과 이번에 새로 만든 결과도 서로 대체하지 않습니다.
