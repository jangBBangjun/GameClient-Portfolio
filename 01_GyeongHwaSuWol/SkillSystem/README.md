# 스킬 실행과 대상별 피격 규칙

형태: **Excerpt** - Unity 프로젝트 의존성이 있는 읽기용 원본 발췌이며 단독 빌드 대상이 아닙니다.

## 문제

투사체·범위·근접·타기팅·콤보마다 발동 조건과 쿨다운 처리를 반복하면 스킬이 늘 때 공통 규칙도 함께 늘어납니다. 지속 판정에서는 같은 대상에 매 프레임 피해가 들어가는 문제도 분리해서 다뤄야 했습니다.

## 판단과 설계

```mermaid
flowchart LR
    A[SkillData] --> B[BaseSkill.CanExecute / Execute]
    B --> C[TestBasicSkillActive.OnExecute]
    C --> D[효과 생성 또는 ComboRoutine]
    D --> E[Damager.Init]
    E --> F{HitPolicy}
    F -->|Once| G[HashSet 대상 중복 차단]
    F -->|Cooldown| H[대상별 마지막 시각 검사]
    G --> I[IDamageable.TakeDamage]
    H --> I
```

- [SkillData.cs.txt](excerpts/SkillData.cs.txt): 생성 방식, 콤보, 피해, 쿨다운, 수명 데이터를 보관합니다.
- [BaseSkill.cs.txt](excerpts/BaseSkill.cs.txt): `CanExecute` → `StartCooldown` → `OnExecute` 순서를 고정합니다.
- [TestBasicSkillActive.cs.txt](excerpts/TestBasicSkillActive.cs.txt): 투사체/범위/근접/타기팅/즉시 효과와 콤보를 실제로 생성합니다.
- [CastingEffect.cs.txt](excerpts/CastingEffect.cs.txt): 캐스팅 완료를 실행 버전에 연결합니다.
- [DamageData.cs.txt](excerpts/DamageData.cs.txt): 공격자, 공격 타입, 피해량, 방향을 전달합니다.
- [Damager.cs.txt](excerpts/Damager.cs.txt): 대상별 `Once`/`Cooldown` 정책을 적용하고 같은 팀/자기 자신을 거릅니다.
- [Idamageable.cs.txt](excerpts/Idamageable.cs.txt): 실제 피격 인터페이스와 collider→대상 해석 경계를 보여줍니다.

## 구현 경계와 예외

- `BaseSkill.Execute()`는 `data == null` 또는 쿨다운 중일 때 조용히 반환합니다.
- 콤보도 각 `SkillData`를 `ExecuteSingleForce`에 넘기므로 효과 생성 경로를 재사용합니다.
- `Damager`의 `Once`는 `HashSet<IDamageable>`, `Cooldown`은 `Dictionary<IDamageable,float>`로 대상별 상태를 분리합니다.
- `IDamageable` 해석은 부모 컴포넌트를 기준으로 하며, `DefenseEnemy` 우선 처리는 원본의 실제 특례입니다.
- `TestBasicSkillActive`는 프레젠테이션 전방 피해 보정 등 프로젝트 고유 보강도 포함합니다. 이를 일반화된 엔진 기능으로 포장하지 않습니다.

## 검증

기존 Play Mode 자료에서 투사체의 두 번 피격과 3단 콤보의 세 효과를 확인했습니다. 이번 작업에서는 원본 Unity 씬을 재실행하지 않았으므로 새 Unity 실행 결과로 주장하지 않습니다. Git 이력상 공개 후보 파일은 기준 SHA의 `jangBBangjun` 작성 이력과 연결됩니다.

재현하려면 원본 프로젝트에서 `SkillData` asset과 effect prefab, animation event, `CharacterHealth`/적 대상, collider/layer 구성이 필요합니다. 이 비공개 의존성은 저장소에 포함하지 않았습니다.

## 기여와 AI

코드는 원본 `HEAD`에서 LF로 정규화해 옮겼고 로직을 수정하지 않았습니다. Codex는 파일 선별과 문서화를 지원했습니다. 계정 문자열만으로 법적 저작권과 공개 권리가 확정되지는 않습니다.
