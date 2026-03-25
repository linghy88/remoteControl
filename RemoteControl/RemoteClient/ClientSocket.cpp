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
	WPARAM packData = (WPARAM)new PacketData(strdata.data(), strdata.size(), nMode, lParam);
	bool ret = PostThreadMessage(m_threadId, WM_SEND_PACK, packData, (LPARAM)hWnd);
	if (!ret) {
		delete &packData;
	}
	return ret;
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
