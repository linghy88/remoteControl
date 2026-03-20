// RemoteClient.cpp: 定义应用程序的类行为。
#include "pch.h"          // 预编译头必须最前
#include "framework.h"
#include "RemoteClient.h"
#include "ClientController.h"

// ========== 全局启用 DEBUG_NEW（自定义代码生效） ==========
#ifdef _DEBUG
#define new DEBUG_NEW  // 仅对后续自定义代码生效
#endif

// CRemoteClientApp
BEGIN_MESSAGE_MAP(CRemoteClientApp, CWinApp)
	ON_COMMAND(ID_HELP, &CWinApp::OnHelp)
END_MESSAGE_MAP()

// CRemoteClientApp 构造
CRemoteClientApp::CRemoteClientApp()
{
	m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_RESTART;
}

// 唯一的 CRemoteClientApp 对象
CRemoteClientApp theApp;

// CRemoteClientApp 初始化
BOOL CRemoteClientApp::InitInstance()
{
	// 1. 启用 CRT + MFC 内存检测（核心配置）
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	_CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_DEBUG); // 强制输出到调试窗口
	AfxEnableMemoryTracking(TRUE); // MFC 内存跟踪

	//_CrtSetBreakAlloc(987); // 替换成你报告里的重点ID，比如988、987

	// 2. 临时恢复原始 new（解决 CShellManager 编译错误）
#pragma push_macro("new")
#undef new

// MFC 公共控件初始化
	INITCOMMONCONTROLSEX InitCtrls;
	InitCtrls.dwSize = sizeof(InitCtrls);
	InitCtrls.dwICC = ICC_WIN95_CLASSES;
	InitCommonControlsEx(&InitCtrls);

	CWinApp::InitInstance();
	AfxEnableControlContainer();

	// ✅ MFC 类用原始 new，无编译错误
	CShellManager* pShellManager = new CShellManager;

	CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManagerWindows));
	SetRegistryKey(_T("应用程序向导生成的本地应用程序"));

	// 3. 恢复 DEBUG_NEW（自定义代码继续检测）
#pragma pop_macro("new")

// ✅ 自定义代码：DEBUG_NEW 生效，可定位泄漏
	CClientController::getInstance().InitController();
	INT_PTR nResponse = CClientController::getInstance().Invoke(m_pMainWnd);
	if (nResponse == IDOK)
	{
		// TODO: 处理确定逻辑
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: 处理取消逻辑
	}
	else if (nResponse == -1)
	{
		TRACE(traceAppMsg, 0, "警告: 对话框创建失败，应用程序将意外终止。\n");
		TRACE(traceAppMsg, 0, "警告: 如果您在对话框上使用 MFC 控件，则无法 #define _AFX_NO_MFC_CONTROLS_IN_DIALOGS。\n");
	}

	// 清理 MFC 类对象
	if (pShellManager != nullptr)
	{
		delete pShellManager;
	}


#if !defined(_AFXDLL) && !defined(_AFX_NO_MFC_CONTROLS_IN_DIALOGS)
	ControlBarCleanUp();
#endif

	return FALSE;
}