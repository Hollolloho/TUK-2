#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include "6-3.h"

HINSTANCE g_hInst;
HWND g_hDlg;
double g_savedValue = 0.0;
wchar_t g_operator = 0;
bool g_hasSavedValue = false;
bool g_newInput = true;
bool g_binaryMode = false;
wchar_t g_lastDisplay[256] = L"0";

INT_PTR CALLBACK DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

INT_PTR CALLBACK DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_INITDIALOG:
	{
		lstrcpy(g_lastDisplay, L"0");
		SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, L"0");
		return TRUE;
	}
	case WM_COMMAND:
	{
		int id = LOWORD(wParam);
		wchar_t text[256] = {};
		wchar_t out[256] = {};
		GetDlgItemText(hDlg, IDC_EDIT_DISPLAY, text, 256);

		if (id >= IDC_BTN_0 && id <= IDC_BTN_9)
		{
			wchar_t digit = L'0' + (id - IDC_BTN_0);
			bool typedManually = wcscmp(text, g_lastDisplay) != 0;

			if ((g_newInput && !typedManually) || wcscmp(text, L"0") == 0 || g_binaryMode)
			{
				text[0] = digit;
				text[1] = 0;
			}
			else
			{
				int len = lstrlen(text);
				if (len < 250)
				{
					text[len] = digit;
					text[len + 1] = 0;
				}
			}

			g_newInput = false;
			g_binaryMode = false;
			lstrcpyn(g_lastDisplay, text, 256);
			SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, text);
			return TRUE;
		}
		else if (id == IDC_BTN_DOT)
		{
			bool typedManually = wcscmp(text, g_lastDisplay) != 0;

			if ((g_newInput && !typedManually) || g_binaryMode)
			{
				lstrcpy(text, L"0");
			}

			if (wcschr(text, L'.') == NULL)
			{
				lstrcat(text, L".");
			}

			g_newInput = false;
			g_binaryMode = false;
			lstrcpyn(g_lastDisplay, text, 256);
			SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, text);
			return TRUE;
		}
		else if (id == IDC_BTN_ADD || id == IDC_BTN_SUB || id == IDC_BTN_MUL || id == IDC_BTN_DIV || id == IDC_BTN_EQUAL)
		{
			double value = wcstod(text, NULL);
			bool enteredNewNumber = !g_newInput || wcscmp(text, g_lastDisplay) != 0;

			if (g_hasSavedValue && g_operator != 0 && enteredNewNumber)
			{
				if (g_operator == L'+') g_savedValue += value;
				else if (g_operator == L'-') g_savedValue -= value;
				else if (g_operator == L'*') g_savedValue *= value;
				else if (g_operator == L'/')
				{
					if (value == 0.0)
					{
						lstrcpy(g_lastDisplay, L"Error");
						SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, L"Error");
						g_savedValue = 0.0;
						g_operator = 0;
						g_hasSavedValue = false;
						g_newInput = true;
						return TRUE;
					}
					g_savedValue /= value;
				}
			}
			else if (!g_hasSavedValue || enteredNewNumber)
			{
				g_savedValue = value;
				g_hasSavedValue = true;
			}

			if (fabs(g_savedValue - (long long)g_savedValue) < 0.0000001)
			{
				_i64tow_s((__int64)g_savedValue, out, 256, 10);
			}
			else
			{
				swprintf_s(out, 256, L"%g", g_savedValue);
			}

			lstrcpyn(g_lastDisplay, out, 256);
			SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, out);

			if (id == IDC_BTN_EQUAL)
			{
				g_operator = 0;
				g_hasSavedValue = false;
			}
			else if (id == IDC_BTN_ADD)
			{
				g_operator = L'+';
			}
			else if (id == IDC_BTN_SUB)
			{
				g_operator = L'-';
			}
			else if (id == IDC_BTN_MUL)
			{
				g_operator = L'*';
			}
			else if (id == IDC_BTN_DIV)
			{
				g_operator = L'/';
			}

			g_newInput = true;
			g_binaryMode = false;
			return TRUE;
		}
		else if (id == IDC_BTN_R)
		{
			int start = text[0] == L'-' ? 1 : 0;
			int end = lstrlen(text) - 1;

			while (start < end)
			{
				wchar_t temp = text[start];
				text[start] = text[end];
				text[end] = temp;
				start++;
				end--;
			}

			lstrcpyn(g_lastDisplay, text, 256);
			SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, text);
			g_newInput = false;
			g_binaryMode = false;
			return TRUE;
		}
		else if (id == IDC_BTN_CE)
		{
			lstrcpy(g_lastDisplay, L"0");
			SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, L"0");
			g_newInput = true;
			g_binaryMode = false;
			return TRUE;
		}
		else if (id == IDC_BTN_C)
		{
			lstrcpy(g_lastDisplay, L"0");
			SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, L"0");
			g_savedValue = 0.0;
			g_operator = 0;
			g_hasSavedValue = false;
			g_newInput = true;
			g_binaryMode = false;
			return TRUE;
		}
		else if (id == IDC_BTN_BIN)
		{
			long long value;

			if (!g_binaryMode)
			{
				value = (long long)wcstod(text, NULL);
				bool minus = value < 0;
				if (minus) value = -value;

				wchar_t bin[256] = {};
				int index = 0;

				if (value == 0)
				{
					bin[index++] = L'0';
				}
				else
				{
					while (value > 0 && index < 250)
					{
						bin[index++] = (value % 2) ? L'1' : L'0';
						value /= 2;
					}
				}

				int left = 0;
				int right = index - 1;
				while (left < right)
				{
					wchar_t temp = bin[left];
					bin[left] = bin[right];
					bin[right] = temp;
					left++;
					right--;
				}

				if (minus)
				{
					lstrcpy(out, L"-");
					lstrcat(out, bin);
					lstrcpyn(g_lastDisplay, out, 256);
					SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, out);
				}
				else
				{
					lstrcpyn(g_lastDisplay, bin, 256);
					SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, bin);
				}
				g_binaryMode = true;
			}
			else
			{
				int start = text[0] == L'-' ? 1 : 0;
				value = 0;
				for (int i = start; text[i] != 0; i++)
				{
					value = value * 2 + (text[i] == L'1' ? 1 : 0);
				}
				if (start == 1) value = -value;
				_i64tow_s(value, out, 256, 10);
				lstrcpyn(g_lastDisplay, out, 256);
				SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, out);
				g_binaryMode = false;
			}

			g_newInput = false;
			return TRUE;
		}
		else if (id == IDC_BTN_HALF || id == IDC_BTN_MUL10 || id == IDC_BTN_SHIFT || id == IDC_BTN_SQUARE || id == IDC_BTN_SIGN || id == IDC_BTN_ROOT)
		{
			double value = wcstod(text, NULL);

			if (id == IDC_BTN_HALF)
			{
				value /= 2.0;
			}
			else if (id == IDC_BTN_MUL10)
			{
				value *= 10.0;
			}
			else if (id == IDC_BTN_SHIFT)
			{
				value = (double)((long long)value / 10);
			}
			else if (id == IDC_BTN_SQUARE)
			{
				value *= value;
			}
			else if (id == IDC_BTN_SIGN)
			{
				value = -value;
			}
			else if (id == IDC_BTN_ROOT)
			{
				if (value < 0.0)
				{
					lstrcpy(g_lastDisplay, L"Error");
					SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, L"Error");
					g_newInput = true;
					g_binaryMode = false;
					return TRUE;
				}
				value = sqrt(value);
			}

			if (fabs(value - (long long)value) < 0.0000001)
			{
				_i64tow_s((__int64)value, out, 256, 10);
			}
			else
			{
				swprintf_s(out, 256, L"%g", value);
			}
			lstrcpyn(g_lastDisplay, out, 256);
			SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, out);
			g_newInput = false;
			g_binaryMode = false;
			return TRUE;
		}
		else if (id == IDC_BTN_BACK)
		{
			int len = lstrlen(text);

			if (len <= 1 || (len == 2 && text[0] == L'-'))
			{
				lstrcpy(text, L"0");
				g_newInput = true;
			}
			else
			{
				text[len - 1] = 0;
			}

			lstrcpyn(g_lastDisplay, text, 256);
			SetDlgItemText(hDlg, IDC_EDIT_DISPLAY, text);
			g_binaryMode = false;
			return TRUE;
		}
		else if (id == IDC_BTN_FINISH)
		{
			DestroyWindow(hDlg);
			return TRUE;
		}
		return TRUE;
	}
	case WM_CLOSE:
		DestroyWindow(hDlg);
		return TRUE;
	case WM_DESTROY:
		PostQuitMessage(0);
		return TRUE;
	}

	return FALSE;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
	g_hInst = hInstance;
	g_hDlg = CreateDialog(g_hInst, MAKEINTRESOURCE(IDD_DIALOG63), NULL, DialogProc);
	ShowWindow(g_hDlg, nCmdShow);

	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0))
	{
		if (!IsDialogMessage(g_hDlg, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	return (int)msg.wParam;
}
