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
		{ (UINT)-1,nullptr}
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
	//m_statusDlg.Create(IDD_DLG_STATUS, &m_remoteDlg);
	//m_watchDlg.Create(IDD_DLG_WATCH, &m_remoteDlg);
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
	HANDLE hEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
	if (hEvent == nullptr) return -2; // 创建失败
	MSGINFO info = MSGINFO(msg);
	PostThreadMessage(m_threadId, WM_SEND_MESSAGE, (WPARAM)&info, (LPARAM)&hEvent);
	WaitForSingleObject(hEvent, INFINITE); // 无限制等待唤醒
	CloseHandle(hEvent);
	return info.result;
}

int CClientController::SendCommandPack(int nCmd, bool isAutoClose, BYTE* pData, size_t nLength) {
	CClientSocket& pClient = CClientSocket::getInstance();
	if (pClient.InitScoket() == false) {
		return -1;
	}
	int ret = pClient.SendData(CPacket(nCmd, pData, nLength));
	if (ret < 0) {
		TRACE("发送失败%d\r\n", __LINE__);
		return -2;
	}
	int cmd = DealCommand();
	TRACE("ack:cmd = %d\r\n", ret);
	if (isAutoClose)
		CloseSock();
	return cmd;
}

int CClientController::DownloadFile(CString filePath) {
	// 打开文件选择对话框
	CFileDialog dlg(FALSE, NULL, filePath,
		OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, NULL, &m_remoteDlg);

	if (dlg.DoModal() == IDOK) {
		HANDLE hThreadDownload = (HANDLE)_beginthreadex(NULL, 0, 
			&CClientController::threadEntryDownloadFile, this, 0, &m_threadIdDown);
		// 不超时，即wait失败，错误的句柄
		if (WaitForSingleObject(hThreadDownload, 0) != WAIT_TIMEOUT) {
			CloseHandle(hThreadDownload);
			return -1;
		}
		m_remoteFile = filePath;
		m_localFile = dlg.GetPathName();
		m_statusDlg.ShowWindow(SW_SHOW); // 先展示主窗口
		m_statusDlg.m_info.SetWindowText("文件下载中");
		m_statusDlg.m_info.ShowWindow(SW_SHOW); // 再展示Edit控件
		m_statusDlg.CenterWindow(&m_remoteDlg);
		m_statusDlg.m_info.SetActiveWindow(); // 激活窗口
		CloseHandle(hThreadDownload);
	}
	return 0;
}

void CClientController::WatchData() {
	m_isClosed = false; // 开启监视线程
	HANDLE hTread = (HANDLE)_beginthreadex(NULL, 0, &CClientController::threadEntryWatchData, this, 0, &m_threadIdWatch);
	m_watchDlg.DoModal(); // 模态对话框,阻塞直到对话框关闭
	m_isClosed = true; // 关闭监视线程
	// 让主线程等 500ms，给线程足够的时间回收资源
	if(hTread)
		WaitForSingleObject(hTread, 500);
	//CloseHandle(hTread);	
}

void CClientController::threadFunc()
{
	MSG msg;
	while (::GetMessage(&msg, NULL, 0, 0)) {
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
			SetEvent(*hEvent); // 将句柄设置为触发状态，唤醒等待线程
		}
		else {
			auto it = m_mapFunc.find(msg.message);
			if (it != m_mapFunc.end()) {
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
	return CClientSocket::getInstance().SendData(data, size);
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

unsigned __stdcall CClientController::threadEntryDownloadFile(void* arg) {
	CClientController* thiz = (CClientController*)arg;
	thiz->threadDownloadFile();
	_endthreadex(0);
	return 1;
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

unsigned __stdcall CClientController::threadEntryWatchData(void* arg) {
	CClientController* thiz = (CClientController*)arg;
	thiz->threadWatchData();
	_endthreadex(0);
	return 1;
}

void CClientController::threadWatchData() {
	Sleep(50);
	while (m_isClosed == false) { // 对话框没有关闭
		if (m_watchDlg.isHasData() == false) {
			// 包含了初始化网络，1：自动关闭，表示只需要发送一个请求
			int ret = SendCommandPack(6);
			if (ret == 6) {
				/*if (FlushImage(GetImage()) == 0) {
					m_watchDlg.SetDataStatus(true);
				}
				else {
					TRACE("获取图片失败!\r\n");
				}*/
				m_watchDlg.SetDataStatus(true);
			}
		}
		// 避免SendData时，客户端连接异常断开，导致CPU无限循环发CPacket
		Sleep(10);
	}
}

