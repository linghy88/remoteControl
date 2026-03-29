// RemoteControl.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include "pch.h"
#include "framework.h"
#include "RemoteControl.h"
#include "ServerSocket.h"
#include <direct.h>
#include "Command.h"
#include "Tool.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CWinApp theApp;
using namespace std;
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "ole32.lib")   

int  main()
{
	if (CTool::IsAdmin()) { // 是否为管理员
		if (!CTool::Init()) return 1;
		if (CTool::IsAutoInvoke() == true) { // 开机启动
			CCommand CCmd;
			int ret = CServerSocket::getInstance().Run(&CCommand::RunCommand, &CCmd);
			switch (ret) {
			case -1:
				MessageBox(NULL, _T("网络初始化失败，请检查网络状态！"), _T("错误"), MB_OK | MB_ICONERROR);
				break;
			case -2:
				MessageBox(NULL, _T("多次接入用户失败，结束程序！"), _T("错误"), MB_OK | MB_ICONERROR);
				break;
			}
		}
	}
	else {
		// 以管理员身份运行
		if (!CTool::RunAsAdmin()) {
			CTool::ShowError();
			return 1;
		}		
	}
	return 0;
}
