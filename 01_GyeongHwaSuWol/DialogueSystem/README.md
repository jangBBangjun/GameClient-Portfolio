# 데이터 기반 대화 분기

형태: **Excerpt** - 코드 전체는 제공하지만 Unity UI/prefab과 실제 대화 asset이 필요한 읽기용 사례입니다.

## 문제와 설계

선택지마다 별도 이동 코드를 작성하지 않고, 노드와 선택지 데이터가 다음 node ID를 소유하게 했습니다.

```mermaid
flowchart LR
    A[DialogueData.StartNodeId] --> B[DialogueRunner.ShowNode]
    B --> C{선택지 존재?}
    C -->|아니오| D[Advance → NextNodeId]
    C -->|예| E[DialogueChoiceButton]
    E --> F[SelectChoice]
    F --> G{NextNodeId 비었나?}
    G -->|예| H[StopDialogue]
    G -->|아니오| B
```

- [DialogueData.cs.txt](excerpts/DialogueData.cs.txt): node/choice 데이터와 `TryGetNode` 검색입니다.
- [DialogueRunner.cs.txt](excerpts/DialogueRunner.cs.txt): 노드 표시, typewriter, 진행, 선택, 종료 흐름입니다.
- [DialogueChoiceButton.cs.txt](excerpts/DialogueChoiceButton.cs.txt): 선택지 텍스트와 callback binding입니다.

## 실제 예외 처리

- null data는 경고 후 시작하지 않습니다.
- 존재하지 않는 node ID는 경고 후 대화를 종료합니다.
- null choice는 무시하고, 비어 있는 `NextNodeId`는 종료로 해석합니다.
- 중복 node ID 검증, 그래프 cycle 탐지, localization key 검증은 이 코드에 없습니다. 있다고 설명하지 않습니다.

## 검증과 제약

Village의 기존 실행 자료에서 선택지 3개가 각각 예상 종료 노드로 이동한 결과를 확인했습니다. 실제 `Village.asset`과 UI prefab은 팀 데이터이므로 제외했습니다. 새 Unity 실행은 SKIP이며, 코드는 기준 커밋에서 변경 없이 발췌했습니다.
