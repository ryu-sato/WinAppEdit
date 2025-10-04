//======================================================================
//
//		editer.cpp
//
//======================================================================

//----------------------------------------------------------------------
// Include
//----------------------------------------------------------------------

#include <windows.h>
#include <windowsx.h>
#include <string.h>
#include <commctrl.h>
#include "Editer.h"

//----------------------------------------------------------------------
// Define
//----------------------------------------------------------------------

#define WND_CLASS_NAME	"ウインドウクラス・ネーム" /* ウインドウのクラス名 */
#define WINDOW_TITLE	"HTML Editer" /* ウインドウのタイトル */
#define FILE_FILTER		"HTML ファイル(*.htm;*.html)\0*.htm;*.html\0すべてのファイル(*.*)\0*.*\0\0"

//----------------------------------------------------------------------
// Local Function
//----------------------------------------------------------------------

/* Procedure */
LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);

/* Edit */
BOOL CheckEditChange(HWND);
BOOL OpenFileShowEdit(HWND);
BOOL SaveFile(HWND);
BOOL GetSaveFileName(HWND);
HWND GetFindText(HWND);
BOOL FindEditWord(HWND, LPARAM);

/* Window */
void SetWindowSize(HWND);

/* Initialize */
BOOL InitWindow(HWND);
BOOL InitApplication(HINSTANCE);
BOOL InitInstance(HINSTANCE, int);

//----------------------------------------------------------------------
// Global Variables
//----------------------------------------------------------------------

HINSTANCE gInst; //インスタンスハンドル

RECT rc;

char path[256];
char fName[64];

char szFindWhat[256];

UINT uFindMsg;
HWND hFind;

//======================================================================
// WinMain
// メイン
//======================================================================

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInst, LPSTR lpCmdline, int nCmdShow)
{
	gInst = hInstance;
	MSG msg;
	if(!hPrevInst) {
		if(!InitApplication(hInstance)) {
			return 0;
		}
	}
	if(!InitInstance(hInstance, nCmdShow)) {
		return 0;
	}
	uFindMsg = RegisterWindowMessage(FINDMSGSTRING);
	while(GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return (msg.wParam);
}

//======================================================================
// InitApplication
// ウインドウクラスの登録
//======================================================================

BOOL InitApplication(HINSTANCE hInstance)
{
	WNDCLASS wc;
	wc.style		 = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc	 = WindowProc;
	wc.cbClsExtra	 = 0;
	wc.cbWndExtra	 = 0;
	wc.hInstance	 = hInstance;
	wc.hIcon		 = LoadIcon(NULL, IDI_APPLICATION);
	wc.hCursor		 = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	wc.lpszMenuName	 = "EditerMenu";
	wc.lpszClassName = WND_CLASS_NAME;

	// ウインドウクラスの登録
	return (RegisterClass(&wc));
}

//======================================================================
// InitInstance
// メインウインドウの作成
//======================================================================

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
	HWND hWnd;

	/* メインウインドウの作成 */
	hWnd = CreateWindow(WND_CLASS_NAME,
		WINDOW_TITLE,
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		NULL, NULL,	hInstance, NULL);

	if(!hWnd) {
		return FALSE;
	}

	/* ウインドウの表示 */
	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);
	return TRUE;
}

//======================================================================
// WindowProc
// メインウインドウプロシージャ
//======================================================================

LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch(uMsg) {
		case WM_CREATE:
			InitWindow(hWnd);
			break;
		case WM_NOTIFY:
			switch(((LPNMHDR)lParam)->code) {
			case TTN_NEEDTEXT:
				LPTOOLTIPTEXT lpTTip;

				lpTTip = (LPTOOLTIPTEXT)lParam;
				lpTTip->hinst = gInst;
				lpTTip->lpszText = MAKEINTRESOURCE(lpTTip->hdr.idFrom);
				break;
			}
			break;
		case WM_SIZE:
			SetWindowSize(hWnd);
			SendMessage(GetDlgItem(hWnd, ID_STATUS), WM_SIZE, wParam, lParam);
			SendMessage(GetDlgItem(hWnd, ID_TOOLBAR), WM_SIZE, wParam, lParam);
			break;
		case WM_CLOSE:
			if(CheckEditChange(hWnd)) {
				DestroyWindow(hWnd);
			}
			break;
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		case WM_COMMAND:
			switch(wParam) {
			case ID_FILE_NEW:
				if(CheckEditChange(hWnd) == FALSE) {
					break;
				}
				SetDlgItemText(hWnd, ID_EDIT, "");
				SendDlgItemMessage(hWnd, ID_EDIT, EM_GETMODIFY, FALSE, 0);
				fName[0] = '\0';
				SetWindowText(hWnd, WINDOW_TITLE);
				break;
			case ID_FILE_OPEN:
				if(CheckEditChange(hWnd) == FALSE) {
					break;
				}
				OpenFileShowEdit(hWnd);
				break;
			case ID_FILE_SAVE:
				if(fName[0] == '\0') {
					SendMessage(hWnd, WM_COMMAND, ID_FILE_SAVEAS, 0);
				}
				else {
					SaveFile(hWnd);
				}
				break;
			case ID_FILE_SAVEAS:
				if(GetSaveFileName(hWnd) == TRUE) {
					SaveFile(hWnd);
				}
				break;
			case ID_FIND:
				if(!hFind) {
					hFind = GetFindText(hWnd);
				}
				break;
			case ID_FIND_REPLACE:
				//DialogBox(gInst, "IDD_FIND_REPLACE", hWnd, (DLGPROC)ReplaceProc);
				break;
			case ID_VIEW_TOOLBAR:
				if(IsWindowVisible(GetDlgItem(hWnd, ID_TOOLBAR))) {
					ShowWindow(GetDlgItem(hWnd, ID_TOOLBAR), SW_HIDE);
				}
				else {
					ShowWindow(GetDlgItem(hWnd, ID_TOOLBAR), SW_SHOW);
				}
				SendMessage(hWnd, WM_SIZE, wParam, lParam);
				break;
			case ID_VIEW_STATUSBAR:
				if(IsWindowVisible(GetDlgItem(hWnd, ID_STATUS))) {
					ShowWindow(GetDlgItem(hWnd, ID_STATUS), SW_HIDE);
				}
				else {
					ShowWindow(GetDlgItem(hWnd, ID_STATUS), SW_SHOW);
				}
				SendMessage(hWnd, WM_SIZE, wParam, lParam);
				break;
			case ID_EDIT_UNDO:
				SendDlgItemMessage(hWnd, ID_EDIT, WM_UNDO, 0, 0);
				break;
			case ID_EDIT_CUT:
				SendDlgItemMessage(hWnd, ID_EDIT, WM_CUT, 0, 0);
				break;
			case ID_EDIT_COPY:
				SendDlgItemMessage(hWnd, ID_EDIT, WM_COPY, 0, 0);
				break;
			case ID_EDIT_PASTE:
				SendDlgItemMessage(hWnd, ID_EDIT, WM_PASTE, 0, 0);
				break;
			case ID_EDIT_DEL:
				SendDlgItemMessage(hWnd, ID_EDIT, EM_REPLACESEL, 0, (LPARAM)"");
				break;
			case ID_EDIT_ALLSELECT:
				SendDlgItemMessage(hWnd, ID_EDIT, EM_SETSEL, 0, -1);
				break;
			case ID_APP_END:
				SendMessage(hWnd, WM_CLOSE, 0, 0L);
				break;
			case ID_APP_ABOUT:
				MessageBox(hWnd, "TabEdit Version 1.00\nこれは俺が作った物だ!!", "バージョン情報", MB_ICONINFORMATION | MB_OK);
				break;
			}
			break;
		default:
			if(uMsg == uFindMsg) {
				FindEditWord(hWnd, lParam);
				break;
			}
			else {
				return(DefWindowProc(hWnd, uMsg, wParam, lParam));
			}
	}

	return(0);
}

//======================================================================
// InitWindow
// ウインドウの初期化
//======================================================================

BOOL InitWindow(HWND hWnd)
{
	TBBUTTON tbb[] = {
		{0,0,TBSTATE_ENABLED,TBSTYLE_SEP,0,0},
		{STD_FILENEW,ID_FILE_NEW,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{STD_FILEOPEN,ID_FILE_OPEN,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{0,0,TBSTATE_ENABLED,TBSTYLE_SEP,0,0},
		{VIEW_PARENTFOLDER,ID_FILE_SAVEAS,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
	};

	InitCommonControls();
	/* ツールバー作成 */
	CreateToolbarEx(hWnd,
		WS_CHILD | WS_VISIBLE | TBSTYLE_TOOLTIPS,
		ID_TOOLBAR, 0, HINST_COMMCTRL, NULL, tbb,
		5, 0, 0, 16, 16, sizeof(TBBUTTON));
	SendMessage(GetDlgItem(hWnd, ID_TOOLBAR), TB_ADDBUTTONS, 1, (LPARAM)&tbb);

	/* ステータスバー作成 */
	CreateStatusWindow(WS_CHILD | WS_VISIBLE | CCS_BOTTOM | SBARS_SIZEGRIP,
		NULL, hWnd, ID_STATUS);
	SendMessage(GetDlgItem(hWnd, ID_STATUS), SB_SIMPLE, TRUE, 0L);

	/* エディットボックス作成 */
	CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", NULL,
		WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE,
		0, 0, 0, 0,
		hWnd, (HMENU)ID_EDIT, gInst, NULL);
	SendDlgItemMessage(hWnd, ID_EDIT, EM_LIMITTEXT, 0, 0);

	return TRUE;
}

//======================================================================
// OpenFileShowEdit
// ファイルを開いてエディットに表示
//======================================================================

BOOL OpenFileShowEdit(HWND hWnd)
{
	OPENFILENAME ofn;
	HANDLE hFile;
	char *buf;
	char szTitle[64];
	DWORD fSizeLow, fSizeHigh;
	DWORD dwAccBytes;

	memset(&ofn, 0, sizeof(OPENFILENAME));
	ofn.lStructSize		= sizeof(OPENFILENAME);
	ofn.hwndOwner		= hWnd;
	ofn.lpstrFilter		= FILE_FILTER;
	ofn.lpstrFile		= path;
	ofn.lpstrFileTitle	= fName;
	ofn.nMaxFile		= MAX_PATH;
	ofn.Flags			= OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
	ofn.lpstrDefExt		= "htm";

	/* 開くダイアログ表示 */
	if(GetOpenFileName(&ofn) == FALSE) {
		return(FALSE);
	}

	/* ファイルを開く */
	hFile = CreateFile(fName, GENERIC_READ,
		0, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == NULL) {
		MessageBox(hWnd, "ファイルを開けませんでした", "開く", MB_ICONEXCLAMATION);
		return(FALSE);
	}

	/* ファイルサイズ取得 */
	fSizeLow = GetFileSize(hFile, &fSizeHigh);
	if(fSizeLow == 0xFFFFFFFF) {
		CloseHandle(hFile);
		MessageBox(hWnd, "ファイルサイズの取得に失敗しました", "開く", MB_ICONEXCLAMATION);
		return(FALSE);
	}

	/* メモリの確保 */
	buf = (char *)LocalAlloc(LPTR, fSizeLow + 1);
	if(buf == NULL) {
		CloseHandle(hFile);
		MessageBox(hWnd, "メモリの確保に失敗しました", "開く", MB_ICONEXCLAMATION);
		return(FALSE);
	}

	/* ファイルの読み込み */
	if(ReadFile(hFile, buf, fSizeLow, &dwAccBytes, NULL) == FALSE) {
		CloseHandle(hFile);
		MessageBox(hWnd, "ファイルの読み込みに失敗しました", "開く", MB_ICONEXCLAMATION);
		return(FALSE);
	}

	/* エディットに表示 */
	Edit_SetText(GetDlgItem(hWnd, ID_EDIT), buf);

	/* メモリの開放 */
	LocalFree(buf);

	/* ウィンドウタイトル変更 */
	wsprintf(szTitle, "%s - [%s]", WINDOW_TITLE, fName);
	SetWindowText(hWnd, szTitle);
	CloseHandle(hFile);

	return(TRUE);
}

//======================================================================
// SaveFile
// ファイルを保存
//======================================================================

BOOL SaveFile(HWND hWnd)
{
	HANDLE hFile;
	DWORD dwAccBytes;
	char *buf;
	char szTitle[64];
	int len;

	/* ファイルを開く */
	hFile = CreateFile(fName, GENERIC_WRITE,
		0, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == NULL) {
		MessageBox(hWnd, "ファイルを開けませんでした", "名前をつけて保存", MB_ICONEXCLAMATION);
		return(FALSE);
	}

	/* エディットから内容を取得 */
	len = GetWindowTextLength(GetDlgItem(hWnd, ID_EDIT));
	buf = (char *)LocalAlloc(LPTR, len);
	GetWindowText(GetDlgItem(hWnd, ID_EDIT), buf, len + 1);
	if(buf == NULL) {
		CloseHandle(hFile);
		MessageBox(hWnd, "メモリの確保に失敗しました", "名前をつけて保存", MB_ICONEXCLAMATION);
		return(FALSE);
	}

	/* ファイルに書き込み */
	if(WriteFile(hFile, buf, strlen(buf), &dwAccBytes, NULL) == FALSE) {
		LocalFree(&buf);
		CloseHandle(hFile);
		MessageBox(hWnd, "ファイルの保存に失敗しました", "名前をつけて保存", MB_ICONEXCLAMATION);
	}

	/* メモリの開放 */
	LocalFree(&buf);

	/* ファイルを閉じる */
	CloseHandle(hFile);

	/* ウィンドウタイトル変更 */
	wsprintf(szTitle, "%s - [%s]", WINDOW_TITLE, fName);
	SetWindowText(hWnd, szTitle);

	/* 変更フラグを解除 */
	SendDlgItemMessage(hWnd, ID_EDIT, EM_SETMODIFY, FALSE, 0);

	return(TRUE);
}

//======================================================================
// GetSaveFileName
// 保存するファイル名取得
//======================================================================

BOOL GetSaveFileName(HWND hWnd)
{
	OPENFILENAME ofn;

	memset(&ofn, 0, sizeof(OPENFILENAME));
	ofn.lStructSize		= sizeof(OPENFILENAME);
	ofn.hwndOwner		= hWnd;
	ofn.lpstrFilter		= FILE_FILTER;
	ofn.lpstrFile		= path;
	ofn.lpstrFileTitle	= fName;
	ofn.nMaxFile		= MAX_PATH;
	ofn.Flags			= OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
	ofn.lpstrDefExt		= "htm";

	/* ダイアログボックスを表示 */
	return(GetSaveFileName(&ofn));
}

//======================================================================
// GetFindText
// 検索文字列取得
//======================================================================

HWND GetFindText(HWND hWnd)
{
	static FINDREPLACE fr;

	memset(&fr, 0, sizeof(FINDREPLACE));
	fr.lStructSize		= sizeof(FINDREPLACE);
	fr.hwndOwner		= hWnd;
	fr.lpstrFindWhat	= szFindWhat;
	fr.wFindWhatLen		= 256;

	return(FindText(&fr));
}

//======================================================================
// FindEditWord
// 文字列を検索
//======================================================================

BOOL FindEditWord(HWND hWnd, LPARAM lParam)
{
	LPFINDREPLACE lpfr;

	lpfr = (LPFINDREPLACE)lParam;

	/* ダイアログボックスを閉じた場合 */
	if(lpfr->Flags & FR_DIALOGTERM) {
		hFind = NULL;
		return(FALSE);
	}
	return(TRUE);
}

//======================================================================
// SetWindowSize
// ウィンドウサイズ設定
//======================================================================

void SetWindowSize(HWND hWnd)
{
	RECT tbClient;
	RECT stClient;
	int tbHeight = 0;
	int stHeight = 0;

	/* ツールバーが表示されてたら高さを獲得 */
	if(IsWindowVisible(GetDlgItem(hWnd, ID_TOOLBAR))) {
		GetWindowRect(GetDlgItem(hWnd, ID_TOOLBAR), &tbClient);
		tbHeight = tbClient.bottom - tbClient.top;
	}

	/* ステータスバーが表示されてたら高さを獲得 */
	if(IsWindowVisible(GetDlgItem(hWnd, ID_STATUS))) {
		GetWindowRect(GetDlgItem(hWnd, ID_STATUS), &stClient);
		stHeight = stClient.bottom - stClient.top;
	}

	GetClientRect(hWnd, &rc);
	MoveWindow(GetDlgItem(hWnd, ID_EDIT),
		0, tbHeight, rc.right, (rc.bottom - tbHeight - stHeight),
		TRUE);
}

//======================================================================
// CheckEditChange
// 内容が変更されているかチェック
//======================================================================

BOOL CheckEditChange(HWND hWnd)
{
	if(SendDlgItemMessage(hWnd, ID_EDIT, EM_GETMODIFY, 0, 0) == FALSE) {
		return(TRUE);
	}
	switch(MessageBox(hWnd, "ファイルの内容が変更されています。\n変更を保存しますか？",
		WINDOW_TITLE, MB_ICONEXCLAMATION | MB_YESNOCANCEL))
	{
		case IDYES:
			SendMessage(hWnd, WM_COMMAND, ID_FILE_SAVE, 0);
			break;
		case IDNO:
			break;
		case IDCANCEL:
			return(FALSE);
	}
	return(TRUE);
}

