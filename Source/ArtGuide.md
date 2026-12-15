# Tower Defense · 그래픽과 애니메이션

이 프로젝트에는 UE 5.7.4에서 생성한 언리얼 에셋 49개와 FBX 원본 20개가 함께 들어 있습니다. 압축을 새 영문 경로에 풀고 TowerDefense.uproject를 여세요. 콘텐츠 브라우저에서 에셋을 바로 확인할 수 있도록 시작할 때 FBX를 자동으로 가져오거나 저장하던 동작을 제거했습니다.

| 위치 | 언리얼 에셋 | 내용 |
| --- | --- | --- |
| Content/Characters | 5 | SK_Sprout, SK_Dash, SK_Guard, SK_Crown, 공유 스켈레톤 SK_Sprout_Skeleton |
| Content/Animations | 6 | A_Hop, A_Sprint, A_Stomp, A_RoyalMarch, A_Idle, A_Hit |
| Content/Towers | 6 | 씨앗, 베리, 서리, 번개, 독꿀 타워 및 공용 받침대 |
| Content/Environment | 4 | 블록, 전나무, 입구, 캠프 |
| Content/Materials | 28 | 색상별 MI_Paint 머티리얼 인스턴스 |

## 에디터에서 확인하기

- 콘텐츠 브라우저에서 Characters의 SK_Sprout과 Animations의 A_Hop을 열어 메시와 애니메이션을 확인하세요. 시작 맵은 빈 Entry 레벨로, Play를 누르면 보드가 만들어집니다.
- 이전 빌드에서 나타난 Asset Check 메시지는 블루프린트 검사기 등록 전에 자동 저장이 진행되면서 발생했습니다. 에셋 검사 기능은 그대로 유지됩니다.
- FBX 원본은 파일 탐색기에서 확인할 수 있습니다. 이번 버전에서는 메시 14개의 FBX에 스무딩 그룹을 보완했습니다. 기존 .uasset은 유지했으므로 전체를 다시 가져올 필요가 없습니다.
- 직접 수정한 FBX를 반영할 때만 해당 에셋에서 Reimport를 사용하세요. 기존 파일을 편집했다면 별도로 백업하세요.
- 메시 또는 애니메이션 파일을 잃어버린 경우에는 에셋 검색 완료 후 Play를 종료하고 출력 로그에서 TD.ImportArt를 실행할 수 있습니다. 저장된 모델과 클립을 덮어쓰지 않습니다. 스켈레톤과 머티리얼은 원본 ZIP에서 복구하는 것이 좋습니다.
- 기존 테스트 폴더의 Saved, Intermediate, DerivedDataCache는 이식하지 않아도 됩니다.

## 검증

에디터 모듈의 컴파일과 링크, 패키지 참조 및 파일 수, FBX 메시의 정점·노멀·스킨과 스무딩 그룹을 확인했습니다. 수정본의 에디터 플레이와 에셋 검사 재실행은 제작 환경에서 확인하지 못했습니다.