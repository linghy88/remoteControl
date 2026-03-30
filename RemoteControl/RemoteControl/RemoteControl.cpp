// RemoteControl.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include "pch.h"
#include "framework.h"
#include "RemoteControl.h"
#include "ServerSocket.h"
#include <direct.h>
#include "Command.h"
#include "Tool.h"
#include <conio.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CWinApp theApp;
using namespace std;
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "ole32.lib")   

/*
CreateIoCompletionPort(
	_In_ HANDLE FileHandle,                // 要关联的I/O句柄
	_In_opt_ HANDLE ExistingCompletionPort,// 已存在的IOCP句柄；NULL:创建新的
	_In_ ULONG_PTR CompletionKey,          // 自定义完成键（关联数据）
	_In_ DWORD NumberOfConcurrentThreads   // 并发线程数
);
*/
enum
{
	IocpListEmpty,
	IocpListPush,
	IocpListPop
};

typedef struct IocpParam
{
	int nOperator; // 操作
	std::string strData; // 数据
	_beginthread_proc_type cbFunc; // 回调
	IocpParam(int op, const char* pData, _beginthread_proc_type cb = nullptr) {
		nOperator = op;
		strData = pData;
		cbFunc = cb;
	}
	IocpParam() {
		nOperator = -1;
		cbFunc = nullptr;
	}
}IOCP_PARAM;

std::list<std::string> lstString;

void threadQueue(HANDLE hiocp)
{
	DWORD dwTransformed = 0;
	ULONG_PTR CompeletionKey = 0;
	OVERLAPPED* pOverLapped = NULL;
	// 无限等待线程事件通知,获取数据状态
	while (GetQueuedCompletionStatus(hiocp, &dwTransformed, &CompeletionKey, &pOverLapped, INFINITE)) {
		if (dwTransformed == 0 || CompeletionKey == 0) {
			printf("thread is perpare to exit!");
			break;
		}
		IOCP_PARAM* pParam = (IOCP_PARAM*)CompeletionKey;
		if (pParam->nOperator == IocpListPush) {
			lstString.push_back(pParam->strData);
		}
		else if (pParam->nOperator == IocpListPop) {
			std::string* pStr = NULL;
			if (lstString.size() > 0) {
				pStr = new std::string(lstString.front());
				lstString.pop_front();
			}
			if (pParam->cbFunc) {
				pParam->cbFunc(pStr);
			}
		}
		else if (pParam->nOperator == IocpListEmpty) {
			lstString.clear();
		}
		delete pParam;
	}
}

void threadQueueEntry(HANDLE hiocp) {
	threadQueue(hiocp); // 确保线程函数正确析构，防止内存泄漏
	_endthread();
}

void func(void* arg) {
	std::string* pstr = (std::string*)arg;
	if (pstr != nullptr) {
		printf("pop from list%s:\r\n", pstr->c_str());
		delete pstr; // 通过new传进来的
	}
	else {
		printf("list is empty\r\n");
	}
}

int  main()
{
	if (!CTool::Init()) return 1;
	printf("press any key to exit ... \r\n");
	HANDLE hIoCP = INVALID_HANDLE_VALUE; // Input/Output Compeletion Port	
	// 创建iocp;由于目前使用的是队列，所以线程参数设置为1；也可以设置为多个线程；
	// 与epoll不同，epoll通常只使用一个线程来监听所有事件
	hIoCP = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, NULL, 1);
	HANDLE hTread = (HANDLE)_beginthread(threadQueueEntry, 0, hIoCP);
	
	ULONGLONG tick = GetTickCount64();
	ULONGLONG tick0 = GetTickCount64();
	while (_kbhit() == 0) { // 没有有键盘按下
		// 按时投递消息
		if (GetTickCount64() - tick0 > 1300) {
			PostQueuedCompletionStatus(hIoCP, sizeof(IOCP_PARAM), (ULONG_PTR)new IOCP_PARAM(IocpListPop, "hello world!",func), NULL);
			tick0 = GetTickCount64();
		}
		if (GetTickCount64() - tick > 2000) {
			PostQueuedCompletionStatus(hIoCP, sizeof(IOCP_PARAM), (ULONG_PTR)new IOCP_PARAM(IocpListPush, "hello world!"), NULL);
			tick = GetTickCount64();
		}
	}
	if (hIoCP == NULL) { // 结束标识
		PostQueuedCompletionStatus(hIoCP, NULL, NULL, 0); // 唤醒阻塞的IOCP线程
		WaitForSingleObject(hTread, INFINITE); // 等待线程结束
	}
	CloseHandle(hTread);
	printf("exit done...\r\n");
	exit(0);
	//if (CTool::IsAdmin()) { // 是否为管理员
	//	if (!CTool::Init()) return 1;
	//	if (CTool::IsAutoInvoke() == true) { // 开机启动
	//		CCommand CCmd;
	//		int ret = CServerSocket::getInstance().Run(&CCommand::RunCommand, &CCmd);
	//		switch (ret) {
	//		case -1:
	//			MessageBox(NULL, _T("网络初始化失败，请检查网络状态！"), _T("错误"), MB_OK | MB_ICONERROR);
	//			break;
	//		case -2:
	//			MessageBox(NULL, _T("多次接入用户失败，结束程序！"), _T("错误"), MB_OK | MB_ICONERROR);
	//			break;
	//		}
	//	}
	//}
	//else {
	//	// 以管理员身份运行
	//	if (!CTool::RunAsAdmin()) {
	//		CTool::ShowError();
	//		return 1;
	//	}		
	//}
	return 0;
}
