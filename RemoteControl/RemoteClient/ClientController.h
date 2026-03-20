#pragma once
#include"ClientSocket.h"
#include"RemoteClient.h"
#include"StatusDlg.h"
#include"WatchDlg.h"
#include"RemoteClientDlg.h"
#include"ClientTool.h"
#include"pch.h"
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
	// 更新ip和port
	void UpdateAddress(int ip, int port) {
		CClientSocket::getInstance().UpdataAddress(ip, port);
	}
	// 处理包
	int DealCommand() {
		return CClientSocket::getInstance().DealCommand();
	}
	// 关闭网络通信
	void CloseSock() {
		CClientSocket::getInstance().CloseSock();
	}
	// 1:磁盘 2:文件信息 3:执行文件 4;下载文件 5:鼠标操作 6:发送屏幕
	// 7:锁机 8:解锁 9:删除文件
	// 返回值是cmd，-1:错误
	int SendCommandPack(int nCmd, bool isAutoClose = true,
		BYTE* pData = nullptr, size_t nLength = 0);

	CPacket& GetCpacket() {
		return CClientSocket::getInstance().GetCpacket();
	}
	// 刷新屏幕内存数据
	/*int FlushImage(CImage& image) {
		return CClientTool::Bytes2Image(image, GetCpacket().strData);
	}*/
	// 下载文件
	int DownloadFile(CString filePath);
	// 开启监视
	void WatchData();

	/*CImage& GetImage() {
		return m_image;
	}*/
protected:
	CClientController() :
		m_statusDlg(&m_remoteDlg),
		m_watchDlg(&m_remoteDlg)
	{
		m_threadId = -1;
		m_threadIdDown = -1;
		m_threadIdWatch = -1;
		m_hEvent = INVALID_HANDLE_VALUE;
		m_isClosed = true;
	}

	~CClientController() {
		if (m_hEvent != INVALID_HANDLE_VALUE) {
			WaitForSingleObject(m_hEvent, 100); // 等待子线程资源先释放（有限等待）
			CloseHandle(m_hEvent);
			m_hEvent = INVALID_HANDLE_VALUE;
		}
		m_statusDlg.DestroyWindow();
		m_watchDlg.DestroyWindow();
	}

	LRESULT OnSendPack(UINT Msg, WPARAM wParam, LPARAM lParam);
	LRESULT OnSendData(UINT Msg, WPARAM wParam, LPARAM lParam);
	LRESULT OnShowStatus(UINT Msg, WPARAM wParam, LPARAM lParam);
	LRESULT OnShowWatch(UINT Msg, WPARAM wParam, LPARAM lParam);
	// _beginthread为c风格函数，函数签名只能为(void*)参数，所以定义为static
	// 文件下载的线程入口函数
	static unsigned __stdcall threadEntryDownloadFile(void* arg); 
	void threadDownloadFile();
	// 监控数据传输
	static unsigned __stdcall threadEntryWatchData(void* arg);
	void threadWatchData();
private:
	typedef struct MsgInfo {
		MSG msg; // 传递消息
		LRESULT result; // 传递线程执行结果
		MsgInfo(MSG m) {
			memcpy(&msg, &m, sizeof(MSG));
			result = 0;
		}
		MsgInfo(const MsgInfo& m) {
			if (&m != this) {
				memcpy(&msg, &m.msg, sizeof(m.msg));
				result = m.result;
			}
			else {
				memcpy(&msg, &m, sizeof(MSG));
				result = 0;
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
	unsigned m_threadIdDown;
	unsigned m_threadIdWatch;

	CString m_remoteFile; // 远程文件地址
	CString m_localFile; // 本地保存文件地址

	bool m_isClosed;// 监视是否关闭
	//CImage m_image; // 缓存图片数据

	static unsigned __stdcall threadEntry(void*);
	void threadFunc();
};

