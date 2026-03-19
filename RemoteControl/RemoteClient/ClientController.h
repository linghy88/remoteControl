#pragma once
#include"ClientSocket.h"
#include"RemoteClient.h"
#include"StatusDlg.h"
#include"WatchDlg.h"
#include"RemoteClientDlg.h"
#include"ClientTool.h"
#include<map>

#define WM_SEND_PACK (WM_USER+1) // 发送包
#define	WM_SEND_DATA (WM_USER+2) // 发送消息
#define WM_SHOW_STATUS (WM_USER+3) // 展示文件下载状态对话框
#define WM_SHOW_WATCH (WM_USER+4) // 展示监视对话框
#define WM_SEND_MESSAGE (WM_USER+0x1000) // 自定义消息

class CClientController
{
public:
	int InitController(); // 初始化：开启线程，循环监听消息
	int Invoke(CWnd* m_pMainWnd); // 启动主对话框：RemoteDlg
	// 单例
	static CClientController& getInstance();
	// 单例模式下，删除拷贝和赋值
	CClientController(CClientController& cc) = delete;
	CClientController operator=(CClientController& cc) = delete;

	LRESULT SendMessage(MSG msg);
	void UpdateAddress(int ip, int port) {
		CClientSocket::getInstance().UpdataAddress(ip, port);
	}
	int DealCommand() {
		return CClientSocket::getInstance().DealCommand();
	}
	void CloseSock() {
		CClientSocket::getInstance().CloseSock();
	}
	// 1:磁盘 2:文件信息 3:执行文件 4;下载文件 5:鼠标操作 6:发送屏幕
	// 7:锁机 8:解锁 9:删除文件
	// 返回值是cmd，-1:错误
	int SendCommandPack(int nCmd, bool isAutoClose = true,
						BYTE* pData = nullptr, size_t nLength = 0) {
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
	CPacket& GetCpacket() {
		return CClientSocket::getInstance().GetCpacket();
	}
	// 刷新屏幕内存数据
	int GetImage(CImage& image) {
		return CClientTool::Bytes2Image(image, GetCpacket().strData);
	}
	int DownloadFile(CString filePath) {
		// 打开文件选择对话框
		CFileDialog dlg(FALSE, NULL, filePath,
				OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, NULL, &m_remoteDlg);
		
		if (dlg.DoModal() == IDOK) {
			HANDLE hThreadDownload = (HANDLE)_beginthread(&CClientController::threadEntryDownloadFile, 0, this);
			// 不超时，即wait失败，错误的句柄
			if (WaitForSingleObject(&hThreadDownload, 0) != WAIT_TIMEOUT) {
				return -1;
			}
			m_remoteFile = filePath;
			m_localFile = dlg.GetPathName(); 
			m_statusDlg.ShowWindow(SW_SHOW); // 先展示主窗口
			m_statusDlg.m_info.SetWindowText("文件下载中");
			m_statusDlg.m_info.ShowWindow(SW_SHOW); // 再展示Edit控件
			m_statusDlg.CenterWindow(&m_remoteDlg);
			m_statusDlg.m_info.SetActiveWindow(); // 激活窗口
		}
		return 0;
	}
	void WatchData() {
		m_isClosed = false; // 开启监视线程
		CWatchDlg dlg(&m_remoteDlg); // 实例化，开启定时
		HANDLE hTread = (HANDLE)_beginthread(threadEntryWatchData, 0, this);
		dlg.DoModal(); // 模态对话框,阻塞直到对话框关闭
		m_isClosed = true; // 关闭监视线程
		// 让主线程等 500ms，给线程足够的时间回收资源
		WaitForSingleObject(hTread, 500);
	}
protected:
	CClientController() :
		m_statusDlg(&m_remoteDlg),
		m_watchDlg(&m_remoteDlg)
	{
		m_threadId = -1;
		m_hEvent = INVALID_HANDLE_VALUE;
		m_isClosed = true;
	}

	~CClientController() {
		WaitForSingleObject(m_hEvent, 100); // 等待子线程资源先释放
		CloseHandle(m_hEvent);
	}

	LRESULT OnSendPack(UINT Msg, WPARAM wParam, LPARAM lParam);
	LRESULT OnSendData(UINT Msg, WPARAM wParam, LPARAM lParam);
	LRESULT OnShowStatus(UINT Msg, WPARAM wParam, LPARAM lParam);
	LRESULT OnShowWatch(UINT Msg, WPARAM wParam, LPARAM lParam);
	// _beginthread为c风格函数，函数签名只能为(void*)参数，所以定义为static
	// 文件下载的线程入口函数
	static void threadEntryDownloadFile(void* arg); 
	void threadDownloadFile();
	// 监控数据传输
	static void threadEntryWatchData(void* arg);
	void threadWatchData();
private:
	typedef struct MsgInfo {
		MSG msg; // 传递消息
		LRESULT result; // 传递线程执行结果
		MsgInfo(MSG m) {
			memcpy(&msg, &m, sizeof(m));
			result = 0;
		}
		MsgInfo(const MsgInfo& m) {
			if (&m != this) {
				memcpy(&msg, &m.msg, sizeof(m.msg));
				result = m.result;
			}
		}
		MsgInfo operator=(const MsgInfo& m) {
			if (&m != this) {
				memcpy(&msg, &m.msg, sizeof(m.msg));
				result = m.result;
			}
			return *this;
		}
	}MSGINFO;

	using MSGFUNC = LRESULT(CClientController::*)(UINT Msg, WPARAM wParam, LPARAM lParam);
	static std::map<UINT, MSGFUNC> m_mapFunc; // 消息-函数映射表，静态变量需要类外定义

	CRemoteClientDlg m_remoteDlg;
	CWatchDlg m_watchDlg;
	CStatusDlg m_statusDlg;
	HANDLE m_hEvent;
	unsigned m_threadId;

	CString m_remoteFile; // 远程文件地址
	CString m_localFile; // 本地保存文件地址

	bool m_isClosed;// 监视是否关闭

	static unsigned __stdcall threadEntry(void*);
	void threadFunc();
};

