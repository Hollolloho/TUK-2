# No. 6 문자열 데이터 파싱 코드 설명

## 1. `/` 위치 검사

```cpp
if (slash == 0 || slash == text.size() - 1 ||
    text.find('/', slash + 1) != string::npos)
```

이 조건은 `f`에서 읽은 문자열이 올바른 `정점 인덱스/텍스처 인덱스` 형식인지 검사한다. 정상 예시는 `1/1`, `2/3`이다.

### `slash == 0`

`/`가 문자열 맨 앞에 있는 경우다.

```text
/1
^
```

`/` 앞에 정점 인덱스가 없으므로 오류다.

### `slash == text.size() - 1`

`/`가 문자열 마지막에 있는 경우다.

```text
1/
 ^
```

`/` 뒤에 텍스처 인덱스가 없으므로 오류다.

### `text.find('/', slash + 1) != string::npos`

첫 번째 `/` 다음부터 두 번째 `/`가 존재하는지 검사한다.

```text
1/2/3
   ^ 두 번째 슬래시
```

이번 과제는 `v/vt` 형식만 허용하므로 `/`가 두 개 이상이면 오류다. `string::npos`는 찾는 문자가 없다는 뜻이므로, `!= string::npos`는 문자를 찾았다는 뜻이다.

전체 조건은 다음 의미다.

```text
/가 맨 앞에 있음 OR /가 맨 뒤에 있음 OR /가 두 개 이상 있음
                              ↓
                     잘못된 면 인덱스
```

## 2. `Convert_Index` 함수

```cpp
bool Convert_Index(const string& text, int& index)
{
    try
    {
        size_t converted_length{};
        index = stoi(text, &converted_length);

        return converted_length == text.size() && index > 0;
    }
    catch (const invalid_argument&)
    {
        return false;
    }
    catch (const out_of_range&)
    {
        return false;
    }
}
```

이 함수는 `"12"` 같은 문자열을 안전하게 정수 인덱스로 변환한다.

### 매개변수

```cpp
const string& text
```

변환할 문자열이다. 참조로 받아 복사를 피하고, `const`로 원본 변경을 막는다.

```cpp
int& index
```

변환 결과를 저장할 변수다. 참조이므로 함수에서 저장한 값이 호출한 쪽에도 남는다.

```cpp
int vertex_index;
bool result = Convert_Index("12", vertex_index);
```

실행 후 `result`는 `true`, `vertex_index`는 `12`다.

### `converted_length`

```cpp
size_t converted_length{};
index = stoi(text, &converted_length);
```

`converted_length`에는 `stoi`가 변환한 문자 개수가 들어간다.

```text
text = "123"
index = 123
converted_length = 3
```

`stoi`는 문자열 앞부분만 숫자여도 변환할 수 있다.

```text
text = "12abc"
index = 12
converted_length = 2
text.size() = 5
```

그래서 다음 비교로 문자열 전체가 정수였는지 확인한다.

```cpp
converted_length == text.size()
```

`index > 0`도 검사하는 이유는 파일 인덱스가 0이 아니라 1부터 시작하기 때문이다.

| 입력 | 반환값 | 이유 |
|---|---:|---|
| `"1"` | `true` | 전체가 정수이고 1 이상 |
| `"15"` | `true` | 전체가 정수이고 1 이상 |
| `"0"` | `false` | 인덱스는 1부터 시작 |
| `"-2"` | `false` | 음수 인덱스 |
| `"12abc"` | `false` | 문자열 전체가 정수가 아님 |
| `"abc"` | `false` | 정수로 변환할 수 없음 |

`invalid_argument`는 `"abc"`처럼 숫자가 없을 때 발생한다. `out_of_range`는 숫자가 `int` 범위를 벗어날 정도로 클 때 발생한다. 두 경우 모두 프로그램이 종료되지 않도록 잡아서 `false`를 반환한다.

## 3. `Parse_Face_Point` 함수

```cpp
bool Parse_Face_Point(const string& text, FacePoint& point)
{
    size_t slash = text.find('/');

    if (slash == string::npos)
    {
        point.texture_idx = -1;
        return Convert_Index(text, point.vertex_idx);
    }

    if (slash == 0 || slash == text.size() - 1 ||
        text.find('/', slash + 1) != string::npos)
    {
        return false;
    }

    return Convert_Index(text.substr(0, slash), point.vertex_idx) &&
        Convert_Index(text.substr(slash + 1), point.texture_idx);
}
```

이 함수는 `f` 한 줄에 들어 있는 꼭짓점 하나를 분석한다.

```text
f 1/1 2/2 3/3
  ^^^
  한 번에 1/1 하나를 처리
```

이번 과제에는 다음 두 입력 형식이 있다.

```text
1/2 → 정점 인덱스 1, 텍스처 인덱스 2
1   → 정점 인덱스 1, 텍스처 인덱스 없음
```

### 매개변수

```cpp
const string& text
```

분석할 문자열이다. 예를 들어 `"1/2"` 또는 `"3"`이 들어온다. 원본 문자열을 변경할 필요가 없으므로 `const` 참조로 받는다.

```cpp
FacePoint& point
```

분석 결과를 저장할 `FacePoint`다. 참조로 전달되기 때문에 함수에서 넣은 `vertex_idx`, `texture_idx`가 호출한 쪽의 `input.point[i]`에 직접 저장된다.

```cpp
struct FacePoint
{
    int vertex_idx;
    int texture_idx;
};
```

### 1단계: `/` 위치 찾기

```cpp
size_t slash = text.find('/');
```

`text`에서 `/`의 위치를 찾는다.

```text
text = "12/3"
        0123
slash = 2
```

`/`가 없으면 `find`는 `string::npos`를 반환한다.

### 2단계: `/`가 없는 형식 처리

```cpp
if (slash == string::npos)
{
    point.texture_idx = -1;
    return Convert_Index(text, point.vertex_idx);
}
```

data3의 면은 다음처럼 텍스처 인덱스가 없다.

```text
f 1 2 3
```

이때 `text`는 `"1"`이고 `/`가 없다. `texture_idx`에는 텍스처가 없음을 표시하는 특수값 `-1`을 넣고, 전체 문자열을 정점 인덱스로 변환한다.

```text
text = "1"
point.vertex_idx  = 1
point.texture_idx = -1
함수 반환값       = true
```

만약 `text`가 `"abc"`라면 `Convert_Index`가 실패하므로 함수도 `false`를 반환한다.

### 3단계: 잘못된 `/` 형식 검사

```cpp
if (slash == 0 || slash == text.size() - 1 ||
    text.find('/', slash + 1) != string::npos)
{
    return false;
}
```

다음 입력을 거부한다.

| 입력 | 거부 이유 |
|---|---|
| `/1` | 정점 인덱스가 없음 |
| `1/` | 텍스처 인덱스가 없음 |
| `1/2/3` | `/`가 두 개 이상 있음 |

### 4단계: `/` 앞뒤 문자열 분리

```cpp
text.substr(0, slash)
```

처음부터 `/` 직전까지 잘라 정점 인덱스 문자열을 만든다.

```cpp
text.substr(slash + 1)
```

`/` 다음부터 끝까지 잘라 텍스처 인덱스 문자열을 만든다.

예를 들어 `text == "12/3"`이면 다음과 같다.

```text
text.substr(0, slash)     → "12"
text.substr(slash + 1)    → "3"
```

### 5단계: 두 인덱스 변환

```cpp
return Convert_Index(text.substr(0, slash), point.vertex_idx) &&
    Convert_Index(text.substr(slash + 1), point.texture_idx);
```

`/` 앞의 문자열은 `vertex_idx`에, 뒤의 문자열은 `texture_idx`에 저장한다. 두 변환이 모두 성공할 때만 `true`를 반환한다.

```text
"1/2"   → vertex_idx=1, texture_idx=2,  true
"1/abc" → 정점 변환 성공, 텍스처 변환 실패, false
"0/2"   → 정점 인덱스가 0이므로 false
"1/-2"  → 텍스처 인덱스가 음수이므로 false
```

`&&`는 왼쪽 변환이 실패하면 오른쪽 변환을 실행하지 않는 단축 평가를 사용한다. 정점 인덱스부터 잘못됐다면 텍스처 인덱스를 계속 변환할 필요가 없기 때문이다.

### 호출 부분과의 연결

`main`의 `f` 처리 반복문에서 다음처럼 호출한다.

```cpp
if (!Parse_Face_Point(faceText, input.point[i]))
{
    cout << line_number << "번째 줄: 잘못된 면 인덱스입니다." << endl;
    valid_face = false;
    break;
}
```

처리에 성공하면 `input.point[i]`에 두 인덱스가 저장된다. 실패하면 `!false`가 `true`가 되어 오류 메시지를 출력하고, 해당 면 전체를 저장하지 않는다.

함수의 역할을 한 문장으로 정리하면 다음과 같다.

```text
"정점/텍스처" 또는 "정점" 문자열 하나를 검사하고
FacePoint의 vertex_idx와 texture_idx로 변환한다.
```

## 4. `argc`와 `argv`

```cpp
int main(int argc, char* argv[])
{
    string input_file_name = argc >= 2 ? argv[1] : "data1.txt";
    string output_file_name = argc >= 3 ? argv[2] : "result.txt";
}
```

`argc`는 프로그램에 전달된 문자열 개수이고, `argv`는 그 문자열이 저장된 배열이다. 실행 파일 이름도 포함된다.

```powershell
No_6.exe data2.txt result2.txt
```

위처럼 실행했다면 다음 값이 들어간다.

| 변수 | 값 |
|---|---|
| `argc` | `3` |
| `argv[0]` | `"No_6.exe"` |
| `argv[1]` | `"data2.txt"` |
| `argv[2]` | `"result2.txt"` |

다음 문장은 삼항 연산자를 사용한다.

```cpp
string input_file_name = argc >= 2 ? argv[1] : "data1.txt";
```

삼항 연산자의 구조는 `조건 ? 참일 때 값 : 거짓일 때 값`이다. 따라서 입력 파일명이 전달됐으면 `argv[1]`을 사용하고, 없으면 `data1.txt`를 사용한다. 출력 파일도 같은 원리로 선택한다.

| 실행 명령 | 입력 파일 | 출력 파일 |
|---|---|---|
| `No_6.exe` | `data1.txt` | `result.txt` |
| `No_6.exe data2.txt` | `data2.txt` | `result.txt` |
| `No_6.exe data3.txt result3.txt` | `data3.txt` | `result3.txt` |

## 5. `if (!(iss >> x >> y >> z))`

```cpp
if (!(iss >> x >> y >> z))
{
    cout << line_number << "번째 줄: 잘못된 정점 좌표입니다." << endl;
    continue;
}
```

`iss`는 현재 파일 한 줄을 담은 `istringstream`이다. 다음 줄을 읽었다고 가정한다.

```text
v -0.5 0.5 1.0
```

앞에서 `iss >> type`을 실행하면 `type`에 `"v"`가 들어간다. 이어서 `iss >> x >> y >> z`를 실행하면 다음 값이 들어간다.

```text
x = -0.5
y = 0.5
z = 1.0
```

따라서 세 숫자를 모두 정상적으로 읽었다면 `x`, `y`, `z`에 값이 들어가 있다.

앞의 `!`는 성공 여부를 반대로 바꾼다.

```text
읽기 성공 → true  → !true  = false → if문을 건너뜀
읽기 실패 → false → !false = true  → if문 안으로 들어감
```

다음 입력은 실패한다.

```text
v -0.5 abc 1.0
v -0.5 0.5
```

오류가 발생하면 `continue`가 현재 줄의 나머지 처리를 중단하고 파일의 다음 줄로 이동한다. 일부 변수에 값이 들어갔더라도 이후에 사용하지 않는다.

현재 선언이 다음과 같으면 `{}`는 `z`에만 적용된다.

```cpp
float x, y, z{};
```

모든 변수를 명확하게 초기화하려면 다음 형태를 사용할 수 있다.

```cpp
float x{}, y{}, z{};
```

## 6. `extra`가 필요한 이유

```cpp
string extra;
if (iss >> extra && extra[0] != '#')
{
    cout << line_number << "번째 줄: 허용되지 않는 문자가 있습니다." << endl;
    continue;
}
```

`v`에는 정확히 세 좌표가 필요하다.

```text
v x y z
```

그러나 `iss >> x >> y >> z`만 검사하면 다음 줄도 세 좌표를 읽는 것 자체는 성공한다.

```text
v 0.0 0.0 0.0 wrong
```

뒤에 남은 `wrong`을 발견하기 위해 한 문자열을 더 읽는 변수가 `extra`다.

### 추가 데이터가 없는 경우

```text
v 0.0 0.0 0.0
```

`iss >> extra`가 실패하므로 `if`문에 들어가지 않는다. 정상 입력이다.

### 잘못된 값이 추가된 경우

```text
v 0.0 0.0 0.0 wrong
```

`extra`에 `"wrong"`이 들어가고 첫 문자가 `#`이 아니므로 오류다.

### 주석이 추가된 경우

```text
v -0.5 0.0 0.5 # 1: 밑면 앞-왼쪽
```

`extra`에는 `"#"`가 들어간다. `#` 뒤는 주석이므로 정상 입력으로 허용한다.

`&&`는 왼쪽 조건이 참일 때만 오른쪽 조건을 검사한다. 따라서 `iss >> extra`가 실패했을 때는 `extra[0]`을 실행하지 않아 빈 문자열에 접근하는 문제도 피한다.

## 7. `f` 한 줄의 처리 예시

```text
f 1/1 2/2 3/3
```

`type`에 `"f"`를 읽은 뒤 반복문을 세 번 실행한다.

```cpp
for (int i = 0; i < 3; ++i)
```

| `i` | `faceText` | 정점 인덱스 | 텍스처 인덱스 |
|---:|---|---:|---:|
| `0` | `"1/1"` | `1` | `1` |
| `1` | `"2/2"` | `2` | `2` |
| `2` | `"3/3"` | `3` | `3` |

완성된 `Face`에는 다음 값이 저장된다.

```text
input.point[0] = { vertex_idx: 1, texture_idx: 1 }
input.point[1] = { vertex_idx: 2, texture_idx: 2 }
input.point[2] = { vertex_idx: 3, texture_idx: 3 }
```

data3의 `f 1 2 3`처럼 `/`가 없는 경우에는 정점 인덱스만 저장하고, 텍스처가 없다는 표시로 `texture_idx = -1`을 사용한다.

## 8. 프로그램 전체 흐름도

```text
프로그램 시작
    |
    v
argc와 argv로 입력·출력 파일명 결정
    |-- 인수가 없으면 data1.txt와 result.txt 사용
    `-- 인수가 있으면 전달받은 파일명 사용
    |
    v
입력 파일 열기
    |-- 실패 → 오류 출력 후 종료
    `-- 성공
          |
          v
getline으로 한 줄 읽기
    |
    v
istringstream으로 첫 단어 type 읽기
    |
    |-- 빈 줄 또는 # 주석
    |       `-- 다음 줄로 이동
    |
    |-- type == "v"
    |       |-- x, y, z 실수 3개 읽기
    |       |-- 숫자 부족·잘못된 문자 검사
    |       |-- 각 값이 -1.0 ~ 1.0인지 검사
    |       |-- 기존 정점과 좌표 중복 여부 기록
    |       `-- vertex vector에 저장
    |
    |-- type == "vt"
    |       |-- s, t 실수 2개 읽기
    |       |-- 숫자 부족·잘못된 문자 검사
    |       |-- 각 값이 0.0 ~ 1.0인지 검사
    |       `-- texture vector에 저장
    |
    |-- type == "f"
    |       |-- 면 꼭짓점 문자열 3개 읽기
    |       |-- 각 문자열을 v/vt 또는 v 형식으로 분리
    |       |-- 문자열 전체가 1 이상의 정수인지 검사
    |       |-- 네 번째 꼭짓점이 추가되지 않았는지 검사
    |       |-- 정점 인덱스가 vertex 범위 안인지 검사
    |       |-- 텍스처 인덱스가 texture 범위 안인지 검사
    |       |-- 세 정점의 인덱스와 실제 좌표 중복 검사
    |       `-- 정상인 Face만 faces vector에 저장
    |
    `-- 그 밖의 type
            `-- 허용되지 않는 데이터 형식 오류
    |
    v
파일에 다음 줄이 있는가?
    |-- 예 → getline 단계로 돌아감
    `-- 아니요
          |
          v
faces의 각 Face를 순회
    |-- 정점 인덱스로 실제 Vertex 좌표 찾기
    |-- 텍스처 인덱스로 실제 Texture 좌표 찾기
    `-- Face별 좌표 출력
          |
          v
중복 정점 존재 여부 출력
          |
          v
같은 결과를 콘솔과 결과 파일에 기록
          |
          v
프로그램 종료
```

## 핵심 정리

```text
v  → 3D 정점 좌표를 저장
vt → 2D 텍스처 좌표를 저장
f  → 저장된 v와 vt의 인덱스를 연결하여 삼각형을 구성
```

파싱 과정에서는 문자열을 숫자로 바꾸는 것만으로 끝나지 않는다. 필요한 값의 개수, 숫자 형식, 좌표 범위, 인덱스 범위, 중복 정점까지 확인해야 올바른 삼각형만 저장할 수 있다.
