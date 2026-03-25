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

//bool CClientSocket::SendPack(CPacket& pack, std::list<CPacket>& lstPack, bool AutoClose)
//{
//	if (m_clnt == INVALID_SOCKET && m_threadDealInfo == INVALID_HANDLE_VALUE) {
//		m_threadDealInfo = (HANDLE)_beginthreadex(NULL, 0, threadEntry, this, 0, 0);
//		TRACE("thread start\r\n");
//	}
//
//	m_mtx.lock();
//	m_lstSend.push_back(pack); // 将要发送的包填入发送队列
//	// 必须使用std::list<CPacket>&引用才能拿到应答包
//	auto it = m_mapAck.insert(std::pair<HANDLE, std::list<CPacket>&>(pack.hEvent, lstPack));
//	m_mapAutoClose[pack.hEvent] = AutoClose;
//	m_mtx.unlock();
//	TRACE("threadId=%d\r\n", GetCurrentThreadId());
//	WaitForSingleObject(pack.hEvent, INFINITE);
//	TRACE("threadId=%d\r\n", GetCurrentThreadId());
//	if (it.first != m_mapAck.end()) {
//		m_mtx.lock();
//		m_mapAck.erase(pack.hEvent);// 删除应答队列里对应的
//		m_mtx.unlock();
//		return true;
//	}
//	return false;
//}

// 发送消息和数据到消息调用线程
bool CClientSocket::SendPack(HWND hWnd, CPacket& pack, bool AutoClose, LPARAM lParam)
{
	std::string strdata = pack.GetData();
	UINT nMode = AutoClose ? CSM_AUTOCLOSE : 0;
	return PostThreadMessage(m_threadId, WM_SEND_PACK,
		(WPARAM)new PacketData(strdata.data(), strdata.size(), nMode, lParam), (LPARAM)hWnd);
}

// 解包发送ACK包数据
void CClientSocket::SendPacket(UINT Msg, WPARAM wParam, LPARAM lParam)
{
	HWND hWnd = (HWND)lParam;
	// 通过new的方式发送，避免在传递过程中，由于变量析构导致数据问题
	PacketData data = *(PacketData*)wParam;
	delete (PacketData*)wParam; // 需要主动delete
	if (InitScoket() == true) {
		int ret = send(m_clnt, (char*)data.strData.c_str(), (int)data.strData.size(), 0); // 发送消息
		TRACE("ret=%d\r\n", ret);
		if (ret > 0) {
			std::string strBuffer;
			strBuffer.resize(BUF_SIZE);
			char* pBuffer = (char*)strBuffer.data();
			int index = 0;
			while (m_clnt != INVALID_SOCKET) {
				int readLen = recv(m_clnt, pBuffer + index, BUF_SIZE - index, 0);
				TRACE("readlen=%d\r\n", readLen);
				if (readLen > 0) {
					index += readLen;
					int dealLen = 0;
					while (index > 0) {
						dealLen = index;
						CPacket pack((BYTE*)pBuffer, dealLen);
						if (dealLen > 0) {
							// 使用new来传递，接收方使用局部变量接收后，delete
							::SendMessage(hWnd, WM_SEND_PACK_ACK, (WPARAM)new CPacket(pack), data.lParam);
							if (data.nMode & CSM_AUTOCLOSE) {
								CloseSock();
								return;
							}
							index -= dealLen;
							TRACE("index = %d deallen=%d\r\n", index, dealLen);
							memmove(pBuffer, pBuffer + dealLen, index);
						}
						else {
							break;
						}
					}
				}
				else {
					CloseSock();
				}
			}
		}
		else {
			TRACE("发送消息失败\r\n");
			CloseSock();
			::SendMessage(hWnd, WM_SEND_PACK_ACK, NULL, -1);
		}
	}
	else {
		CloseSock();
		::SendMessage(hWnd, WM_SEND_PACK_ACK, NULL, -2);
	}
}

unsigned __stdcall CClientSocket::threadEntry(void* arg) {
	CClientSocket* thiz = (CClientSocket*)arg;
	thiz->threadRecvData2();
	_endthreadex(0);
	return 0;
}

//void CClientSocket::threadRecvData()
//{
//	if (!InitScoket()) {
//		TRACE("初始化失败\r\n");
//		return;
//	}
//	char* tempBuf = new char[3670016]; // 3.5M
//	//char* pBuffer = (char*)strBuffer.c_str();
//	int index = 0;
//	int count = 0;
//	while (m_clnt != INVALID_SOCKET) {
//		/*TRACE("待发送包大小:%d\r\n", m_lstSend.size());*/
//		if (m_lstSend.size() > 0) {
//			TRACE("待发送包大小:%d\r\n", m_lstSend.size());
//			m_mtx.lock();
//			CPacket& head = m_lstSend.front();
//			m_mtx.unlock();
//			if (SendData(head) == false) {
//				TRACE("发送失败\r\n");
//				continue;
//			}
//			auto isClose = m_mapAutoClose.find(head.hEvent);
//			do {
//				int length = recv(m_clnt, tempBuf, 3670016, 0);
//				TRACE("recv length:%d index:%d\r\n", length, index);
//				if (length > 0 || index > 0) {
//					index += length;
//					m_buffer.insert(m_buffer.end(), tempBuf, tempBuf + length);
//					int dealLength = index;
//					CPacket pack((BYTE*)&m_buffer[0], dealLength);
//					if (dealLength > 0) { // 解包成功
//						index -= dealLength;
//						TRACE("index = %d\r\n", index);
//						m_buffer.erase(m_buffer.begin(), m_buffer.begin() + dealLength);
//						//memmove(pBuffer, pBuffer + dealLength, index);
//						pack.hEvent = head.hEvent;
//						auto pr = m_mapAck.find(pack.hEvent);
//						// 将解析成功的包存入,用于客户端获取解析数据
//						if (pr != m_mapAck.end())
//							pr->second.push_back(pack);
//						if (isClose->second) {
//							SetEvent(head.hEvent); // 通知阻塞线程
//							break;
//						}
//					}
//				}
//				else if (index <= 0) { // 没有数据 && 数据处理完
//					CloseSock();
//					SetEvent(head.hEvent); // 通知阻塞线程
//					m_mapAutoClose.erase(isClose);
//					break;
//				}
//			} while (isClose->second == false || index > 0); // 是否自动关闭
//			m_mtx.lock();
//			m_lstSend.pop_front();
//			m_mtx.unlock();
//			// 需要重新初始化服务端已经关闭的套接字
//			while (InitScoket() == false && count <= 3) {
//				count++;
//			}
//			count = 0;
//		}
//		Sleep(10);
//	}
//	delete[] tempBuf;
//}

// 消息处理调用线程
void CClientSocket::threadRecvData2()
{
	SetEvent(threadInvoke); // 线程启动成功，唤醒
	MSG msg;
	while (::GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
		if (m_mapFunc.find(msg.message) != m_mapFunc.end()) {
			(this->*m_mapFunc[msg.message])(msg.message, msg.wParam, msg.lParam);
		}
	}
}
