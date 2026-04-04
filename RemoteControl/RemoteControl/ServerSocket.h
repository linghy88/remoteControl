#pragma once

// 基本功能头文件，比如：winsock2.h
#include "pch.h" 
#include "framework.h"
#include "Packet.h"
#include <vector>
#include <list>

using SOCKET_CALLBACK = void(*)(void*, int, std::list<CPacket>&, CPacket&); // 回调函数

class CServerSocket
{
public:
	// 单例模式
	static CServerSocket& getInstance() {
		// 局部静态变量：static保证该对象仅初始化一次，全局唯一，程序退出时自动析构
		static CServerSocket m_instance; // c++11之后，静态变量是线程安全的
		return m_instance;
	}

	// 将网络层封装
	int Run(SOCKET_CALLBACK callback, void* arg, short port = 8889) {
		m_arg = arg;
		m_callBack = callback;
		bool res = InitScoket();
		int count = 0;
		if (res == false) return -1;
		while (true) { // Accept
			if(AcceptClient() == false) {
				if (count == 3) return -2;
				count++;
			}
			int ret = DealCommand(); // 接收数据，解包
			std::list<CPacket> lstPackets;
			if (ret > 0) {
				m_callBack(arg, ret,lstPackets,m_pack);
				while (lstPackets.size() > 0) {
					TRACE("lstPackets.size:%d\r\n", lstPackets.size());
					SendData(lstPackets.front()); // 发送包
					lstPackets.pop_front(); // 删除包
				}
				CloseClient();
			}
		}
		//CloseClient();
		return 0;
	}

	bool SendData(const char* pData, int nsize) {
		if (m_clnt == -1) return false;
		return send(m_clnt, pData, nsize, 0) > 0 ? true : false;
	}

	bool SendData(CPacket& pack) {
		if (m_clnt == -1) return false;
		return send(m_clnt, pack.GetData(), pack.nLength + 6, 0) > 0 ? true : false;
	}
	
	void CloseClient() {
		TRACE("用户断开：%d\r\n", m_clnt);
		closesocket(m_clnt);
		m_clnt = INVALID_SOCKET;
	}

protected:
	bool InitScoket() {
		sockaddr_in serv_adr;
		memset(&serv_adr, 0, sizeof(serv_adr));
		serv_adr.sin_family = AF_INET;
		serv_adr.sin_port = htons(8889);
		serv_adr.sin_addr.s_addr = INADDR_ANY;
		if (bind(m_serv, (sockaddr*)&serv_adr, sizeof(serv_adr)) == -1) {
			TRACE("bind error\r\n");
			return false;
		}
		// 远控只需要一对一
		if (listen(m_serv, 1) == -1) {
			TRACE("listen error\r\n");
			return false;
		}
		return true;
	}

	bool AcceptClient() {
		sockaddr_in clnt_adr;
		memset(&clnt_adr, 0, sizeof(clnt_adr));
		int addrlen = sizeof(clnt_adr);
		if ((m_clnt = accept(m_serv, (sockaddr*)&clnt_adr, &addrlen)) < 0) {
			return false;
		}
		TRACE("新用户加入：%d\r\n", m_clnt);
		return true;
	}

#define BUF_SIZE 4096
	int DealCommand() {
		if (m_clnt == -1) return -1;
		char* buf = new char[BUF_SIZE];
		memset(buf, 0, BUF_SIZE);
		size_t index = 0; // 记录缓冲区数据长度
		while (true) {
			int readlen = 0;
			if ((readlen = recv(m_clnt, buf + index, static_cast<int>(BUF_SIZE - index), 0)) <= 0) {
				delete[] buf;
				return -1;
			}
			index += readlen;
			readlen = (int)index;
			m_pack = CPacket((BYTE*)buf, readlen); // readlen = 解包使用的长度
			// 解析成功
			if (readlen > 0) {
				// mommove相比于memcpy可以安全处理重叠区域
				// 将没有使用的空间移动到buf前端，即清除使用的空间
				if (index - readlen > 0)
					memmove(buf, buf + readlen, index - readlen);
				index -= readlen;
				delete[] buf;
				return m_pack.sCmd;
			}
			// 超出缓冲区
			if (index >= BUF_SIZE) {
				delete[] buf;
				return -1;
			}
		}
	}

private:
	SOCKET_CALLBACK m_callBack;
	void* m_arg;

	SOCKET m_serv, m_clnt;
	CPacket m_pack;
	std::vector<char> m_buffer;
	CServerSocket& operator=(const CServerSocket& ss) = delete; // 赋值构造
	CServerSocket(const CServerSocket& ss) = delete; // 拷贝构造

	CServerSocket() {
		m_clnt = INVALID_SOCKET; // -1
		if (!InitScokEnv()) {
			MessageBox(NULL, _T("无法初始化套接字环境"), _T("初始化错误"), MB_OK | MB_ICONERROR);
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
		if (WSAStartup(MAKEWORD(2, 2), &data) != 0) // 初始化WinSock所有信息
			return FALSE;
		return TRUE;
	}
};

