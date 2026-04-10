#pragma once
class CTool
{
public:
	static void dump(BYTE* pData, size_t nsize) {
		std::string strOut;
		for (int i = 0; i < nsize; ++i) {
			char buf[8]{};
			if (i > 0 && (i % 15) == 0) strOut += "\n";
			snprintf(buf, sizeof(buf), "%02X ", pData[i] & 0xFF);
			strOut += buf;
		}
		strOut += "\n";
		OutputDebugStringA(strOut.c_str());
	}

	// 通过修改开启启动文件夹实现开机启动；
	// 也可以通过修改注册表实现开机自启（未实现）
	static bool IsAutoInvoke() {
		HRESULT hrCom = CoInitialize(NULL);
		TCHAR szStartupDir[MAX_PATH] = { 0 };
		HRESULT hr = SHGetFolderPath(NULL, CSIDL_STARTUP | CSIDL_FLAG_CREATE, NULL, 0, szStartupDir);
		if (FAILED(hr)) {
			CString strError;
			strError.Format(_T("获取并创建系统启动文件夹失败！\n错误码: 0x%08X"), hr);
			MessageBox(NULL, strError, _T("调试信息"), MB_ICONERROR);
			if (SUCCEEDED(hrCom)) { CoUninitialize(); }
			return false;
		}
		TCHAR szCurrentExe[MAX_PATH] = { 0 };
		GetModuleFileName(NULL, szCurrentExe, MAX_PATH);
		CString strExeName = PathFindFileName(szCurrentExe);
		CString strTargetSysPath = CString(szStartupDir) + _T("\\") + strExeName;
		if (PathFileExists(strTargetSysPath)) {
			MessageBox(NULL, _T("该程序已在开机启动目录中，无需重复设置。即将直接运行。"), _T("调试信息"), MB_OK | MB_ICONINFORMATION);
			if (SUCCEEDED(hrCom)) { CoUninitialize(); }
			return true;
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
				return false;
			}
			else {
				MessageBox(NULL, _T("成功加入开机启动！"), _T("提示"), MB_OK | MB_ICONINFORMATION);
			}
		}
		else if (ret == IDCANCEL) {
			if (SUCCEEDED(hrCom)) { CoUninitialize(); }
			return false;
		}
		if (SUCCEEDED(hrCom))   {
			CoUninitialize();
		}
		return true;
	}

	static void ShowError() {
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
	static bool IsAdmin() {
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
		return true;
	}

	static bool RunAsAdmin() {
		STARTUPINFO si = { 0 };
		PROCESS_INFORMATION pi = { 0 };
		TCHAR sPath[MAX_PATH] = _T("");
		GetModuleFileName(NULL, sPath, MAX_PATH);
		BOOL ret = CreateProcessWithLogonW(_T("Administrator"), NULL, NULL, LOGON_WITH_PROFILE, NULL,
			(LPWSTR)(LPCWSTR)sPath, CREATE_UNICODE_ENVIRONMENT, NULL, NULL, &si, &pi);
		if (ret == false) {
			ShowError();
			MessageBox(NULL, _T("创建进程失败"), _T("程序错误"), 0);
			return false;
		}
		WaitForSingleObject(pi.hProcess, INFINITE);// 等待进程结束
		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);
		return true;
	}

	// 初始化MFC命令行项目
	static bool Init() {
		HMODULE hModule = ::GetModuleHandle(nullptr);
		if (hModule == nullptr) {
			// 初始化 MFC 并在失败时显示错误
			wprintf(L"错误: MFC 初始化失败\n");
			return false;
		}
		if (!AfxWinInit(hModule, nullptr, ::GetCommandLine(), 0)) {
			wprintf(L"错误: GetModuleHandle 失败\n");
			return false;
		}
		return true;
	}
};

