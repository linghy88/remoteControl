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
	m_statusDlg.Create(IDD_DLG_STATUS, &m_remoteDlg);
	return 0;
}

int CClientController::Invoke(CWnd* m_pMainWnd)
{
	m_pMainWnd = &m_remoteDlg;
	return (int)m_remoteDlg.DoModal();
}

// plstPack用于获取应答的Packet，比如获取文件就需要来自服务端的文件数据，而鼠标这些就不需要
bool CClientController::SendCommandPack(HWND hWnd, int nCmd, bool isAutoClose,
	BYTE* pData, size_t nLength, LPARAM lParam) {
	CClientSocket& pClient = CClientSocket::getInstance();
	// 传入应答包
	return pClient.SendPack(hWnd, CPacket(nCmd, pData, nLength), isAutoClose, lParam);
}

int CClientController::DownloadFile(CString filePath) {
	// 打开文件选择对话框
	CFileDialog dlg(FALSE, NULL, filePath,
		OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, NULL, &m_remoteDlg);
	if (dlg.DoModal() != IDOK) {
		return 0;
		TRACE("创建对话框失败");
	}
	m_remoteFile = filePath;
	m_localFile = dlg.GetPathName();
	TRACE("m_localFile=%s\r\n", m_localFile);

	FILE* pFile = NULL;

	errno_t err = fopen_s(&pFile, m_localFile, "wb+");
	if (err != 0) {
		m_remoteDlg.EndWaitCursor();
		AfxMessageBox("打开文件失败");
		CloseSock();
		return -1;
	}
	
	m_statusDlg.ShowWindow(SW_SHOW);
	m_statusDlg.CenterWindow(&m_remoteDlg);
	m_statusDlg.m_info.SetWindowText("文件下载中");
	m_statusDlg.m_info.ShowWindow(SW_SHOW);
	m_statusDlg.SetActiveWindow();

	bool ret = SendCommandPack(m_remoteDlg, 4, false, (BYTE*)(LPCSTR)m_remoteFile,
		m_remoteFile.GetLength(), (LPARAM)pFile);
	return ret;
}

// 设置文件下载结束，窗口状态
void CClientController::DownLoadEnd()
{
	m_statusDlg.ShowWindow(SW_HIDE); // 先展示主窗口
	m_remoteDlg.EndWaitCursor();
}

void CClientController::WatchData() {
	m_isClosed = false; // 开启监视线程
	HANDLE hTread = (HANDLE)_beginthreadex(NULL, 0, &CClientController::threadEntryWatchData, this, 0, &m_threadIdWatch);
	m_watchDlg.DoModal(); // 模态对话框,阻塞直到对话框关闭
	m_isClosed = true; // 关闭监视线程
	// 让主线程等 500ms，给线程足够的时间回收资源
	if (hTread) {
		WaitForSingleObject(hTread, 500);
		CloseHandle(hTread);
	}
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

unsigned __stdcall CClientController::threadEntryWatchData(void* arg) {
	CClientController* thiz = (CClientController*)arg;
	thiz->threadWatchData();
	_endthreadex(0);
	return 1;
}

void CClientController::threadWatchData() {
	Sleep(50);
	ULONGLONG nTick = GetTickCount64();
	while (m_isClosed == false) { // 对话框没有关闭
		if (m_watchDlg.isHasData() == false) {
			if ((GetTickCount64() - nTick) < 200)
				Sleep(DWORD(200 - (GetTickCount64() - nTick)));
			nTick = GetTickCount64();
			// 包含了初始化网络，1：自动关闭，表示只需要发送一个请求
			std::list<CPacket> lstPack;
			bool ret = SendCommandPack(m_watchDlg.GetSafeHwnd(), 6, true, NULL, 0);
			if (ret == 1) {
				TRACE("刷新图片缓存完成\r\n");
				m_watchDlg.SetDataStatus(true);
			}
			else {
				TRACE("获取图片失败!\r\n");
			}
		}
		Sleep(10);
	}
}

