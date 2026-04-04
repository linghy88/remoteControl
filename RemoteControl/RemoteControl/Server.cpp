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
		
		// 向队列投递一个异步accept
		BOOL ret = m_server->NewAccept();
		if (ret == FALSE) {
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
	return 0;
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