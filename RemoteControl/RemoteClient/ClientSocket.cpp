#include "pch.h"
#include "ClientSocket.h"

std::string GetErrorInfo(int wsaErrorCode)
{
	std::string strInfo;
	LPVOID lpMsgBuf = NULL;
	FormatMessage(
		FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_ALLOCATE_BUFFER,
		NULL,
		wsaErrorCode,
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
		(LPTSTR)&lpMsgBuf, NULL, 0
	);
	strInfo = (char*)lpMsgBuf;
	LocalFree(lpMsgBuf); // 释放系统分配的
	return strInfo;
}

void CClientSocket::threadEntry(void* arg) {
	CClientSocket* thiz = (CClientSocket*)arg;
	thiz->threadRecvData();
	_endthread();
}

void CClientSocket::threadRecvData()
{
	if (!InitScoket()) {
		TRACE("初始化失败\r\n");
		return;
	}
	std::string strBuffer;
	strBuffer.resize(BUF_SIZE);
	char* pBuffer = (char*)strBuffer.c_str();
	int index = 0;
	while (m_clnt != INVALID_SOCKET) {
		if (m_lstSend.size() > 0) {
			CPacket& head = m_lstSend.front();
			if (SendData(head)==false) {
				TRACE("发送失败\r\n");
				continue;
			}
			int length = recv(m_clnt, pBuffer + index, BUF_SIZE - index, 0);
			if (length >= 0 || index >= 0) {
				index += length;
				CPacket pack((BYTE*)pBuffer, length);
				auto pr = m_mapAck.insert(std::pair<HANDLE, std::list<CPacket>>(head.hEvent, std::list<CPacket>())); // 插入HADNLE
				if (length > 0) { // 解包成功
					index -= length;
					pack.hEvent = head.hEvent;
					pr.first->second.emplace_back(pack); // 将解析成功的包存入
					SetEvent(head.hEvent); // 通知阻塞线程
				}
			}
			else if (length < 0 && index < 0) { // 没有数据 && 数据处理完
				CloseSock();
				m_lstSend.pop_front();
				return;
			}
			m_lstSend.pop_front();
		}
		else {
			CloseSock();
		}
	}
}
