# InvitationScene 줌 애니메이션 정리

이 문서는 `InvitationScene.cpp`에서 적을 클릭했을 때 `selectImage`가 어떻게 확대되어 그려지는지, 그리고 `LerpInt`, `LerpRect`, `EaseOutCubic`, `zoomSrcRt`, `zoomStartRt`, `zoomEndRt`가 각각 어떤 역할을 하는지 정리한 내용이다.

현재 코드 기준으로 실제 렌더링에 쓰이는 핵심 흐름은 다음과 같다.

```text
적 버튼 클릭
-> selectedIndex 설정
-> state = Opening
-> Update()에서 zoomT 증가
-> Render()에서 LerpRect()로 currentDest 계산
-> Renderer::DrawImage()가 currentDest 영역에 selectImage를 그림
```

## 변수별 정리

### `selectedIndex`

```cpp
int selectedIndex = -1;
```

현재 선택된 적의 번호를 저장한다.

- `-1`: 아직 선택된 적이 없음
- `0`, `1`, `2`: 해당 번호의 적이 선택됨

`Render()`에서는 `selectedIndex`가 0 이상일 때만 줌 이미지를 그린다.

```cpp
if (selectedIndex >= 0)
{
    RECT currentDest = LerpRect(
        zoomStartRt[selectedIndex],
        zoomEndRt[selectedIndex],
        zoomT
    );

    Renderer::DrawImage(hDC, selectImage, currentDest);
}
```

### `elapsedTime`

```cpp
float elapsedTime = 0.0f;
```

줌 애니메이션이 시작된 뒤 흐른 시간을 저장한다.

적 버튼을 클릭하면 다시 0으로 초기화된다.

```cpp
elapsedTime = 0.0f;
```

`Update()`에서 매 프레임 `deltaTime`만큼 증가한다.

```cpp
elapsedTime += deltaTime;
```

### `duration`

```cpp
float duration = 0.6f;
```

줌 애니메이션이 완료되는 데 걸리는 전체 시간이다.

현재 값은 `0.6초`다.

### `zoomT`

```cpp
float zoomT = 0.0f;
```

줌 애니메이션의 진행률이다.

```cpp
zoomT = Clamp01(elapsedTime / duration);
```

의미는 다음과 같다.

| `zoomT` | 의미 |
|---:|---|
| `0.0` | 시작 위치 |
| `0.5` | 시간상 절반 진행 |
| `1.0` | 도착 위치 |

`Clamp01()`을 거치기 때문에 `zoomT`는 항상 `0.0`에서 `1.0` 사이 값으로 제한된다.

### `selectRt`

```cpp
RECT selectRt[3]{};
```

적 버튼의 클릭 판정 영역이다.

예를 들어 0번 적은 다음 영역을 클릭했는지 검사한다.

```cpp
selectRt[0] = {819, 192, 906, 269};
selectEnemy[0]->SetRect(selectRt[0]);
```

중요한 점은 `selectRt`가 이미지를 그리는 영역은 아니라는 것이다.

`selectRt`는 마우스 클릭용이고, 실제 줌 이미지가 그려지는 영역은 `zoomStartRt`, `zoomEndRt`, `currentDest`다.

### `zoomSrcRt`

```cpp
RECT zoomSrcRt[3]{};
```

원래 의도상 `selectImage`에서 잘라낼 원본 이미지 영역으로 볼 수 있다.

예를 들어 0번 적은 다음 영역이다.

```cpp
zoomSrcRt[0] = {778, 160, 948, 300};
```

하지만 현재 `Render()`에서는 `zoomSrcRt`가 직접 사용되지 않는다.

현재 실제 출력 코드는 이것이다.

```cpp
Renderer::DrawImage(hDC, selectImage, currentDest);
```

이 함수는 `selectImage` 전체를 `currentDest` 크기에 맞춰 그린다.

아래 코드는 주석 처리되어 있다.

```cpp
// Renderer::DrawImageClip(hDC, selectImage, zoomStartRt[selectedIndex], currentDest);
```

따라서 현재 코드 기준으로 `zoomSrcRt`는 `zoomStartRt`의 초기값을 넣어주는 용도로만 쓰인다.

```cpp
zoomStartRt[0] = zoomSrcRt[0];
```

만약 `DrawImageClip()`을 사용한다면 `zoomSrcRt`는 원본 이미지에서 어느 부분을 잘라서 확대할지 결정하는 역할을 한다.

### `zoomStartRt`

```cpp
RECT zoomStartRt[3]{};
```

줌 애니메이션의 시작 사각형이다.

```cpp
zoomStartRt[0] = zoomSrcRt[0];
```

`zoomT`가 `0.0`일 때 `currentDest`는 거의 `zoomStartRt`와 같다.

즉, 이미지가 처음 나타나는 위치와 크기를 결정한다.

### `zoomEndRt`

```cpp
RECT zoomEndRt[3]{};
```

줌 애니메이션의 도착 사각형이다.

예를 들어 0번 적은 `selectStageRt`까지 확대된다.

```cpp
selectStageRt = {286, 358, 1069, 640};
zoomEndRt[0] = selectStageRt;
```

1번, 2번 적은 각각 별도의 도착 영역을 가진다.

```cpp
zoomEndRt[1] = {735, 330, 990, 595};
zoomEndRt[2] = {720, 105, 1005, 340};
```

`zoomT`가 `1.0`이 되면 `currentDest`는 `zoomEndRt[selectedIndex]`와 같아진다.

### `currentDest`

```cpp
RECT currentDest = LerpRect(
    zoomStartRt[selectedIndex],
    zoomEndRt[selectedIndex],
    zoomT
);
```

`currentDest`는 매 프레임 실제로 이미지를 그릴 목적지 사각형이다.

`currentDest`가 바뀌기 때문에 화면에서는 이미지가 이동하고 확대되는 것처럼 보인다.

`Renderer::DrawImage()`는 이 사각형을 기준으로 이미지를 그린다.

```cpp
Renderer::DrawImage(hDC, selectImage, currentDest);
```

## 함수별 정리

### 1. `OnMouseUp()` - 줌 시작점을 만드는 함수

```cpp
void InvitationScene::OnMouseUp(int x, int y)
{
    uiManager.OnLButtonUp(x, y);

    for (int i = 0; i < 3; ++i)
    {
        if (selectEnemy[i] != nullptr && selectEnemy[i]->ConsumeClick())
        {
            selectedIndex = i;
            elapsedTime = 0.0f;
            zoomT = 0.0f;
            state = ExpantState::Opening;
            return;
        }
    }
}
```

적 버튼 클릭이 확정되면 여기서 애니메이션 준비를 한다.

역할은 네 가지다.

| 코드 | 의미 |
|---|---|
| `selectedIndex = i` | 몇 번 적을 확대할지 저장 |
| `elapsedTime = 0.0f` | 애니메이션 시간을 처음으로 되돌림 |
| `zoomT = 0.0f` | 진행률을 시작 상태로 되돌림 |
| `state = Opening` | `Update()`와 `Render()`에서 줌 연출이 동작하게 함 |

즉, 실제 이동 계산은 하지 않고 “이제 줌 애니메이션을 시작하라”는 상태만 만든다.

### 2. `Update()` - 시간으로 진행률을 만드는 함수

```cpp
void InvitationScene::Update(DeltaTime deltaTime)
{
    if (state != ExpantState::Opening)
        return;

    elapsedTime += deltaTime;

    zoomT = Clamp01(elapsedTime / duration);
}
```

`Update()`는 애니메이션의 현재 진행률 `zoomT`를 계산한다.

`state`가 `Opening`이 아니면 아무것도 하지 않는다.

```cpp
if (state != ExpantState::Opening)
    return;
```

`Opening` 상태라면 흐른 시간을 누적한다.

```cpp
elapsedTime += deltaTime;
```

그리고 전체 시간 `duration`으로 나누어 진행률을 만든다.

```cpp
zoomT = Clamp01(elapsedTime / duration);
```

예를 들어 `duration`이 `0.6초`일 때:

| `elapsedTime` | 계산 | `zoomT` |
|---:|---|---:|
| `0.0` | `0.0 / 0.6` | `0.0` |
| `0.3` | `0.3 / 0.6` | `0.5` |
| `0.6` | `0.6 / 0.6` | `1.0` |
| `0.8` | `0.8 / 0.6` | `1.0`으로 고정 |

여기서 `zoomT`는 아직 단순한 시간 진행률이다.

자연스러운 감속 처리는 `LerpRect()` 안의 `EaseOutCubic()`에서 한다.

### 3. `Clamp01()` - 진행률을 안전한 범위로 제한하는 함수

```cpp
float InvitationScene::Clamp01(float t)
{
    if (t < 0.0f)
        return 0.0f;
    if (t > 1.0f)
        return 1.0f;

    return t;
}
```

`Clamp01()`은 값을 `0.0`에서 `1.0` 사이로 고정한다.

보간에서 `t`는 진행률이기 때문에 보통 다음 의미를 가진다.

| `t` | 의미 |
|---:|---|
| `0.0` | 시작 |
| `0.5` | 중간 |
| `1.0` | 끝 |

`elapsedTime / duration` 값은 시간이 계속 흐르면 1보다 커질 수 있다.

그 상태로 보간하면 도착 지점을 지나쳐서 계산될 수 있으므로 `Clamp01()`로 막는다.

### 4. `EaseOutCubic()` - 초반 빠름, 후반 느림을 만드는 함수

```cpp
float InvitationScene::EaseOutCubic(float t)
{
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}
```

`EaseOutCubic()`은 진행률 `t`를 애니메이션용 진행률로 바꾼다.

공식은 다음과 같다.

```text
EaseOutCubic(t) = 1 - (1 - t)^3
```

그냥 `t`를 그대로 쓰면 움직임이 일정한 속도로 진행된다.

하지만 `EaseOutCubic()`을 쓰면 처음에는 빠르게 움직이고, 끝에 가까워질수록 천천히 멈춘다.

| 원래 `t` | `EaseOutCubic(t)` | 움직임 느낌 |
|---:|---:|---|
| `0.0` | `0.000` | 시작 |
| `0.25` | `0.578` | 초반에 빠르게 이동 |
| `0.5` | `0.875` | 이미 도착점에 많이 가까움 |
| `0.75` | `0.984` | 거의 도착 |
| `1.0` | `1.000` | 도착 |

그래서 화면에서는 확대가 처음에 빠르게 진행되고 끝에서 부드럽게 멈추는 느낌이 난다.

### 5. `LerpInt()` - 숫자 하나를 시작값에서 끝값으로 이동시키는 함수

```cpp
int InvitationScene::LerpInt(int start, int end, float t)
{
    return static_cast<int>(start + (end - start) * t);
}
```

`Lerp`는 보간이다.

시작값과 끝값 사이에서 현재 진행률에 맞는 값을 구한다.

공식은 다음과 같다.

```text
현재값 = 시작값 + (끝값 - 시작값) * 진행률
```

예를 들어 `start = 100`, `end = 200`, `t = 0.3`이면 다음과 같다.

```text
100 + (200 - 100) * 0.3
= 130
```

`InvitationScene`에서는 이 함수가 `RECT`의 네 좌표를 각각 계산하는 데 사용된다.

### 6. `LerpRect()` - 사각형 전체를 시작 영역에서 도착 영역으로 이동시키는 함수

```cpp
RECT InvitationScene::LerpRect(const RECT& start, const RECT& end, float t)
{
    t = Clamp01(t);
    t = EaseOutCubic(t);

    RECT result;
    result.left = LerpInt(start.left, end.left, t);
    result.right = LerpInt(start.right, end.right, t);
    result.top = LerpInt(start.top, end.top, t);
    result.bottom = LerpInt(start.bottom, end.bottom, t);

    return result;
}
```

`LerpRect()`는 `RECT` 하나를 통째로 보간한다.

`RECT`는 네 좌표로 이루어져 있다.

```cpp
left
 top
right
bottom
```

그래서 사각형 보간은 네 좌표를 각각 `LerpInt()`로 계산한다.

```cpp
result.left = LerpInt(start.left, end.left, t);
result.right = LerpInt(start.right, end.right, t);
result.top = LerpInt(start.top, end.top, t);
result.bottom = LerpInt(start.bottom, end.bottom, t);
```

여기서 중요한 순서는 다음과 같다.

```text
1. t를 0~1 사이로 제한한다.
2. EaseOutCubic()으로 자연스러운 감속 진행률로 바꾼다.
3. left, top, right, bottom을 각각 보간한다.
4. 현재 프레임에 그릴 currentDest를 반환한다.
```

결과적으로 `zoomStartRt`에서 `zoomEndRt`까지 위치와 크기가 동시에 변한다.

### 7. `Render()` - 계산된 사각형에 이미지를 그리는 함수

```cpp
void InvitationScene::Render(HDC hDC)
{
    Renderer::DrawImage(hDC, invitationBackground, backGroundRect);

    if (state == ExpantState::Expanded || state == ExpantState::Opening)
    {
        if (selectedIndex >= 0)
        {
            RECT currentDest = LerpRect(
                zoomStartRt[selectedIndex],
                zoomEndRt[selectedIndex],
                zoomT
            );
            Renderer::DrawImage(hDC, selectImage, currentDest);
        }
    }
}
```

`Render()`는 먼저 배경을 그린다.

```cpp
Renderer::DrawImage(hDC, invitationBackground, backGroundRect);
```

그 다음 줌 상태라면 현재 프레임의 목적지 사각형을 계산한다.

```cpp
RECT currentDest = LerpRect(
    zoomStartRt[selectedIndex],
    zoomEndRt[selectedIndex],
    zoomT
);
```

마지막으로 `selectImage`를 `currentDest` 영역에 맞춰 그린다.

```cpp
Renderer::DrawImage(hDC, selectImage, currentDest);
```

이때 `currentDest`가 매 프레임 달라진다.

- `left`, `top`이 변하면 이미지 위치가 이동한다.
- `right - left`가 변하면 이미지 너비가 바뀐다.
- `bottom - top`이 변하면 이미지 높이가 바뀐다.

그래서 화면에서는 이미지가 움직이면서 확대되는 것처럼 보인다.

### 8. `Renderer::DrawImage()` - 목적지 사각형 크기로 실제 출력하는 함수

`Renderer.cpp`의 `DrawImage()`는 `dest`를 받아 너비와 높이를 계산한다.

```cpp
int width = dest.right - dest.left;
int height = dest.bottom - dest.top;

image->Draw(hDC, dest.left, dest.top, width, height);
```

즉, `InvitationScene`에서 만든 `currentDest`가 최종 출력 위치와 크기를 결정한다.

`CImage::Draw()`는 이미지를 `dest.left`, `dest.top` 위치에 `width`, `height` 크기로 늘리거나 줄여서 그린다.

## 0번 적 클릭 예시

0번 적의 시작 영역과 도착 영역은 다음과 같다.

```cpp
zoomStartRt[0] = {778, 160, 948, 300};
zoomEndRt[0] = {286, 358, 1069, 640};
```

시작 사각형 크기:

```text
left   = 778
 top   = 160
right  = 948
bottom = 300
width  = 948 - 778 = 170
height = 300 - 160 = 140
```

도착 사각형 크기:

```text
left   = 286
 top   = 358
right  = 1069
bottom = 640
width  = 1069 - 286 = 783
height = 640 - 358 = 282
```

따라서 0번 적을 클릭하면 이미지는 대략 다음처럼 변한다.

```text
작은 영역 {778, 160, 948, 300}
-> 중간 영역 currentDest
-> 큰 영역 {286, 358, 1069, 640}
```

`EaseOutCubic()` 때문에 처음에는 빠르게 커지고, 끝에 가까워지면 천천히 멈춘다.

## `DrawImage()`와 `DrawImageClip()` 차이

현재 코드는 `DrawImage()`를 사용한다.

```cpp
Renderer::DrawImage(hDC, selectImage, currentDest);
```

이 방식은 `selectImage` 전체 이미지를 `currentDest`에 맞춰 그린다.

그래서 `zoomSrcRt`로 지정한 원본 일부 영역은 실제 출력에 반영되지 않는다.

만약 선택한 적 부분만 잘라서 확대하려면 `DrawImageClip()`을 써야 한다.

```cpp
Renderer::DrawImageClip(
    hDC,
    selectImage,
    zoomSrcRt[selectedIndex],
    currentDest
);
```

이 경우 역할은 이렇게 나뉜다.

| 값 | 역할 |
|---|---|
| `zoomSrcRt[selectedIndex]` | 원본 이미지에서 잘라낼 영역 |
| `currentDest` | 화면에 그릴 위치와 크기 |

즉, `DrawImage()`는 전체 이미지를 확대하고, `DrawImageClip()`은 원본 일부만 잘라서 확대한다.

## 전체 흐름 요약

```text
1. Enter()
   - selectRt로 클릭 영역 설정
   - zoomSrcRt, zoomStartRt, zoomEndRt로 줌 영역 설정

2. OnMouseUp()
   - 클릭된 적 번호를 selectedIndex에 저장
   - elapsedTime과 zoomT를 0으로 초기화
   - state를 Opening으로 변경

3. Update()
   - elapsedTime을 증가
   - elapsedTime / duration으로 zoomT 계산
   - Clamp01()로 0~1 범위 제한

4. Render()
   - LerpRect()로 현재 사각형 currentDest 계산
   - LerpRect() 내부에서 EaseOutCubic() 적용
   - Renderer::DrawImage()로 currentDest에 이미지 출력

5. 화면 결과
   - currentDest가 매 프레임 start에서 end로 변함
   - 위치 이동 + 크기 확대가 동시에 일어남
   - 초반 빠르고 후반 느린 줌 애니메이션처럼 보임
```

## 핵심 한 줄

`zoomT`는 시간 진행률, `EaseOutCubic()`은 움직임을 자연스럽게 만드는 진행률 변환, `LerpRect()`는 현재 프레임의 출력 사각형 계산, `Renderer::DrawImage()`는 그 사각형에 이미지를 실제로 그리는 역할을 한다.
