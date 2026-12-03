# chrome-eco-off

Windows 11에서 크롬(`chrome.exe`) 프로세스에 **효율성 모드(EcoQoS)** 가 켜지면 0.1초 안에 다시 꺼 주는 아주 작은 프로그램입니다.

- 실행 파일 크기 3KB, 설치 필요 없음
- 창 없이 백그라운드에서 동작
- C 런타임 없이 `kernel32.dll`만 사용
- 메모리를 실행 중에 새로 할당하지 않음 (고정 크기 배열만 사용)

## 다운로드

[Releases](https://github.com/innoo47/chrome-eco-off/releases/latest)에서 최신 `chrome-eco-off.exe`를 받을 수 있습니다.
버전별 변경 사항은 [CHANGELOG.md](CHANGELOG.md)에 정리되어 있습니다.

## 왜 만들었나

크롬은 Windows 11에서 백그라운드 탭 프로세스에 스스로 효율성 모드를 겁니다.
`powercfg /powerthrottling disable` 같은 윈도우 설정으로는 크롬이 직접 요청하는 효율성 모드가 막히지 않아서,
Process Lasso 같은 감시 프로그램 대신 이 기능 하나만 하는 가벼운 프로그램을 만들었습니다.

## 사용법

1. `chrome-eco-off.exe`를 원하는 폴더에 두고 실행합니다. (아무 창도 뜨지 않는 것이 정상)
2. 한 번 더 실행하면 종료할지 묻습니다.
3. 부팅할 때 자동 실행하려면 `Win + R` → `shell:startup` 폴더에 바로가기를 넣습니다.

## 동작 방식

- 1초마다 실행 중인 `chrome.exe` 프로세스를 찾아 핸들을 열어 둡니다.
- 0.1초마다 열어 둔 프로세스에 대해
  - `SetProcessInformation(ProcessPowerThrottling)`으로 실행 속도 제한(EcoQoS)을 끄고,
  - 우선순위가 `IDLE`(효율성 모드가 거는 값)이면 `NORMAL`로 되돌립니다.
- 종료된 프로세스의 핸들은 바로 닫습니다.

## 빌드

헤더나 Windows SDK 없이 `clang` + `lld-link`만으로 빌드합니다.

**Linux / WSL / macOS**
```sh
./build.sh
```

**Windows** (`winget install LLVM.LLVM`으로 LLVM 설치 후)
```bat
build.bat
```

`/Brepro` 옵션으로 같은 소스에서는 항상 같은 exe가 나옵니다.

## 알려진 한계

- 서명이 없는 실행 파일이라 처음 실행할 때 Windows SmartScreen 경고가 뜰 수 있습니다.
- 크롬 프로세스가 256개를 넘으면 넘는 만큼은 처리하지 않습니다.
