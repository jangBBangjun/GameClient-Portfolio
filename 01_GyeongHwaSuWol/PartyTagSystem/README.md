# 파티 태그와 전투 상태 복원

형태: **Excerpt** - 태그에 필요한 원본 메서드를 연결한 읽기용 발췌입니다.

## 문제

월드에 활성 캐릭터 한 명만 두고 태그할 때 기존 GameObject를 없애고 새 슬롯 캐릭터를 만들면, 인스턴스 안에 있던 HP와 스킬 쿨다운이 초기화됩니다. 사망한 슬롯으로 다시 교체하거나 전멸 뒤 계속 진행하는 경로도 차단해야 했습니다.

## 호출 흐름

```mermaid
sequenceDiagram
    participant Input as CharacterSelector
    participant Party as PartyManager
    participant Old as 현재 캐릭터
    participant New as 새 캐릭터
    Input->>Party: TagToSlot(index)
    Party->>Party: CanUseSlot / 동일 슬롯 검사
    Party->>Old: HP와 CooldownUntil 저장
    Party->>Old: 활성 인스턴스 제거
    Party->>New: 대상 슬롯 인스턴스 생성
    Party->>New: HP와 CooldownUntil 복원
    New-->>Party: OnDead 이벤트
    Party->>Party: 다음 생존 슬롯 또는 전멸 분기
```

- [CharacterSelector.cs.txt](excerpts/CharacterSelector.cs.txt): 숫자 입력을 0-3 슬롯 요청으로 변환합니다.
- [PartyManager.Tagging.cs.txt](excerpts/PartyManager.Tagging.cs.txt): `TagToSlot`, spawn/rebuild, 상태 저장·복원, 사망 자동 교체, 전멸 분기를 원본 순서로 발췌했습니다.
- [CharacterHealth.cs.txt](excerpts/CharacterHealth.cs.txt): `CurrentHP`, `IsDead`, `RestoreHP`, `OnDead`의 실제 계약입니다.
- 쿨다운 종료 시각 계약은 [BaseSkill.cs.txt](../SkillSystem/excerpts/BaseSkill.cs.txt)의 `CooldownUntil`/`RestoreCooldownUntil`에서 확인할 수 있습니다.

## 저장 단위

| 상태 | 키 | 저장값 |
| --- | --- | --- |
| 체력 | 슬롯 index | 현재 HP, 최대 HP |
| 사망 | 슬롯 index | `deadSlots` 포함 여부 |
| 스킬 쿨다운 | `CharacterData` → `SkillData` | 절대 게임 시각 `CooldownUntil` |

남은 시간 자체가 아니라 종료 시각을 저장하므로 비활성 슬롯에 있던 시간도 흐릅니다. 새 컴포넌트에서는 `readyAt - CooldownDuration`으로 `lastUsedTime`을 역산합니다.

## 예외와 경계

- 범위를 벗어난 슬롯, 미소유/미설정 캐릭터, 이미 사망한 슬롯, 현재 슬롯은 태그하지 않습니다.
- `CharacterHealth`가 없으면 쿨다운은 저장할 수 있지만 HP 저장/복원은 건너뜁니다.
- 현재 캐릭터 사망 시 `FindFirstUsableSlotIndex()`가 첫 생존 슬롯을 선택합니다. 생존 슬롯이 없거나 index를 찾지 못하면 실패 UI로 분기합니다.
- 편성 변경은 태그와 별도 경계이며 [UIFramework](../UIFramework/README.md)의 `ApplyParty`에서 들어옵니다.

## 검증

첨부 포트폴리오의 기존 Play Mode 결과는 슬롯 `1→2→1` 복귀 HP `50→50`, 복귀 전후 쿨다운 종료 시각 `23.142초`, 사망 뒤 생존 슬롯 자동 교체 3회와 네 번째 슬롯 사망 후 실패 화면입니다. 이번 공개 후보에서는 원본 씬을 새로 실행하지 않았고, 해당 수치를 기존 증거로만 표기합니다.

원본 `PartyManager` 작업 파일에는 기준 `HEAD`보다 2줄의 미커밋 변경이 있으므로 발췌는 커밋 `8f2da900…`에 고정했습니다.
