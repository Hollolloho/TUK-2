# No_4.cpp 작업 인계 문서

## 작업 위치

- 작업 폴더: `C:\Users\sksks\Desktop\대학\2-2\컴그`
- 주 소스 파일: `No_4.cpp`
- 콘솔 기반 C++ 보드/짝 맞추기 프로그램이다.
- 현재 쉘 환경에서는 `cl`, `g++`, `clang++`, `MSBuild`를 찾지 못했으므로 실제 빌드 검증은 하지 못했다.

## 사용자가 만들려는 프로그램

1. 가로와 세로 크기를 입력받아 보드를 만든다.
2. 가로와 세로는 각각 3~6 범위다.
3. 전체 보드의 약 절반만 알파벳 칸으로 사용한다.
4. 서로 다른 소문자를 각각 두 개씩 무작위 위치에 배치한다.
5. 나머지 칸은 빈칸이며 내부 값으로 `'*'`를 사용한다.
6. 사용자가 좌표 두 개를 순서대로 열어 같은 알파벳이면 `CORRECT`로 유지한다.
7. 서로 다르거나 한쪽이 빈칸이면 두 칸을 2초 동안 보여준 뒤 다시 닫는다.
8. `h`는 전체 알파벳 위치를 2초 동안 보여주는 힌트, `r`은 리셋, `q`는 종료다.
9. 홀수 크기 보드에는 특별한 `ODD` 알파벳 한 칸과 `JOKER` 한 칸을 두려 한다.
10. JOKER를 첫 번째 선택으로 발견하면 JOKER와 ODD를 곧바로 정답 처리하여 공개하려 한다.

## 사용자가 선호하는 구현 스타일

- 좌표와 명령 입력을 지나치게 복잡하게 파싱하지 않기를 원한다.
- 보드 크기가 최대 6이므로 좌표는 한 자리 숫자로 간주한다.
- 명령 입력은 `char` 하나를 먼저 받고, 그 문자가 숫자이면 `x`로 변환한 뒤 `cin >> y`로 두 번째 좌표를 읽는 방식을 사용한다.
- 사용자 입력 예: `4 4`, `h`, `r`, `q`.
- 반복되는 입력 스트림 정리는 전역 함수로 묶기를 원한다.

## 현재 적용된 주요 설계

### 보드와 좌표

```cpp
std::vector<std::pair<int, int>> pos;
std::vector<std::vector<char>> board;
std::vector<std::vector<STATUS>> check;
```

- `pos`에는 `{y, x}` 순서로 모든 보드 좌표를 넣은 뒤 `std::shuffle()`한다.
- 같은 난수 좌표가 중복되는 문제를 피하기 위해 무작위 좌표를 반복 생성하지 않고 전체 좌표를 섞는다.
- `board`는 다음 형태로 실제 원소까지 생성한다.

```cpp
board.assign(axis_Y, std::vector<char>(axis_X, '*'));
```

- `reserve()`는 용량만 확보하고 `size()`를 늘리지 않으므로 `board[y][x]` 접근 전에는 `assign()`, `resize()` 또는 실제 `push_back()`이 필요하다.
- 2차원 벡터 접근 순서는 `board[y][x]`다.

### 일반 알파벳 배치

- `cell`은 현재 생성자에서 `(x * y) / 2`로 계산한다.
- 실제 일반 알파벳 종류 수는 `cell / 2`, 즉 대략 전체 칸의 1/4이다.
- 알파벳 하나를 두 좌표에 배치하므로 전체 칸의 약 절반을 차지한다.

### 입력 스트림 정리

현재 전역 함수:

```cpp
void Clear_Input()
{
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}
```

- 숫자 변환 실패 시 스트림 상태를 복구하고 현재 줄을 버린다.
- 정상 입력 뒤에도 남은 문자를 버린다.
- 현재 방식에서는 `4 4abc`를 `4 4`로 처리한 뒤 `abc`를 버린다. 뒤쪽 문자를 오류로 엄격히 판정하지는 않는다.
- 잘못된 문자 입력 메시지는 기본적으로 `잘못된 입력입니다.`를 사용한다.

### 좌표 명령 입력

```cpp
char cmd;
cin >> cmd;
```

- `4 4` 입력 시 `cmd`가 첫 번째 `'4'`를 읽는다.
- `Input_Key()`에서 `x = cmd - '0'`으로 변환하고 `cin >> y`로 두 번째 `4`를 읽는다.
- 사용자 좌표는 1부터 시작하므로 범위 검사 후 `Open_Cell(x - 1, y - 1)`로 전달한다.

### 일반 선택 상태

현재 `Open_Cell()`은 이미 `OPEN` 또는 `CORRECT`인 칸의 재선택을 막는다.

```cpp
if (check[y][x] != CLOSED)
{
    return;
}
```

- 첫 번째 선택은 좌표를 `prev_X`, `prev_Y`에 저장하고 `OPEN`으로 만든다.
- 두 번째 선택은 먼저 `OPEN`으로 만든다.
- 두 칸 모두 알파벳이고 같은 경우 `CORRECT`로 만든다.
- 서로 다르거나 빈칸이 포함되면 보드를 출력하고 2초 대기한 뒤 두 칸을 `CLOSED`로 되돌린다.
- 이전에 발생했던 `CORRECT -> OPEN -> CLOSED` 문제를 막기 위해 `CLOSED`인 칸만 선택할 수 있게 했다.

## 현재 남아 있는 핵심 문제: ODD/JOKER 상태 혼합

현재 enum은 다음과 같다.

```cpp
enum STATUS
{
    OPEN,
    CLOSED,
    CORRECT,
    JOKER,
    ODD
};
```

현재 `check` 하나가 다음 두 역할을 동시에 맡고 있어 문제가 발생한다.

- 공개 상태: `OPEN`, `CLOSED`, `CORRECT`
- 칸 종류: `JOKER`, `ODD`

### 이 설계 때문에 발생하는 현재 오류

1. `Draw_board()`는 `OPEN`, `CORRECT`, `CLOSED`만 처리한다. `JOKER`와 `ODD` 상태인 칸은 어느 분기에서도 출력되지 않아 처음 보드에 `'*'`조차 그려지지 않는다.
2. `Open_Cell()`의 `check[y][x] != CLOSED` 검사 때문에 `JOKER`와 `ODD` 칸은 선택 자체가 차단된다.
3. 현재 JOKER 처리 코드에 대입이 아닌 비교가 들어 있다.

```cpp
check[y][x] == CORRECT;
check[i][j] == CORRECT;
```

값을 변경하려면 `=`여야 한다. 다만 아래의 상태 분리 방식으로 재설계하는 편이 더 좋다.
4. JOKER 처리 뒤 `return`하지 않으면 일반 첫 번째/두 번째 선택 처리에서 상태가 다시 덮어써질 수 있다.

## ODD/JOKER 권장 해결 방향

`STATUS`는 공개 상태만 보관한다.

```cpp
enum STATUS
{
    OPEN,
    CLOSED,
    CORRECT
};
```

칸의 실제 내용은 이미 `board`가 보관한다.

- 빈칸: `board[y][x] == '*'`
- 일반 알파벳: `board[y][x] == 'a'` 등의 소문자
- JOKER: `board[y][x] == '@'`

ODD의 위치는 클래스 멤버로 따로 저장한다.

```cpp
int odd_X;
int odd_Y;
```

또는 향후 특수 칸 종류가 더 늘어난다면 별도의 `CELL_TYPE` 2차원 벡터를 사용할 수 있다. 현재 요구사항에는 ODD 좌표 멤버 두 개가 더 단순하다.

홀수 보드 배치 시 `check`를 `ODD`나 `JOKER`로 변경하지 않는다. 모든 칸은 처음에 `CLOSED`여야 한다.

```cpp
odd_Y = pos[index].first;
odd_X = pos[index].second;

int joker_Y = pos[index + 1].first;
int joker_X = pos[index + 1].second;

board[odd_Y][odd_X] = oddAlphabet;
board[joker_Y][joker_X] = '@';
```

`Draw_board()`는 공개 상태만 검사하면 된다.

```cpp
if (check[y][x] == CLOSED)
{
    cout << " *";
}
else
{
    cout << ' ' << board[y][x];
}
```

이렇게 하면 JOKER와 ODD도 처음에는 정상적으로 `'*'`로 보인다.

`Open_Cell()`의 일반 첫 번째 선택 처리보다 앞에서 JOKER를 검사한다.

```cpp
if (first && board[y][x] == '@')
{
    check[y][x] = CORRECT;
    check[odd_Y][odd_X] = CORRECT;
    return;
}
```

- JOKER와 ODD가 동시에 공개된다.
- `first`는 `true`를 유지하므로 다음 입력은 다시 첫 번째 선택이 된다.
- 이미 `CORRECT`인 칸은 기존 `check[y][x] != CLOSED` 검사로 재선택되지 않는다.

## 홀수 보드 좌표 코드에서 추가로 확인할 부분

`pos`는 `{y, x}` 순서로 저장하지만 현재 홀수 처리 변수는 첫 번째 값을 X로 받고 두 번째 값을 Y로 받고 있다.

현재 형태:

```cpp
int oddfX = pos[i * 2].first;
int oddfY = pos[i * 2].second;
```

올바른 의미는 다음과 같다.

```cpp
int oddY = pos[i * 2].first;
int oddX = pos[i * 2].second;
```

JOKER 좌표도 같은 방식으로 고쳐야 한다. 현재처럼 X/Y를 반대로 사용하면 직사각형 보드에서 벡터 범위를 벗어날 수 있다.

## 그 외 확인된 사항

- `first`, `odd`, `even`은 현재 전역 변수다. 보드가 하나뿐이면 동작할 수 있지만 장기적으로는 `Board` 멤버로 옮기는 것이 안전하다.
- `uid(65, 122)`는 현재 사용되지 않는다. 또한 이 범위에는 영문자 사이의 특수문자도 포함된다.
- `Draw_board()`는 과거에 홀수 분기가 비어 있던 문제가 있었으며, 최신 코드는 공통 반복문 형태지만 ODD/JOKER 상태 때문에 특수 칸 출력이 빠진다.
- 리셋 시 `pos.clear()`, `board.clear()`, `first = true`, `Set_Cell()`을 수행한다. `Set_Cell()`의 `assign()`이 `board`와 `check`를 다시 초기화한다.
- C++ 코드 변경 전에는 사용자가 동시에 파일을 수정했을 수 있으므로 항상 최신 `No_4.cpp`를 다시 읽은 뒤 패치해야 한다.

## 다음 작업 권장 순서

1. `STATUS`에서 `JOKER`, `ODD` 제거.
2. `Board`에 `odd_X`, `odd_Y` 멤버 추가 및 생성자에서 초기화.
3. 홀수 보드 배치 좌표의 X/Y 순서 수정.
4. 홀수 보드 설정 시 `check`에는 특수 상태를 넣지 않고 `board` 내용과 ODD 좌표만 저장.
5. `Draw_board()`를 `CLOSED`이면 `'*'`, 아니면 실제 `board` 값 출력으로 단순화.
6. `Open_Cell()`에서 첫 번째 선택이 JOKER인지 먼저 확인하여 JOKER와 ODD를 `CORRECT` 처리하고 즉시 `return`.
7. 가능하면 Visual Studio에서 `3x3`, `3x4`, `4x4`, `5x5`, `5x6`, `6x6` 입력을 각각 테스트.

