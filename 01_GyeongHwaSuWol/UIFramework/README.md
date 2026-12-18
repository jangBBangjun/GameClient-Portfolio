# 파티 편성 UI와 CharacterStation 프리뷰

형태: **Excerpt** - UI prefab, scene, 캐릭터 모델은 제외하고 자작 코드만 제공합니다.

## 문제와 판단

캐릭터를 둘러보거나 슬롯을 교환할 때마다 실제 전투 파티를 즉시 바꾸면 취소가 불가능하고 활성 캐릭터도 불필요하게 재생성됩니다. 따라서 UI의 `currentParty`를 편집 초안으로 사용하고 Apply를 명시적 커밋 지점으로 두었습니다.

```mermaid
flowchart LR
    A[OpenUI] --> B[PartyManager에서 초안 구성]
    B --> C[슬롯 선택/캐릭터 선택]
    C --> D[ModelManager 프리뷰]
    D --> C
    C --> E[ApplyParty]
    E --> F[PartyManager.ApplyParty]
    F --> G[실제 활성 캐릭터 재구성]
```

## 구현

- [PartyFormationUI.cs.txt](excerpts/PartyFormationUI.cs.txt): `BuildCurrentParty`, 선택/교환, `CompactParty`, `ApplyParty`를 포함한 전체 클래스입니다.
- [GameManager.cs.txt](excerpts/GameManager.cs.txt): `CharacterStation`을 Additive로 한 번 로드하고 main camera의 culling mask에서 전용 layer를 제외합니다.
- [ModelManager.cs.txt](excerpts/ModelManager.cs.txt): 단일 모델/파티 모델을 생성하고 슬롯 focus와 overview 카메라 위치를 전환합니다.
- 실제 적용 대상인 `PartyManager.ApplyParty`는 [태그 발췌](../PartyTagSystem/excerpts/PartyManager.Tagging.cs.txt)의 의존 관계로 설명하며, 대형 클래스 전체를 중복 수록하지 않았습니다.

## 경계와 예외

- `OpenUI()`에서 초안을 다시 만들기 때문에 이전에 Apply하지 않은 편집은 실제 파티에 남지 않습니다.
- `ApplyParty()`는 `PartyManager`를 찾은 뒤에만 compact/apply/close를 실행합니다. 관리자를 찾지 못하면 닫지 않습니다.
- Additive scene이 로드되어도 `ModelManager.Instance`가 생성될 때까지 기다립니다. 전용 layer가 없으면 경고 후 카메라 격리를 수행하지 않습니다.
- 프리뷰는 RenderTexture·scene·prefab 설정에 의존하며 이 저장소만으로 재현되지 않습니다.

## 검증

기존 관찰 자료는 Apply 전 실제 슬롯 순서가 유지되고 Apply 뒤 두 슬롯의 실제 순서가 교환되는 것을 확인했습니다. 새 Unity 실행은 SKIP입니다. 코드에는 원본과 구분되는 수정이 없습니다.
