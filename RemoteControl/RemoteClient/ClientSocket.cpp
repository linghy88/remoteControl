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

bool CClientSocket::SendPack(CPacket& pack, std::list<CPacket>& lstPack, bool AutoClose)
{
	if (m_clnt == INVALID_SOCKET) {
		_beginthread(threadEntry, 0, this);
	}
	m_lstSend.push_back(pack); // 将要发送的包填入发送队列
	WaitForSingleObject(pack.hEvent, INFINITE);
	auto it = m_mapAck.insert(std::pair<HANDLE, std::list<CPacket>>(pack.hEvent, lstPack));
	m_mapAutoClose[pack.hEvent] = AutoClose;
	if (it.first != m_mapAck.end()) {
		m_mapAck.erase(pack.hEvent);// 删除应答队列里对应的
		return true;
	}
	return false;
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
		TRACE("待发送包大小:%d\r\n", m_lstSend.size());
		if (m_lstSend.size() > 0) {
			TRACE("待发送包大小:%d\r\n", m_lstSend.size());
			
			CPacket& head = m_lstSend.front();
			if (SendData(head) == false) {
				TRACE("发送失败\r\n");				
				continue;
			}
			auto isClose = m_mapAutoClose.find(head.hEvent);
			do {
				int length = recv(m_clnt, pBuffer + index, BUF_SIZE - index, 0);
				if (length > 0 || index > 0) {
					index += length;
					int dealLength = index;
					CPacket pack((BYTE*)pBuffer, dealLength);
					if (dealLength > 0) { // 解包成功
						memmove(pBuffer, pBuffer + dealLength, index);
						index -= dealLength;
						pack.hEvent = head.hEvent;
						auto pr = m_mapAck.find(pack.hEvent);
						// 将解析成功的包存入,用于客户端获取解析数据
						pr->second.emplace_back(pack); 
						if(isClose->second) SetEvent(head.hEvent); // 通知阻塞线程
					}
				}
				else if (index <= 0) { // 没有数据 && 数据处理完
					CloseSock();
					SetEvent(head.hEvent); // 通知阻塞线程
				}
			} while (isClose->second == false); // 是否自动关闭
			m_lstSend.pop_front();
			InitScoket(); // 需要重新初始化服务端已经关闭的套接字
		}
	}
}
