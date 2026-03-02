#pragma once

// 基本功能头文件，比如：winsock2.h
#include "pch.h" 
#include "framework.h"

// 封装套接字相关功能

class CServerSocket
{
public:
	// 单例模式
	static CServerSocket& getInstance() {
		// 局部静态变量：static保证该对象仅初始化一次，全局唯一，程序退出时自动析构
		static CServerSocket m_instance; // c++11之后，静态变量是线程安全的
		return m_instance;
	}
	bool InitScoket() {
		sockaddr_in serv_adr;
		memset(&serv_adr, 0, sizeof(serv_adr));
		serv_adr.sin_family = AF_INET;
		serv_adr.sin_port = htons(8889);
		serv_adr.sin_addr.s_addr = INADDR_ANY;

		if (bind(m_serv, (sockaddr*)&serv_adr, sizeof(serv_adr)) == -1) {
			return false;
		}

		// 远控只需要一对一
		if (listen(m_serv, 1) == -1) {
			return false;
		}
		return true;
	}

	bool AcceptClient() {
		sockaddr_in clnt_adr;
		int addrlen = sizeof(clnt_adr);
		if (m_clnt = accept(m_serv, (sockaddr*)&clnt_adr, &addrlen)) {
			return false;
		}
		return true;
	}

	int DealCommand() {
		if (m_clnt < 0) return false;
		char buf[1024]{};
		int readlen = 0;
		while (true) {
			if (readlen = recv(m_clnt, buf, sizeof(buf), 0) <= 0) {
				return -1;
			}
			//TODO:处理命令
		}
		return 0;
	}

	bool SendData(const char* pData, int nsize) {
		return send(m_clnt, pData, nsize, 0) > 0 ? true : false;
	}
	
private:
	SOCKET m_serv, m_clnt;

	CServerSocket& operator=(const CServerSocket& ss) = delete; // 赋值构造
	CServerSocket(const CServerSocket& ss) = delete; // 拷贝构造

	CServerSocket() {
		m_clnt = INVALID_SOCKET; // -1
		if (!InitScokEnv()) { 
			MessageBox(NULL, _T("无法初始化套接字环境"), _T("初始化错误"), MB_OK|MB_ICONERROR);
			exit(0);
		}
		m_serv = socket(PF_INET, SOCK_STREAM, 0);
	}

	~CServerSocket() {
		closesocket(m_serv);
		WSACleanup(); // 关闭资源
	}

	BOOL InitScokEnv() {
		WSADATA data; // 准备存储信息的结构体
		if (WSAStartup(MAKEWORD(1, 1), &data) != 0) // 初始化WinSock所有信息
			return FALSE;
		return TRUE;
	} 
};

//extern CServerSocket server; // 声明外部变量（在其它文件定义的）:实现全局

