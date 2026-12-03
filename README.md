<div align="center">

# 🍃 chrome-eco-off

**Google Chrome 효율성 모드를 꺼 주는 프로그램**

[![Release](https://img.shields.io/github/v/release/innoo47/chrome-eco-off?label=%EC%B5%9C%EC%8B%A0%20%EB%B2%84%EC%A0%84&color=2ea44f)](https://github.com/innoo47/chrome-eco-off/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/innoo47/chrome-eco-off/total?label=%EB%8B%A4%EC%9A%B4%EB%A1%9C%EB%93%9C)](https://github.com/innoo47/chrome-eco-off/releases)
![Platform](https://img.shields.io/badge/Windows-11-0078D4?logo=windows&logoColor=white)
![Size](https://img.shields.io/badge/exe-6KB-blueviolet)
![Language](https://img.shields.io/badge/C-no%20CRT-555?logo=c)

[**⬇️ chrome-eco-off.exe 다운로드**](https://github.com/innoo47/chrome-eco-off/releases/latest/download/chrome-eco-off.exe)

Windows 전용 · 설치 없음 · 창 없음 · 관리자 권한 필요 없음

</div>

---

## 🤔 이런 분께 추천해요

작업 관리자에서 크롬 옆에 **초록 잎 아이콘(효율성 모드)** 이 보이나요?
다른 탭으로 돌아갈 때 버벅이거나, 틀어 둔 음악·영상이 가끔 끊긴다면 이 프로그램이 도움이 될 거예요.

| 실행 전 | 실행 후 |
|:---:|:---:|
| ![실행 전: 크롬 프로세스에 효율성 모드가 켜져 있음](docs/images/before.png) | ![실행 후: 크롬 프로세스의 효율성 모드가 모두 꺼짐](docs/images/after.png) |
| 크롬 프로세스 일부에 `효율성 모드` 🍃 | 모든 크롬 프로세스에서 사라졌어요 |

<br>

## ✨ 특징

- ⚡ **빨라요**: 크롬이 효율성 모드를 다시 켜도 0.1초 안에 꺼요.
- 🪶 **가벼워요**: exe는 6KB, 실행 중 메모리는 약 1.5MB, CPU 사용률은 0~0.1%예요. (작업 관리자 기준)
- 🔕 **조용해요**: 창도 트레이 아이콘도 없이 뒤에서 조용히 일해요.
- 🚀 **자동으로 켜져요**: 처음 실행할 때 클릭 한 번이면 윈도우를 켤 때마다 알아서 실행돼요.
- 🧹 **깔끔해요**: 설치가 필요 없고, 레지스트리에는 자동 실행 값 하나만 남겨요. 해제하면 그것도 지워요.

<br>

## 🚀 사용법

1. [최신 릴리스](https://github.com/innoo47/chrome-eco-off/releases/latest)에서 `chrome-eco-off.exe`를 받아 원하는 폴더에 두세요.
2. 실행하면 **"켜졌어요"** 창이 떠요.
3. 처음 실행할 때 나오는 **"윈도우를 시작할 때 자동으로 켤까요?"** 에서 **예**를 누르면, 다음부터는 부팅할 때 알림 없이 조용히 켜져요.

> [!NOTE]
> 서명이 없는 프로그램이라 처음 실행할 때 **Windows의 PC 보호(SmartScreen)** 창이 뜰 수 있어요.
> **추가 정보 → 실행**을 누르면 돼요. 소스 코드는 [`chrome-eco-off.c`](chrome-eco-off.c) 파일 하나가 전부라서 직접 확인해 볼 수도 있어요.

### 🛑 끄고 싶을 때

exe를 **한 번 더 실행**하면 종료할지 물어봐요. 종료하면 자동 실행도 해제할지 이어서 물어봐요.

### 📁 exe를 다른 폴더로 옮겼다면

옮긴 exe를 한 번 실행해 주세요. 자동 실행 경로를 새 위치로 바꿀지 물어봐요.

<br>

## 💡 왜 만들었나요?

### 🐌 크롬의 효율성 모드, 뭐가 문제일까요?

Windows 11에는 프로세스를 **저전력 코어와 낮은 클럭**으로 돌리고 **우선순위를 가장 낮게** 내리는 효율성 모드(EcoQoS)가 있어요.
크롬은 화면에 보이지 않는 탭에 이 효율성 모드를 **스스로** 걸어요.
노트북 배터리를 아끼려는 기능이지만, 그 대신 이런 일이 생길 수 있어요.

- 🐢 **탭으로 돌아올 때 버벅여요**: 느리게 돌던 탭이 다시 속도를 내기까지 화면이 늦게 따라와요.
- 🎧 **백그라운드 음악·영상·방송이 끊겨요**: 게임처럼 CPU를 많이 쓰는 작업과 겹치면, 우선순위가 가장 낮은 크롬 탭이 뒤로 밀려요.
- ⏳ **안 보이는 곳의 작업이 느려져요**: 다른 탭에서 하던 업로드, 웹 앱 알림, 채팅이 늦어져요.
- 🔌 **데스크톱에는 아낄 배터리가 없어요**: 전원이 연결된 PC에서는 얻는 것 없이 성능만 잃어요.

### 🚫 윈도우 설정으로는 막을 수 없어요

`powercfg /powerthrottling disable`로 크롬을 예외로 지정해도, **크롬이 직접 요청하는 효율성 모드는 막히지 않아서** 잎 아이콘이 그대로 남아요.
Process Lasso 같은 프로세스 관리 프로그램으로는 끌 수 있지만, 이 기능 하나 때문에 큰 프로그램을 항상 띄워 둬야 해요.

### ✅ 그래서 chrome-eco-off는 이렇게 해결했어요

크롬이 효율성 모드를 켜면 바로 되돌려요.
0.1초마다 모든 크롬 프로세스를 확인해서 효율성 모드를 끄고 우선순위를 보통으로 돌려놓기 때문에,
**안 보이는 탭도 보이는 탭과 똑같은 성능으로** 돌아가요.
그러면서도 프로그램 자체는 **6KB, 메모리 약 1.5MB**라서 PC에 부담을 주지 않아요.

<br>

## ⚙️ 동작 원리

<details>
<summary>펼쳐 보기</summary>

- 1초마다 실행 중인 `chrome.exe` 프로세스를 찾아 핸들을 열어 둬요.
- 0.1초마다 열어 둔 프로세스에 대해
  - `SetProcessInformation(ProcessPowerThrottling)`으로 실행 속도 제한(EcoQoS)을 끄고,
  - 우선순위가 `IDLE`(효율성 모드가 거는 값)이면 `NORMAL`로 되돌려요.
- 종료된 크롬 프로세스의 핸들은 바로 닫고, 실행 중에 메모리를 새로 할당하지 않아요. (고정 크기 배열만 사용)

**자동 실행**

- `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`에 `chrome-eco-off` 값으로 `"exe 경로" /autostart`를 등록해요. 현재 사용자 영역이라 관리자 권한이 필요 없어요.
- `/autostart`로 켜지면 알림 없이 동작하고, 이때는 `user32.dll`·`advapi32.dll`을 불러오지 않아서 `kernel32.dll`만으로 상주해요.
- 직접 실행했을 때의 알림 창은 별도 스레드에서 띄워요. 그래서 창이 떠 있는 동안에도 효율성 모드 끄기는 바로 시작돼요.

</details>

<br>

## ⚠️ 알려진 한계

- 크롬(`chrome.exe`)만 대상이에요. Edge, Whale 같은 다른 브라우저는 처리하지 않아요.
- 크롬 프로세스가 256개를 넘으면 넘는 만큼은 처리하지 않아요.
- 효율성 모드는 배터리를 아끼려는 기능이라, 노트북에서는 배터리 사용 시간이 조금 줄어들 수 있어요.

<br>

## 📝 변경 이력

버전별 변경 사항은 [CHANGELOG.md](CHANGELOG.md)에 정리해 뒀어요.
