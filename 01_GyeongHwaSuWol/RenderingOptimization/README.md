# Unity 디펜스 배경 Outline A/B

형태: **Measurement Case** - 직접 작성한 공개 가능 Outline shader 원문은 확인되지 않아 코드 사례가 아니라 측정·판단 사례로 정리합니다.

## 문제와 조건 통제

디펜스 코어 정면 고정 카메라에서 배경 석재 4종, 87개 material slot을 Unity Toon 재질로 맞추고 `SRPDefaultUnlit` Outline pass만 전환했습니다. 재질·texture·outline 폭·카메라를 고정했습니다.

| 항목 | Outline On | Outline Off | 해석 |
| --- | ---: | ---: | --- |
| Batches | 412 | 381 | 31 감소 |
| SetPass Calls | 184 | 125 | 59 감소 |
| 평균 GPU frame | 5.254 ms | 5.343 ms | Off가 더 빠르지 않음 |
| Frame Debugger 전체 event | 202 | 143 | pass 제거와 같은 방향 |

환경은 Unity Editor, RTX 3080 Ti, 1920×1080, 조건당 15초 warm-up 뒤 300프레임 × 3회입니다. 여섯 회차 평균 GPU 시간은 Off 5.237/5.456/5.336 ms, On 5.357/5.053/5.353 ms로 범위가 겹쳤고 양쪽 모두 약 60 FPS였습니다.

## 결론

확인된 결과는 **렌더링 제출 카운터 감소**입니다. GPU 평균은 개선되지 않았고 회차 범위도 겹치므로 FPS/GPU 성능 향상으로 단정하지 않습니다. Outline이 필요한 배경의 대안은 별도 [Direct3D 11 인스턴싱 데모](../../03_CPP_DirectX11/OutlineInstancing/README.md)에서 같은 이미지의 개별 제출/인스턴싱 제출로 분리해 확인했습니다.

## 근거 제한

이번 입력에는 포트폴리오 PDF의 요약과 화면은 있지만 PDF가 가리키는 `Rendering_Repeat_Summary.csv`, `Rendering_Preflight.txt` 원본은 포함되지 않았습니다. 따라서 위 값은 **PPT 기재값**으로 명시하며 새 원자료 재계산 결과로 주장하지 않습니다. 원본 PDF와 게임 캡처는 개인정보·팀 에셋을 포함할 수 있어 저장소에서 제외했습니다.
