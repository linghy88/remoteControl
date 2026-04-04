#pragma once
#include "ThreadPool.h"
#include "EdouyunQueue.h"
#include <map>
#include <winsock2.h>
#include <mswsock.h>
class ThreadBase;
class Client;
class Server;
using PCLIENT = std::shared_ptr<Client>;

enum OperatorLst {
	ENone,
	EAccept,
	ERecv,
	ESend,
	EError
};

class OverlappedParam {
public:
	OVERLAPPED m_overlapped;
	DWORD m_operator; // 操作
	std::vector<char> m_buf; // IO 操作的缓冲区（接收 / 发送数据）。
	ThreadWorker m_worker; // 该 IO 完成后要执行的任务
	Server* m_server;
	Client* m_client;
};

class AcceptOverlapped : public OverlappedParam, ThreadBase {
public:
	AcceptOverlapped();
	int AcceptWorker();
	PCLIENT m_client;
};

class SendOverlapped : public OverlappedParam, ThreadBase {
public:
	SendOverlapped();
	int SendWorker();
};
class RecvOverlapped : public OverlappedParam, ThreadBase {
public:
	RecvOverlapped();
	int RecvWorker();
};
class ErrorOverlapped : public OverlappedParam, ThreadBase {
public:
	ErrorOverlapped();
	int ErrorWorker();
};

class Client {
public:
	Client() :m_isBusy(false) {
		m_sock = WSASocket(PF_INET, SOCK_STREAM, 0, NULL, NULL, WSA_FLAG_OVERLAPPED);
		m_buf.resize(1024);
		memset(&m_laddr, 0, sizeof(m_laddr));
		memset(&m_raddr, 0, sizeof(m_raddr));
	}
	~Client() {
		closesocket(m_sock);
	}
	// 将外部PCLEINT以及携带的参数传递到Client内部
	void SetOverlapped(PCLIENT& ptr) {
		m_overlapped.m_client = ptr;
	}
	operator SOCKET() {
		return m_sock;
	}
	operator PVOID() {
		return &m_buf[0];
	}
	operator LPOVERLAPPED() {
		return &m_overlapped.m_overlapped;
	}
	operator LPDWORD() {
		return &m_received;
	}
	sockaddr_in& GetLocalAddr() {
		return m_laddr;
	}
	sockaddr_in& GetRemoteAddr() {
		return m_raddr;
	}
private:
	SOCKET m_sock;
	std::vector<char> m_buf;
	sockaddr_in m_laddr; // loacl addr
	sockaddr_in m_raddr; // remote addr
	bool m_isBusy;
	AcceptOverlapped m_overlapped;
	DWORD m_received;// 接收数据长度
};

class Server : public ThreadBase
{
public:
	Server(std::string ip = "0.0.0.0", unsigned short port = 8888) : m_pool(10) {
		m_hIocp = INVALID_HANDLE_VALUE;
		m_sock = INVALID_SOCKET;
		m_addr.sin_family = PF_INET;
		m_addr.sin_port = htons(port);
		m_addr.sin_addr.s_addr = inet_addr(ip.c_str());
	}
	bool ActivateService() {
		m_sock = WSASocket(PF_INET, SOCK_STREAM, 0, NULL, NULL, WSA_FLAG_OVERLAPPED);
		SetReuseAddr();
		if (bind(m_sock, (sockaddr*)&m_addr, sizeof(m_addr)) != 0) {
			closesocket(m_sock);
			m_sock = INVALID_SOCKET;
			return false;
		}
		if (listen(m_sock, 3) != 0) {
			closesocket(m_sock);
			m_sock = INVALID_SOCKET;
			return false;
		}
		m_hIocp = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 4);
		if (m_hIocp == NULL) {
			closesocket(m_sock);
			m_sock = INVALID_SOCKET;
			m_hIocp = INVALID_HANDLE_VALUE;
			return false;
		}
		CreateIoCompletionPort((HANDLE)m_sock, m_hIocp, (ULONG_PTR)this, 0);
		m_pool.Invoke();
		m_pool.DispatchWorker(ThreadWorker((ThreadBase*)this, (FUNCTYPE)&Server::threadIocp));
		if (NewAccept()) {
			return true;
		}
		return false;
	}
	bool NewAccept() {
		PCLIENT pClient(new Client());
		pClient->SetOverlapped(pClient);
		m_client.insert(std::pair<SOCKET, PCLIENT>(static_cast<SOCKET>(*pClient), pClient));
		BOOL ret = AcceptEx(m_sock, *pClient, *pClient, 0, sizeof(sockaddr_in) + 16, sizeof(sockaddr_in) + 16, *pClient, *pClient);
		if (ret == FALSE) {
			return false;
		}
		return true;
	}
	~Server() {}
private:
	void SetReuseAddr() {
		int opt = 1;
		// 地址复用
		setsockopt(m_sock, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
	}

	int threadIocp() {
		DWORD transferred = 0;
		ULONG_PTR completionKey = 0;
		OVERLAPPED* lpOverlapped = NULL;
		if (GetQueuedCompletionStatus(m_hIocp, &transferred, &completionKey, &lpOverlapped, INFINITE))
		{
			if (transferred > 0 && completionKey != NULL) {
				OverlappedParam* pOLP = CONTAINING_RECORD(lpOverlapped, OverlappedParam, m_overlapped);
				switch (pOLP->m_operator) {
				case EAccept:
				{
					AcceptOverlapped* pOverL = (AcceptOverlapped*)pOLP;
					m_pool.DispatchWorker(pOverL->m_worker);
					break;
				}
				case ESend:
				{
					SendOverlapped* pOverL = (SendOverlapped*)pOLP;
					m_pool.DispatchWorker(pOverL->m_worker);
					break;
				}
				case ERecv:
				{
					RecvOverlapped* pOverL = (RecvOverlapped*)pOLP;
					m_pool.DispatchWorker(pOverL->m_worker);
					break;
				}
				case EError:
				{
					ErrorOverlapped* pOverL = (ErrorOverlapped*)pOLP;
					m_pool.DispatchWorker(pOverL->m_worker);
					break;
				}
				}
			}
			else {
				return -1;
			}
			return 0;
		}

	}
private:
	ThreadPool m_pool;
	HANDLE m_hIocp;
	SOCKET m_sock;
	sockaddr_in m_addr;
	std::map<SOCKET, std::shared_ptr<Client>> m_client;
	CEdouyunQueue<Client> m_lstClient; // 模板类队列，存放客户端
};

