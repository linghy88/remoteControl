#pragma once
#include"ClientSocket.h"
#include"RemoteClient.h"
#include"StatusDlg.h"
#include"WatchDlg.h"
#include"RemoteClientDlg.h"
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
protected:
	CClientController() :
		m_statusDlg(&m_remoteDlg),
		m_watchDlg(&m_remoteDlg),
		m_threadId(-1),
		m_hEvent(INVALID_HANDLE_VALUE){}

	~CClientController() {
		WaitForSingleObject(m_hEvent,100); // 等待子线程资源先释放
		CloseHandle(m_hEvent);
	}

	LRESULT OnSendPack(UINT Msg, WPARAM wParam, LPARAM lParam);
	LRESULT OnSendData(UINT Msg, WPARAM wParam, LPARAM lParam);
	LRESULT OnShowStatus(UINT Msg, WPARAM wParam, LPARAM lParam);
	LRESULT OnShowWatch(UINT Msg, WPARAM wParam, LPARAM lParam);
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

	static unsigned __stdcall threadEntry(void*);
	void threadFunc();
};

