#include <iostream>
#include <vector>
#include <random>

using namespace std;

const int max_size = 4;
bool use_e = false;
bool use_f = false;

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution<int> uid(1, 9);

class MatrixCalculator
{
	vector<vector<int>> matrix1;
	vector<vector<int>> matrix2;
	vector<vector<int>> result;
	vector<vector<int>> result2;
	void Print_One_Matrix(const vector<vector<int>>& matrix);

public:
	MatrixCalculator();
	void Input_Key(char cmd);
	void Set_Matrix();
	void Print_Matrix();
	void Add_Matrix();
	void Minus_Matrix();
	void Multiple_Matrix();
	void Transpos_Matrix(vector<vector<int>>& matrix);
	int Determin_Matrix(const vector<vector<int>>& matrix);
	vector<vector<int>> Min_Matrix(const vector<vector<int>>& matrix);
	vector<vector<int>> Max_Matrix(const vector<vector<int>>& matrix);
	void Mod_Plus_Matrix();
	void Mod_Minus_Matrix();
};


void Clear_Input()
{
	cin.clear();
	cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int Det3x3(int matrix[3][3])
{
	return matrix[0][0] * (matrix[1][1] * matrix[2][2] - matrix[1][2] * matrix[2][1])
		- matrix[0][1] * (matrix[1][0] * matrix[2][2] - matrix[1][2] * matrix[2][0])
		+ matrix[0][2] * (matrix[1][0] * matrix[2][1] - matrix[1][1] * matrix[2][0]);
}

void MatrixCalculator::Input_Key(char cmd)
{
	if (use_e && cmd != 'e')
	{
		cout << "e 명령을 다시 입력해야 다른 명령을 사용할 수 있습니다." << endl;
		return;
	}
	if (use_f && cmd != 'f')
	{
		cout << "f 명령을 다시 입력해야 다른 명령을 사용할 수 있습니다." << endl;
		return;
	}

	if (cmd == 'm') // 행렬 곱
	{
		Multiple_Matrix();
	}
	else if (cmd == 'a') // 행렬 덧셈
	{
		Add_Matrix();
	}
	else if (cmd == 'd')	// 행렬의 뺄셈
	{
		Minus_Matrix();
	}
	else if (cmd == 'r')	// 행렬식의 값
	{
		int det1 = Determin_Matrix(matrix1);
		int det2 = Determin_Matrix(matrix2);

		cout << "첫 번째 행렬식의 값: " << det1 << '\n';
		cout << "두 번째 행렬식의 값: " << det2 << '\n';
	}
	else if (cmd == 't') // 전치행렬
	{
		Transpos_Matrix(matrix1);
		cout << '\n' << '\n';
		Transpos_Matrix(matrix2);

	}
	else if (cmd == 'e') // 각 행에서의 최소값을 찾아 해당 행의 값에서 뺀다
	{
		if (!use_e)
		{
			result = Min_Matrix(matrix1);
			result2 = Min_Matrix(matrix2);
			use_e = true;
		}
		else
		{
			use_e = false;
		}
		Print_Matrix();
	}
	else if (cmd == 'f')		// 각 열에서의 최대값을 찾아 해당 열의 값에 더한다
	{
		if (!use_f)
		{
			result = Max_Matrix(matrix1);
			result2 = Max_Matrix(matrix2);
			use_f = true;
		}
		else
		{
			use_f = false;
		}
		Print_Matrix();
	}
	else if (cmd == '+') // 행렬의 모든 값에 +1을 진행, 값의 범위는 10으로 모듈라 연산하여 0~9 범위로 한다
	{
		Mod_Plus_Matrix();
	}
	else if (cmd == '-')	// 행렬의 모든 값에 -1을 진행, 값의 범위는 10으로 모듈라 연산하여 0~9 범위로 한다
	{
		Mod_Minus_Matrix();
	}
	else if (cmd == 's') // 행렬의 값을 새로 랜덤하게 설정한다.
	{
		Set_Matrix();
	}
	else if (cmd == 'q')	// 프로그램 종료
	{
		exit(0);
	}
	else
	{
		Clear_Input();
		cout << "해당하는 명령어는 존재하지 않습니다." << endl;
	}
}


MatrixCalculator::MatrixCalculator()
	: matrix1(max_size, vector<int>(max_size, 0)),
	  matrix2(max_size, vector<int>(max_size, 0)),
	  result(max_size, vector<int>(max_size, 0)),
	  result2(max_size, vector<int>(max_size, 0)){}

void MatrixCalculator::Set_Matrix()
{
	for (int i = 0; i < max_size; ++i) {
		for (int j = 0; j < max_size; ++j) {
			matrix1[i][j] = uid(gen);
			matrix2[i][j] = uid(gen);
		}
	}
}

void MatrixCalculator::Print_Matrix()
{
	if (use_e || use_f)
	{
		Print_One_Matrix(result);
		cout << endl << endl;
		Print_One_Matrix(result2);
		return;
	}

	Print_One_Matrix(matrix1);
	cout << endl << endl;
	Print_One_Matrix(matrix2);
}

void MatrixCalculator::Print_One_Matrix(const vector<vector<int>>& matrix)
{
	for (int i = 0; i < max_size; ++i) {
		for (int j = 0; j < max_size; ++j) {
			cout << matrix[i][j] << ' ';
		}
		cout << endl;
	}
}

void MatrixCalculator::Add_Matrix()
{
	for (int i = 0; i < max_size; ++i) {
		for (int j = 0; j < max_size; ++j) {
			result[i][j] = matrix1[i][j] + matrix2[i][j];
		}
	}

	Print_One_Matrix(result);
}

void MatrixCalculator::Minus_Matrix()
{
	for (int i = 0; i < max_size; ++i) {
		for (int j = 0; j < max_size; ++j) {
			result[i][j] = matrix1[i][j] - matrix2[i][j];
		}
	}
	Print_One_Matrix(result);
}

void MatrixCalculator::Multiple_Matrix()
{
	int dx{};
	for (int i = 0; i < max_size; ++i) {
		for (int j = 0; j < max_size; ++j) {
			dx = 0;
			for (int k = 0; k < max_size; ++k) {
				dx += matrix1[i][k] * matrix2[k][j];
			}
			result[i][j] = dx;
		}
	}

	Print_One_Matrix(result);
}

void MatrixCalculator::Transpos_Matrix(vector<vector<int>>& matrix)
{
	for (int row = 0; row < max_size; ++row) {
		for (int col = row+1; col < max_size; ++col) {
			swap(matrix[row][col], matrix[col][row] );
		}
	}	
}

int MatrixCalculator::Determin_Matrix(const vector<vector<int>>& matrix)
{	
	int det{};

	// 3x3 소행렬을 만듬
	for (int col = 0; col < max_size; ++col) {
		int minor[3][3]{};

		int minor_row{};
		for (int i = 1; i < max_size; ++i) {
			int minor_col{};
			for (int j = 0; j < max_size; ++j) {
				
				// 지운 행과 같은 열은 제외해야함
				if (j == col) continue;


				minor[minor_row][minor_col] = matrix[i][j];
				++minor_col;
			}

			++minor_row;
		}

		if (col % 2 == 0)
		{
			det += matrix[0][col] * Det3x3(minor);
		}
		else
		{
			det -= matrix[0][col] * Det3x3(minor);
		}
	}

	return det;
}

vector<vector<int>> MatrixCalculator::Min_Matrix(const vector<vector<int>>& matrix)
{
	vector<vector<int>> calculated = matrix;

	for (int row = 0; row < max_size; ++row) {
		int min_value = matrix[row][0];

		for (int col = 0; col < max_size; ++col) {
			if (min_value > matrix[row][col])
			{
				min_value = matrix[row][col];
			}
		}
		for (int c = 0; c < max_size; ++c){
			calculated[row][c] = matrix[row][c] - min_value;
		}
	}

	return calculated;
}

vector<vector<int>> MatrixCalculator::Max_Matrix(const vector<vector<int>>& matrix)
{
	vector<vector<int>> calculated = matrix;

	for (int col = 0; col < max_size; ++col) {
		int max_value = matrix[0][col];

		for (int row = 0; row < max_size; ++row) {
			if (max_value < matrix[row][col])
			{
				max_value = matrix[row][col];
			}
		}
		for (int r = 0; r < max_size; ++r) {
			calculated[r][col] = matrix[r][col] + max_value;
		}
	}

	return calculated;
}

void MatrixCalculator::Mod_Plus_Matrix()
{
	for (int i = 0; i < max_size; ++i) {
		for (int j = 0; j < max_size; ++j) {
			matrix1[i][j] += 1;
			matrix2[i][j] += 1;
		}
	}

	for (int i = 0; i < max_size; ++i) {
		for (int j = 0; j < max_size; ++j) {
			matrix1[i][j] = matrix1[i][j] % 10;
			matrix2[i][j] = matrix2[i][j] % 10;
		}
	}

	Print_One_Matrix(matrix1);
	cout << '\n' << '\n';
	Print_One_Matrix(matrix2);
}

void MatrixCalculator::Mod_Minus_Matrix()
{
	for (int i = 0; i < max_size; ++i) {
		for (int j = 0; j < max_size; ++j) {
			if (matrix1[i][j] > 0)
			{
				matrix1[i][j] -= 1;
			}
			else if(matrix1[i][j] == 0)
			{
				matrix1[i][j] = 9;
			}
			if (matrix2[i][j] > 0)
			{
				matrix2[i][j] -= 1;
			}
			else if(matrix1[i][j] == 0)
			{
				matrix2[i][j] = 9;
			}
		}
	}

	for (int i = 0; i < max_size; ++i) {
		for (int j = 0; j < max_size; ++j) {
			matrix1[i][j] = matrix1[i][j] % 10;
			matrix2[i][j] = matrix2[i][j] % 10;
		}
	}

	Print_One_Matrix(matrix1);
	cout << '\n' << '\n';
	Print_One_Matrix(matrix2);
}

int main()
{
	MatrixCalculator calculator{};
	char cmd{};

	calculator.Set_Matrix();

	while (true)
	{
		system("cls");

		calculator.Print_Matrix();

		cout << '\n' << "명령어를 입력하세요:";
		cin >> cmd;

		if (cin.fail())
		{
			Clear_Input();
			cout << "잘못된 입력입니다." << endl;
		}
		else
		{
			calculator.Input_Key(cmd);
			system("pause");
		}
	}
}
