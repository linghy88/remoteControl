// RemoteControl.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include "pch.h"
#include "framework.h"
#include "RemoteControl.h"
#include "ServerSocket.h"
#include <direct.h>
#include "Command.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// 唯一的应用程序对象
// 测试
CWinApp theApp;

using namespace std;


#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "ole32.lib")   

void IsAutoInvoke() {
	HRESULT hrCom = CoInitialize(NULL);

	TCHAR szStartupDir[MAX_PATH] = { 0 };

	// 【关键修复】: 添加 CSIDL_FLAG_CREATE，强制系统创建不存在的启动目录
	HRESULT hr = SHGetFolderPath(NULL, CSIDL_STARTUP | CSIDL_FLAG_CREATE, NULL, 0, szStartupDir);
	if (FAILED(hr)) {
		CString strError;
		strError.Format(_T("获取并创建系统启动文件夹失败！\n错误码: 0x%08X"), hr);
		MessageBox(NULL, strError, _T("调试信息"), MB_ICONERROR);
		if (SUCCEEDED(hrCom)) { CoUninitialize(); }
		return;
	}

	TCHAR szCurrentExe[MAX_PATH] = { 0 };
	GetModuleFileName(NULL, szCurrentExe, MAX_PATH);

	CString strExeName = PathFindFileName(szCurrentExe);

	CString strTargetSysPath = CString(szStartupDir) + _T("\\") + strExeName;

	if (PathFileExists(strTargetSysPath)) {
		MessageBox(NULL, _T("该程序已在开机启动目录中，无需重复设置。即将直接运行。"), _T("调试信息"), MB_OK | MB_ICONINFORMATION);
		if (SUCCEEDED(hrCom)) { CoUninitialize(); }
		return;
	}

	CString strInfo = _T("该程序只允许用于合法用途\n")
		_T("继续运行该程序，将使得当前电脑处于被监控状态!\n")
		_T("如果你不希望这样，请按“取消”按钮，退出程序.\n")
		_T("按下“是”按钮，该程序将被加入开机启动项，并随系统启动而自动运行！\n")
		_T("按下“否”按钮，程序只运行一次，不会在系统内留下任何东西！\n");

	int ret = MessageBox(NULL, strInfo, _T("警告"), MB_YESNOCANCEL | MB_ICONWARNING | MB_TOPMOST);

	if (ret == IDYES) {
		if (!CopyFile(szCurrentExe, strTargetSysPath, FALSE)) {
			CString strError;
			strError.Format(_T("复制文件到开机启动目录失败！\n错误码: %d"), GetLastError());
			MessageBox(NULL, strError, _T("错误"), MB_ICONERROR | MB_TOPMOST);
			exit(0);
		}
		else {
			MessageBox(NULL, _T("成功加入开机启动！"), _T("提示"), MB_OK | MB_ICONINFORMATION);
		}
	}
	else if (ret == IDCANCEL) {
		if (SUCCEEDED(hrCom)) { CoUninitialize(); }
		exit(0);
	}

	if (SUCCEEDED(hrCom)) {
		CoUninitialize();
	}
}
void ShowError() {
	LPWSTR lpMessageBuf = NULL;
	FormatMessage(
		FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_ALLOCATE_BUFFER,
		NULL, GetLastError(),
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
		(LPWSTR)&lpMessageBuf, 0, NULL);
	OutputDebugString(lpMessageBuf);
	LocalFree(lpMessageBuf);
}

// 判断是否是管理员
bool IsAdmin() {
	HANDLE hToken = NULL; // 使用Token（句柄）来检查
	if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
		ShowError();
		return false;
	}
	TOKEN_ELEVATION eve; // 提权TOKEN
	DWORD len = 0;
	if (GetTokenInformation(hToken, TokenElevation, &eve, sizeof(len), &len) == false) { // 检查信息
		ShowError();
		return false;
	}
	CloseHandle(hToken);
	if (len == sizeof(eve))
		return eve.TokenIsElevated;// 提权成功
	printf("length of tokeninformation=%d\n", len);
	return false;
}

void RunAsAdmin() {
	HANDLE hToken = NULL;
	BOOL ret = LogonUser(L"Administrator", NULL, NULL, LOGON32_LOGON_INTERACTIVE, LOGON32_PROVIDER_DEFAULT, &hToken);
	if (!ret) {
		MessageBox(NULL, _T("登陆错误"), _T("程序错误"), 0);
		ShowError();
		exit(0);
	}
	OutputDebugString(L"Login administrator success!\r\n");
	STARTUPINFO si = { 0 };
	PROCESS_INFORMATION pi = { 0 };
	TCHAR sPath[MAX_PATH] = _T("");
	GetCurrentDirectory(MAX_PATH, sPath);
	CString strCmd = sPath;
	strCmd += _T("\\RemoteControl.exe");
	ret = CreateProcessWithTokenW(hToken, LOGON_WITH_PROFILE, NULL, (LPWSTR)(LPCWSTR)strCmd, CREATE_UNICODE_ENVIRONMENT, NULL, NULL, &si, &pi);
	ret = CreateProcessWithLogonW(_T("Administrator"), NULL, NULL, LOGON_WITH_PROFILE, NULL, 
		(LPWSTR)(LPCWSTR)strCmd, CREATE_UNICODE_ENVIRONMENT, NULL, NULL, &si, &pi);
	CloseHandle(hToken);
	if (ret == false) {
		ShowError();
		MessageBox(NULL, _T("创建进程失败"), _T("程序错误"), 0);
		exit(0);
	}
	WaitForSingleObject(pi.hProcess, INFINITE);// 等待进程结束
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
}

int  main()
{

	int nRetCode = 0;
	HMODULE hModule = ::GetModuleHandle(nullptr);

	if (hModule != nullptr)
	{
		// 初始化 MFC 并在失败时显示错误
		if (!AfxWinInit(hModule, nullptr, ::GetCommandLine(), 0))
		{
			// TODO: 在此处为应用程序的行为编写代码。
			wprintf(L"错误: MFC 初始化失败\n");
			nRetCode = 1;
		}
		else
		{
			if (IsAdmin()) {
				MessageBox(NULL, _T("管理员"), _T("用户状态"), 0);
			}
			else {
				RunAsAdmin();
				MessageBox(NULL, _T("普通用户"), _T("用户状态"), 0);
				return nRetCode;
			}
			CCommand CCmd;
			IsAutoInvoke();
			int ret = CServerSocket::getInstance().Run(&CCommand::RunCommand, &CCmd);
			switch (ret) {
			case -1:
				MessageBox(NULL, _T("网络初始化失败，请检查网络状态！"), _T("错误"), MB_OK | MB_ICONERROR);
				exit(0);
			case -2:
				MessageBox(NULL, _T("多次接入用户失败，结束程序！"), _T("错误"), MB_OK | MB_ICONERROR);
				exit(0);
			}
		}
	}
	else
	{
		// TODO: 更改错误代码以符合需要
		wprintf(L"错误: GetModuleHandle 失败\n");
		nRetCode = 1;
	}
	return nRetCode;
}
