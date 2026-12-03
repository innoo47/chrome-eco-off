# 변경 이력

이 프로젝트의 버전별 변경 사항입니다. 형식은 [Keep a Changelog](https://keepachangelog.com/ko/1.1.0/)를 따릅니다.

## [1.2.0] - 2026-12-03

### 개선
- 메시지 창용 `user32.dll`을 두 번째 실행 때만 불러오도록 변경 (지연 로딩). 평소에는 `kernel32.dll`만 사용해서 상주 메모리가 줄었습니다.

### 추가
- Windows용 빌드 스크립트 `build.bat`
- `/Brepro` 옵션으로 같은 소스에서는 항상 같은 exe가 나오는 재현 가능한 빌드
- README, 변경 이력 문서

## [1.1.0] - 2026-12-03

### 개선
- 효율성 모드 해제 간격을 2초에서 **0.1초**로 단축
- 찾아 둔 크롬 프로세스의 핸들을 열어 두고 재사용. 새 크롬 프로세스 검색은 1초마다만 수행해서, 간격을 줄여도 CPU 사용량은 그대로입니다.
- 종료된 크롬 프로세스의 핸들은 바로 닫아 핸들이 쌓이지 않도록 처리

## [1.0.0] - 2026-12-03

### 추가
- 첫 버전: 2초마다 `chrome.exe` 프로세스를 찾아 효율성 모드(EcoQoS)를 끄고, 우선순위가 `IDLE`이면 `NORMAL`로 되돌림
- 창 없이 백그라운드에서 동작, 한 번 더 실행하면 종료 여부를 묻는 기능
- 헤더/SDK 없이 `clang` + `lld-link`로 빌드하는 3KB 실행 파일

[1.2.0]: https://github.com/innoo47/chrome-eco-off/compare/v1.1.0...v1.2.0
[1.1.0]: https://github.com/innoo47/chrome-eco-off/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/innoo47/chrome-eco-off/releases/tag/v1.0.0
