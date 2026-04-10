#pragma once
#include "ThreadPool.h"
#include "EdouyunQueue.h"
#include "ServerSocket.h"
#include "Command.h"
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

// 用于继承，供派生类访问
class OverlappedParam {
public:
	OVERLAPPED m_overlapped;
	DWORD m_operator; // 操作
	std::vector<char> m_buf; // IO 操作的缓冲区（接收 / 发送数据）。
	ThreadWorker m_worker; // 该 IO 完成后要执行的任务
	Server* m_server;
	Client* m_client;
	WSABUF m_wsaBuf; // WSARecv参数
};

class AcceptOverlapped : public OverlappedParam, ThreadBase {
public:
	AcceptOverlapped();
	int AcceptWorker();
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

// Client 类本质上是一个被动的数据载体（上下文）：Socket 句柄、接收缓冲区、发送队列
class Client : public ThreadBase {
public:
	Client() :
		m_isBusy(false), m_flag(0),
		m_received(0), m_used(0),
		m_acceptOLP(new AcceptOverlapped()),
		m_recvOLP(new RecvOverlapped()),
		m_sendOLP(new SendOverlapped()),
		m_isSending(false)
	{
		m_sock = WSASocket(PF_INET, SOCK_STREAM, 0, NULL, NULL, WSA_FLAG_OVERLAPPED);
		m_buf.resize(1024);
		memset(&m_laddr, 0, sizeof(m_laddr));
		memset(&m_raddr, 0, sizeof(m_raddr));
		m_ioCount = 1;		
	}
	~Client();
	// 将外部PCLEINT以及携带的参数传递到Client内部
	void SetOverlapped(PCLIENT& ptr);
	operator SOCKET() {
		return m_sock;
	}
	operator PVOID() {
		return m_buf.data();
	}
	operator LPOVERLAPPED() {
		return &m_acceptOLP->m_overlapped;
	}
	LPWSAOVERLAPPED SendOLP();
	LPWSAOVERLAPPED RecvOLP();
	operator LPDWORD() {
		return &m_received;
	}
	LPWSABUF RecvWsaBuf() {
		return &m_recvOLP->m_wsaBuf;
	}
	LPWSABUF SendWsaBuf() {
		return &m_sendOLP->m_wsaBuf;
	}
	DWORD& GetFlag() {
		return m_flag;
	}
	size_t GetBufSize()const { return m_buf.size(); }
	sockaddr_in& GetLocalAddr() { return m_laddr; }
	sockaddr_in& GetRemoteAddr() { return m_raddr; }
	int PrepareSend();
	void TriggerNextSend();
	int DealComman();
	void AddIO() { ++m_ioCount; }
	void ReleaseIO();  // 只用当引用计数减为0，没有异步调用，才delete共享指针的占有
	void SafeClose(); // 关闭套接字，调用ReleaseIO，安全删除map里面的Client
	std::atomic<int> m_ioCount;
private:
	SOCKET m_sock;
	std::vector<char> m_buf;
	sockaddr_in m_laddr; // loacl addr
	sockaddr_in m_raddr; // remote addr
	bool m_isBusy;
	std::shared_ptr<AcceptOverlapped> m_acceptOLP;
	std::shared_ptr<SendOverlapped> m_sendOLP;
	std::shared_ptr<RecvOverlapped> m_recvOLP;
	DWORD m_received;// 接收数据长度
	size_t m_used; // 缓冲区已经使用的大小
	DWORD m_flag; // WSARecv标志
	DataQueue<CPacket> m_sendPack; // 待发送的Pack
	DataQueue<CPacket> m_recvPack; // 接收到的Pack
	//std::list<CPacket> m_sendPack; // 待发送的Pack
	//std::list<CPacket> m_recvPack; // 接收到的Pack
	std::atomic<bool> m_isSending;	
};

class Server : public ThreadBase
{
public:
	Server(std::string ip = "0.0.0.0", unsigned short port = 8889) : m_pool(10) {
		m_hIocp = INVALID_HANDLE_VALUE;
		m_sock = INVALID_SOCKET;
		m_addr.sin_family = PF_INET;
		m_addr.sin_port = htons(port);
		m_addr.sin_addr.s_addr = inet_addr(ip.c_str());
	}
	bool ActivateService(); // 激活服务器
	~Server();
	bool NewAccept(); // 新连接建立
	void BindSocket(SOCKET s);
	void RemoveClient(Client* pclient); // 清理接口
private:
	void SetReuseAddr() {
		int opt = 1;
		// 地址复用
		setsockopt(m_sock, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
	}
	// 获取IOCP状态，执行对应的响应操作
	int threadIocp();	
private:
	ThreadPool m_pool;
	HANDLE m_hIocp;
	SOCKET m_sock;
	sockaddr_in m_addr;
	std::map<Client*, std::shared_ptr<Client>> m_client;
	//CEdouyunQueue<PCLIENT> m_lstClient; // 模板类队列，存放客户端
	size_t m_used; // 缓冲区大小
	std::mutex m_mtx;
};

