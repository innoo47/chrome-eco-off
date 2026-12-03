# chrome-eco-off

Windows 11에서 크롬(`chrome.exe`) 프로세스에 **효율성 모드(EcoQoS)** 가 켜지면 0.1초 안에 다시 꺼 주는 아주 작은 프로그램입니다.

- 실행 파일 크기 6KB, 설치 필요 없음
- 창 없이 백그라운드에서 동작, 직접 실행하면 "켜졌어요" 창으로 알려 줌
- 윈도우 시작 시 자동 실행을 프로그램 안에서 등록/해제 (관리자 권한 필요 없음)
- C 런타임 없이 동작, 자동 실행으로 켜졌을 때는 `kernel32.dll`만 사용
- 메모리를 실행 중에 새로 할당하지 않음 (고정 크기 배열만 사용)

## 다운로드

[Releases](https://github.com/innoo47/chrome-eco-off/releases/latest)에서 최신 `chrome-eco-off.exe`를 받을 수 있습니다.
버전별 변경 사항은 [CHANGELOG.md](CHANGELOG.md)에 정리되어 있습니다.

## 왜 만들었나

크롬은 Windows 11에서 백그라운드 탭 프로세스에 스스로 효율성 모드를 겁니다.
`powercfg /powerthrottling disable` 같은 윈도우 설정으로는 크롬이 직접 요청하는 효율성 모드가 막히지 않아서,
Process Lasso 같은 감시 프로그램 대신 이 기능 하나만 하는 가벼운 프로그램을 만들었습니다.

## 사용법

1. `chrome-eco-off.exe`를 원하는 폴더에 두고 실행하면 "켜졌어요" 창이 뜹니다.
2. 처음 실행할 때 **윈도우를 시작할 때 자동으로 켤지** 묻습니다. **예**를 누르면 등록되고, 그다음부터는 부팅할 때 창 없이 조용히 켜집니다.
3. 한 번 더 실행하면 종료할지 묻습니다. 종료하면 자동 실행도 해제할지 이어서 묻습니다.

> exe를 다른 폴더로 옮겼다면 옮긴 exe를 한 번 실행하세요. 자동 실행 경로를 새 위치로 바꿀지 묻습니다.

## 동작 방식

- 1초마다 실행 중인 `chrome.exe` 프로세스를 찾아 핸들을 열어 둡니다.
- 0.1초마다 열어 둔 프로세스에 대해
  - `SetProcessInformation(ProcessPowerThrottling)`으로 실행 속도 제한(EcoQoS)을 끄고,
  - 우선순위가 `IDLE`(효율성 모드가 거는 값)이면 `NORMAL`로 되돌립니다.
- 종료된 프로세스의 핸들은 바로 닫습니다.

**알림 창과 자동 실행**

- 자동 실행은 `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`에 `chrome-eco-off` 값으로 `"exe 경로" /autostart`를 등록합니다.
- `/autostart`로 켜지면 알림 없이 조용히 동작하고, 이때는 `user32.dll`·`advapi32.dll`을 아예 불러오지 않습니다.
- 직접 실행했을 때의 알림 창은 별도 스레드에서 띄우기 때문에, 창이 떠 있는 동안에도 효율성 모드 끄기는 바로 시작됩니다.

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
