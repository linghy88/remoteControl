#include "pch.h"
#include "Server.h"
#include "Tool.h"
#pragma warning(disable:4407)

bool Server::ActivateService() {
	WSADATA WSAData;
	WSAStartup((2, 2), &WSAData);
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
	// 绑定服务端套接字到IOCP
	CreateIoCompletionPort((HANDLE)m_sock, m_hIocp, (ULONG_PTR)this, 0);
	m_pool.Invoke(); // 初始化线程池
	m_pool.DispatchWorker(ThreadWorker((ThreadBase*)this, (FUNCTYPE)&Server::threadIocp));
	if (NewAccept()) {
		return true;
	}
	return false;
}

AcceptOverlapped::AcceptOverlapped() {
	m_operator = EAccept;
	m_worker = ThreadWorker(this, (FUNCTYPE)&AcceptOverlapped::AcceptWorker);
	memset(&m_overlapped, 0, sizeof(m_overlapped));
	m_buf.resize(1024);
	m_server = nullptr;
	m_wsaBuf.buf = NULL;
	m_wsaBuf.len = 0;
}

int AcceptOverlapped::AcceptWorker() {
	INT lLength = 0, rLength = 0;
	if (m_client->GetBufSize() > 0) {
		sockaddr* plocal = nullptr, * premote = nullptr;
		GetAcceptExSockaddrs(*m_client, 0, sizeof(sockaddr_in) + 16, sizeof(sockaddr_in) + 16,
			(sockaddr**)&plocal, &lLength, (sockaddr**)&premote, &rLength);
		memcpy(&m_client->GetLocalAddr(), plocal, sizeof(sockaddr_in));
		memcpy(&m_client->GetRemoteAddr(), premote, sizeof(sockaddr_in));

		m_server->BindSocket((SOCKET)*m_client); // 将客户端套接字绑定到服务端,这样才能接收到recv信息
		// 只是用来异步消息投递，并没进行真正的接收
		// 使用的是RecvOLP,在iocp解析中,会通过OVERLAPPED解析出操作:ERecv
		m_client->AddIO();
		int ret = WSARecv((SOCKET)*m_client, m_client->RecvWsaBuf(), 1, (LPDWORD)*m_client, &m_client->GetFlag(), m_client->RecvOLP(), NULL);
		CTool::dump((BYTE*)m_client->RecvWsaBuf()->buf, m_client->RecvWsaBuf()->len);
		if (ret == SOCKET_ERROR && (WSAGetLastError() != WSA_IO_PENDING)) {
			m_client->ReleaseIO();
			m_client->SafeClose();
			TRACE("ret = %d,error:%s\r\n", ret, GetLastError());
		}
		// 向队列投递一个异步accept
		if (m_server->NewAccept() == FALSE) {
			return -2;
		}
		m_client->ReleaseIO(); // 消耗AcceptEx的IO
	}
	return 0;
}

SendOverlapped::SendOverlapped() {
	m_operator = ESend;
	m_worker = ThreadWorker(this, (FUNCTYPE)&SendOverlapped::SendWorker);
	memset(&m_overlapped, 0, sizeof(m_overlapped));
	m_buf.resize(1024);
	m_wsaBuf.buf = NULL;
	m_wsaBuf.len = 0;
}

int SendOverlapped::SendWorker() {
	m_client->TriggerNextSend();
	m_client->ReleaseIO();
	return 0;
}

RecvOverlapped::RecvOverlapped() {
	m_operator = ERecv;
	m_worker = ThreadWorker(this, (FUNCTYPE)&RecvOverlapped::RecvWorker);
	memset(&m_overlapped, 0, sizeof(m_overlapped));
	m_buf.resize(1024);
	m_wsaBuf.buf = NULL;
	m_wsaBuf.len = 0;
}

int RecvOverlapped::RecvWorker() {
	m_client->PrepareSend();
	m_client->ReleaseIO(); // 消耗本次 WSARecv 触发的计数
	return 0;
}

ErrorOverlapped::ErrorOverlapped() {
	m_operator = EError;
	m_worker = ThreadWorker(this, (FUNCTYPE)&ErrorOverlapped::ErrorWorker);
	memset(&m_overlapped, 0, sizeof(m_overlapped));
	m_buf.resize(1024);
	m_wsaBuf.buf = NULL;
	m_wsaBuf.len = 0;
}
int ErrorOverlapped::ErrorWorker() {
	//TODO
	return 0;
}

LPWSAOVERLAPPED Client::SendOLP()
{
	return &m_sendOLP->m_overlapped;
}

LPWSAOVERLAPPED Client::RecvOLP()
{
	return &m_recvOLP->m_overlapped;
}

#define BUF_SIZE 4096
int Client::DealComman()
{
	if (m_sock == -1) return -1;
	char* buf = new char[BUF_SIZE];
	memset(buf, 0, BUF_SIZE);
	size_t index = 0; // 记录缓冲区数据长度
	while (true) {
		int readlen = 0;
		if ((readlen = recv(m_sock, buf + index, static_cast<int>(BUF_SIZE - index), 0)) <= 0) {
			delete[] buf;
			return -1;
		}
		index += readlen;
		readlen = (int)index;
		CPacket pack = CPacket((BYTE*)buf, readlen); // readlen = 解包使用的长度
		// 解析成功
		if (readlen > 0) {			
			m_recvPack.PushBack(pack);
			// mommove相比于memcpy可以安全处理重叠区域
			// 将没有使用的空间移动到buf前端，即清除使用的空间
			if (index - readlen >= 0) {
				memmove(buf, buf + readlen, index - readlen);
			}
			index -= readlen;
			delete[] buf;
			return pack.sCmd;
		}
		// 超出缓冲区
		if (index >= BUF_SIZE) {
			delete[] buf;
			return -1;
		}
	}
}

void Client::SafeClose()
{
	SOCKET oldSock = m_sock;
	if (oldSock != INVALID_SOCKET) {
		m_sock = INVALID_SOCKET;
		closesocket(m_sock);
		ReleaseIO();
	}
}

void Client::ReleaseIO()
{
	m_ioCount--;
	// 当所有挂起的 WSASend/WSARecv 都返回，且连接已关闭时，自动关闭！
	if (m_ioCount == 0) {
		if (m_recvOLP->m_server) {
			m_recvOLP->m_server->RemoveClient(this);
		}
	}
}

int Client::PrepareSend()
{
	int cmd = DealComman(); // 处理数据
	static size_t count = 0;
	if (cmd > 0) {
		TRACE("服务端收到:cmd = %d\r\n", cmd);
		std::list<CPacket> lstPackets;
		CCommand runCmd;
		CPacket pack;
		m_recvPack.PopFront(pack);
		runCmd.RunCommand(cmd, lstPackets, pack);
		// 将要发送的包加入发送队列
		count += lstPackets.size();
		TRACE("待发送包大小:%d\r\n", count);
		for (auto& it : lstPackets) {
			m_sendPack.PushBack(it);
		}
		if (m_isSending.exchange(true) == false) {
			TriggerNextSend();
		}
		AddIO(); // 加上IO计数
		// 重新挂上接收的铃铛 (类 epoll 机制)
		int ret = WSARecv(m_sock, &m_recvOLP->m_wsaBuf, 1, NULL, &m_flag, &m_recvOLP->m_overlapped, NULL);
		if (ret == SOCKET_ERROR && WSAGetLastError() != WSA_IO_PENDING) {
			ReleaseIO(); // 失败撤销
			SafeClose();
		}
	}
	else {
		SafeClose();
		TRACE("命令解析失败\r\n");
		return -1;		
	}
	return 0;
}

void Client::TriggerNextSend()
{
	CPacket pack;
	static int count = 0;
	if (m_sendPack.PopFront(pack)) {
		const char* pRawData = pack.GetData();
		size_t rawSize = pack.size();

		m_sendOLP->m_buf.resize(rawSize);
		memcpy(m_sendOLP->m_buf.data(), pRawData, rawSize);
		//TRACE("服务端发送数据长度：%d\r\n", rawSize);
		m_sendOLP->m_wsaBuf.buf = m_sendOLP->m_buf.data();
		m_sendOLP->m_wsaBuf.len = (ULONG)rawSize;
		DWORD byteSent = 0;
		AddIO(); // IO计数
		int ret = WSASend(m_sock, &m_sendOLP->m_wsaBuf, 1, &byteSent, m_flag, &m_sendOLP->m_overlapped, NULL);
		count++;
		TRACE("已经发送包大小： count=%d\r\n", count);
		if (ret == SOCKET_ERROR && GetLastError() != WSA_IO_PENDING) {
			m_isSending.store(false);
			CTool::ShowError();
			TRACE("关闭套接字\r\n");
			ReleaseIO(); // 撤销
			SafeClose();
		}
	}
	else {
		// 无发送数据
		m_isSending.store(false);		
		if (m_sendPack.Size() > 0) {
			if (m_isSending.exchange(true) == false) {
				TriggerNextSend();
			}
		}
		TRACE("关闭套接字\r\n");
		SafeClose();
	}
}

Server::~Server()
{
	closesocket(m_sock);
	WSACleanup();
	for (auto it : m_client) {
		it.second.reset();
	}
	m_client.clear();
	// 传输字节0，Key为0，Overlapped为NULL
	if (m_hIocp != INVALID_HANDLE_VALUE) {
		PostQueuedCompletionStatus(m_hIocp, 0, 0, NULL);
	}
	m_pool.Stop();
}

bool Server::NewAccept()
{
	PCLIENT pClient(new Client());
	pClient->SetOverlapped(pClient);
	{
		std::lock_guard<std::mutex> lock(mtx);
		m_client.insert({ pClient.get(), pClient});
	}
	pClient->AddIO();
	// 异步发送连接请求
	BOOL ret = AcceptEx(m_sock, (SOCKET)*pClient, (PVOID)*pClient, 0, sizeof(sockaddr_in) + 16, sizeof(sockaddr_in) + 16, *pClient, *pClient);
	TRACE("%d\r\n", GetLastError());
	if (!ret && WSAGetLastError() != WSA_IO_PENDING) {
		pClient->ReleaseIO(); // 失败撤销
		pClient->SafeClose();
		m_hIocp = INVALID_HANDLE_VALUE;
		return false;
	}
	return true;
}

void Server::BindSocket(SOCKET s)
{
	CreateIoCompletionPort((HANDLE)s, m_hIocp, (ULONG_PTR)this, 0);
}

int Server::threadIocp() {
	while (true) {
		DWORD transferred = 0;
		ULONG_PTR completionKey = 0;
		OVERLAPPED* lpOverlapped = NULL;
		BOOL bRet = GetQueuedCompletionStatus(m_hIocp, &transferred, &completionKey, &lpOverlapped, INFINITE);
		// 1. 识别退出信号（在 Server 析构函数中投递的 (0, 0, NULL)）
		if (completionKey == 0 && lpOverlapped == NULL) {
			break; // 退出死循环，结束这个总管任务
		}

		if (completionKey != NULL) {
			OverlappedParam* pOLP = CONTAINING_RECORD(lpOverlapped, OverlappedParam, m_overlapped);
			pOLP->m_server = this;
			TRACE("operator:%d\r\n", pOLP->m_operator);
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
	}
	return 0;
}

void Server::RemoveClient(Client* pclient)
{
	std::lock_guard<std::mutex> lock(mtx);
	m_client.erase(pclient);
}

Client::~Client() {
	m_buf.clear();
	closesocket(m_sock);
	m_recvOLP.reset();
	m_sendOLP.reset();
	m_acceptOLP.reset();
	m_sendPack.Clear();
}

void Client::SetOverlapped(PCLIENT& ptr) {
	m_acceptOLP->m_client = ptr.get();
	m_recvOLP->m_client = ptr.get();
	m_sendOLP->m_client = ptr.get();
}