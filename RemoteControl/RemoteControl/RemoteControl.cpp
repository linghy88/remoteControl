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
#include "EdouyunQueue.h"
#include <MSWSock.h>
#include <WinSock2.h>
#include "Server.h"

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

struct COverLapped {
	DWORD m_operator;
	char m_buffer[4096]{};
	OVERLAPPED m_overLapped;
	COverLapped() {
		m_operator = 0;
		memset(m_buffer, 0, sizeof(m_buffer));
		memset(&m_overLapped, 0, sizeof(m_overLapped));
	}
};

void iocp() {

	Server server;
	server.ActivateService();
	getchar();
	//	// 1.创建套接字
	//	SOCKET sock = WSASocket(AF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
	//	if (sock == INVALID_SOCKET) {
	//		CTool::ShowError();
	//		return;
	//	}
	//	// 2.创建完成端口映射
	//	HANDLE hIocp = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, sock, 4);
	//	SOCKET client = WSASocket(AF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
	//	// 3.绑定
	//	CreateIoCompletionPort((HANDLE)sock, hIocp, 0, 0);
	//	sockaddr_in addr;
	//	addr.sin_family = PF_INET;
	//	addr.sin_port = 8888;
	//	addr.sin_addr.s_addr = inet_addr("0.0.0.0");
	//	bind(sock, (sockaddr*)&addr, sizeof(addr));
	//	listen(sock, 5);
	//
	//	COverLapped col;
	//	col.m_operator = 1;// accept:注册操作
	//	DWORD received = 0; // 接收的数据(长度)
	//	// 通过成员的地址，GetQueuedCompletionStatus可以获得完整对象的指针（内置的HANDLE起作用）
	//	// AcceptEx：异步操作accept
	//	if (!AcceptEx(sock, client, col.m_buffer, 0, sizeof(sockaddr_in) + 16,
	//		sizeof(sockaddr_in) + 16,&received, &col.m_overLapped)) {
	//		CTool::ShowError();
	//	}
	//
	//	while (true) {
	//		LPOVERLAPPED pOverlapped = NULL;
	//		DWORD transferred = 0;
	//		ULONGLONG key = 0;
	//		if (GetQueuedCompletionStatus(hIocp, &transferred, &key, &pOverlapped, INFINITE)) {
	//			// 获取自定义的COverLapped类的指针，通过成员变量的偏移查找
	//			COverLapped* pcol = CONTAINING_RECORD(pOverlapped, COverLapped, m_overLapped);
	//			switch (pcol->m_operator) {
	//			case 1:
	//				// TODO:处理accept
	//				;
	//			}
	//		}
	//	}
}
int  main()
{
	if (!CTool::Init()) return 1;
	CServerSocket::getInstance();
	iocp();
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
