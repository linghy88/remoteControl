#include "pch.h"
#include "ClientController.h"

// 定义
std::map<UINT, CClientController::MSGFUNC> CClientController::m_mapFunc;

CClientController& CClientController::getInstance()
{
	struct
	{
		UINT msg;
		MSGFUNC msgfunc;
	}msgTable[]{
		{WM_SEND_PACK,&CClientController::OnSendPack},
		{WM_SEND_DATA,&CClientController::OnSendData},
		{WM_SHOW_STATUS,&CClientController::OnShowStatus},
		{WM_SHOW_WATCH,&CClientController::OnShowWatch},
		{ (UINT) - 1,nullptr}
	};
	for (int i = 0; msgTable[i].msgfunc != nullptr; ++i) {
		m_mapFunc[msgTable[i].msg] = msgTable[i].msgfunc;
	}
	static CClientController m_control;
	return m_control;
}

int CClientController::InitController()
{
	m_hEvent = (HANDLE)_beginthreadex(nullptr, 0, threadEntry,
		this, NULL, &m_threadId);
	m_statusDlg.Create(IDD_DLG_STATUS, &m_remoteDlg);
	m_watchDlg.Create(IDD_DLG_WATCH, &m_remoteDlg);
	return 0;
}

int CClientController::Invoke(CWnd* m_pMainWnd)
{
	m_pMainWnd = &m_remoteDlg;
	return (int)m_remoteDlg.DoModal();
}

unsigned __stdcall CClientController::threadEntry(void* arg)
{
	CClientController* thiz = (CClientController*)arg;
	thiz->threadFunc();
	_endthreadex(0);
	return 0;
}

LRESULT CClientController::SendMessage(MSG msg)
{
	HANDLE hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
	if (hEvent == nullptr) return -2; // 创建失败
	MSGINFO info = MSGINFO(msg);
	PostThreadMessage(m_threadId, WM_SEND_MESSAGE, (WPARAM)&info, (LPARAM)&hEvent);
	WaitForSingleObject(hEvent, INFINITE); // 无限制等待唤醒
	return info.result;
}

void CClientController::threadFunc()
{
	MSG msg;
	while(::GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
		
		if (msg.message == WM_SEND_MESSAGE) { // 自定义消息
			MSGINFO* pMsgInfo = (MSGINFO*)msg.wParam;
			HANDLE* hEvent = (HANDLE*)msg.lParam;
			auto it = m_mapFunc.find(pMsgInfo->msg.message); // 查找消息函数
			if (it != m_mapFunc.end()) { 
				pMsgInfo->result = (this->*it->second)(pMsgInfo->msg.message, // 执行
					pMsgInfo->msg.wParam, pMsgInfo->msg.lParam);
			}
			else {
				pMsgInfo->result = -1; // 未找到消息：即未注册消息在 映射表
			}
			SetEvent(hEvent); // 将句柄设置为触发状态，唤醒等待线程
		}
		else {
			auto it = m_mapFunc.find(msg.message);
			if(it != m_mapFunc.end()) {
				(this->*it->second)(msg.message, msg.wParam, msg.lParam);
			}
		}	
	}
}

LRESULT CClientController::OnSendPack(UINT Msg, WPARAM wParam, LPARAM lParam)
{
	CPacket* pack = (CPacket*)wParam;
	return CClientSocket::getInstance().SendData(*pack);
}

LRESULT CClientController::OnSendData(UINT Msg, WPARAM wParam, LPARAM lParam)
{
	char* data = (char*)wParam;
	int size = (int)lParam;
	return CClientSocket::getInstance().SendData(data,size);
}

LRESULT CClientController::OnShowStatus(UINT Msg, WPARAM wParam, LPARAM lParam)
{
	m_statusDlg.ShowWindow(SW_SHOW);
	return LRESULT();
}

LRESULT CClientController::OnShowWatch(UINT Msg, WPARAM wParam, LPARAM lParam)
{
	return m_watchDlg.DoModal();
}

void CClientController::threadEntryDownloadFile(void* arg) {
	CClientController* thiz = (CClientController*)arg;
	thiz->threadDownloadFile();
	_endthread();
}

void CClientController::threadDownloadFile() {
	FILE* pFile = NULL;
	errno_t err = fopen_s(&pFile, m_localFile, "wb+");
	if (err != 0) {
		m_remoteDlg.EndWaitCursor();
		AfxMessageBox("打开文件失败");
		m_statusDlg.ShowWindow(SW_HIDE); // 下载完成/失败，就隐藏窗口
		CloseSock();
		return;
	}
	do {
		// 使用消息ID对应的函数，并传入参数⑤
		int ret = SendCommandPack(4, false, (BYTE*)(LPCSTR)m_remoteFile, m_localFile.GetLength());
		if (ret < 0) {
			TRACE("ret = %d\r\n", ret);
			AfxMessageBox("下载文件失败");
			break;
		}

		long long nLength = *(long long*)GetCpacket().strData.c_str(); // 获取长度
		if (nLength == 0) {
			AfxMessageBox("文件下载失败或者文件为空");
			break;
		}
		long long count = 0;

		do {
			ret = DealCommand();
			if (ret < 0) {
				TRACE("ret = %d\r\n", ret);
				AfxMessageBox("处理文件数据失败");
				fclose(pFile);
				m_statusDlg.ShowWindow(SW_HIDE);
				CloseSock();
				m_remoteDlg.EndWaitCursor();
				return;
			}
			// 写入文件
			size_t wLen = fwrite(GetCpacket().strData.c_str(), 1, GetCpacket().strData.size(), pFile);
			count += (long long)wLen;
		} while (count < nLength);
		m_remoteDlg.MessageBox("下载完成", "完成");
	} while (0);

	if (pFile) {
		fclose(pFile);
	}
	m_statusDlg.ShowWindow(SW_HIDE);
	CloseSock();
	m_remoteDlg.EndWaitCursor();
}

void CClientController::threadEntryWatchData(void* arg) {
	CClientController* thiz = (CClientController*)arg;
	thiz->threadWatchData();
	_endthread();
}

void CClientController::threadWatchData() {
	Sleep(50);
	while (m_isClosed == false) { // 对话框没有关闭
		if (m_remoteDlg.isHasData() == false) {
			// 包含了初始化网络，1：自动关闭，表示只需要发送一个请求
			int ret = SendCommandPack(6);
			if (ret == 6) {
				if (GetImage(m_remoteDlg.GetImage()) == 0) {
					m_remoteDlg.SetDataStatus(true);
				}
				else {
					TRACE("获取图片失败!\r\n");
				}
			}
		}
		// 避免SendData时，客户端连接异常断开，导致CPU无限循环发CPacket
		Sleep(1);
	}
}

