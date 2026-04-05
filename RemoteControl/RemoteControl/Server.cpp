#include "pch.h"
#include "Server.h"
#pragma warning(disable:4407)

AcceptOverlapped::AcceptOverlapped() {
	m_operator = EAccept;
	m_worker = ThreadWorker(this, (FUNCTYPE)&AcceptOverlapped::AcceptWorker);
	memset(&m_overlapped, 0, sizeof(m_overlapped));
	m_buf.resize(1024);
	m_server = nullptr;
}
int AcceptOverlapped::AcceptWorker() {
	INT lLength = 0, rLength = 0;
	if (*(LPDWORD)*m_client.get() > 0) {
		GetAcceptExSockaddrs(*m_client, 0, sizeof(sockaddr_in) + 16, sizeof(sockaddr_in) + 16,
			(sockaddr**)&m_client->GetLocalAddr(), &lLength,
			(sockaddr**)&m_client->GetRemoteAddr(), &rLength);

		// 只是用来异步消息投递，并没进行真正的接收
		int ret = WSARecv((SOCKET)*m_client, m_client->RecvWsaBuf(), 1, (LPDWORD)*m_client, &m_client->GetFlag(), (LPOVERLAPPED)*m_client, NULL);
		if (ret == SOCKET_ERROR && (WSAGetLastError() != WSA_IO_PENDING)) {
			// 错误
		}
		// 向队列投递一个异步accept
		if (m_server->NewAccept() == FALSE) {
			return -2;
		}
	}
	else
		return 1;
	return 0;
}

SendOverlapped::SendOverlapped() {
	m_operator = ESend;
	m_worker = ThreadWorker(this, (FUNCTYPE)&SendOverlapped::SendWorker);
	memset(&m_overlapped, 0, sizeof(m_overlapped));
	m_buf.resize(1024);
}

int SendOverlapped::SendWorker() {
	int ret = m_client->Recv();
	return ret;
}

RecvOverlapped::RecvOverlapped() {
	m_operator = ERecv;
	m_worker = ThreadWorker(this, (FUNCTYPE)&RecvOverlapped::RecvWorker);
	memset(&m_overlapped, 0, sizeof(m_overlapped));
	m_buf.resize(1024);
}
int RecvOverlapped::RecvWorker() {
	//TODO
	return 0;
}
ErrorOverlapped::ErrorOverlapped() {
	m_operator = EError;
	m_worker = ThreadWorker(this, (FUNCTYPE)&ErrorOverlapped::ErrorWorker);
	memset(&m_overlapped, 0, sizeof(m_overlapped));
	m_buf.resize(1024);
}
int ErrorOverlapped::ErrorWorker() {
	//TODO
	return 0;
}

bool Server::ActivateService() {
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
	m_pool.Invoke(); // 初始化线程
	m_pool.DispatchWorker(ThreadWorker((ThreadBase*)this, (FUNCTYPE)&Server::threadIocp));
	if (NewAccept()) {
		return true;
	}
	return false;
}

bool Server::NewAccept()
{
	PCLIENT pClient(new Client());
	pClient->SetOverlapped(pClient);
	m_client.insert(std::pair<SOCKET, PCLIENT>(static_cast<SOCKET>(*pClient), pClient));
	// 异步发送连接请求
	BOOL ret = AcceptEx(m_sock, *pClient, *pClient, 0, sizeof(sockaddr_in) + 16, sizeof(sockaddr_in) + 16, *pClient, *pClient);

	if (ret == FALSE) {
		return false;
	}
	return true;
}

int Server::threadIocp() {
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

	}
	return 0;
}

int Client::Recv() {
	int ret = recv(m_sock, m_buf.data() + m_used, (int)(m_buf.size() - m_used), 0);
	if (ret <= 0) 	return -1;
	// TODO:数据解析
	m_used += (size_t)ret;
	return 0;
}
