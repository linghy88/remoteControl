
// RemoteClientDlg.h: 头文件
#pragma once
#include "StatusDlg.h"
#include "RemoteClient.h"
#include "afxdialogex.h"
#include "ClientSocket.h"
#include "WatchDlg.h"
#include <string>
#define WM_SEND_PACKET (WM_USER+1) // 自定义消息ID①

#ifndef WM_SEND_PACK_ACK
#define WM_SEND_PACK_ACK (WM_USER+2)
#endif // !WM_SEND_PACK_ACK


// CRemoteClientDlg 对话框
class CRemoteClientDlg : public CDialogEx
{
// 构造
public:
	CRemoteClientDlg(CWnd* pParent = nullptr);	// 标准构造函数
	
// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_REMOTECLIENT_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持

	
// 实现
protected:
	HICON m_hIcon;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()

public:
	CTreeCtrl m_tree;
	DWORD m_serv_address;
	CString m_port;
	CStatusDlg m_dlgStatus;
	afx_msg void OnBnClickedBtntestconn();
	afx_msg void OnBnClickedBtnFileinfo();
	afx_msg void OnNMDblclkTreeDir(NMHDR* pNMHDR, LRESULT* pResult);
	// 初始化UI数据
	void InitUiData();
	// 加载磁盘目录
	void AckDrivers(const std::string& drivers); 
	// 展示文件夹信息
	void AckFileInfo(const FileInfo& pInfo, HTREEITEM hTree);
	// 下载文件到本地
	void AckDownLoadFile(const std::string& strData, FILE* pFile);
	// 删除后，重新刷新
	void AckDeleteFile(const FileInfo& pInfo);
	// 执行ACK确认
	void DealCommand(WORD cmd, std::string& strData, LPARAM lParam);
private:	
	// 获取树目录的路径
	CString GetPath(HTREEITEM hTree);
	void DeleteAllChildren(HTREEITEM hTree);
	void LoadFileInfo(); // 重新加载文件信息
	void LoadCurrentFileInfo(); // 加载当前文件信息
public:
	afx_msg void OnNMClickTreeDir(NMHDR* pNMHDR, LRESULT* pResult);
	// 显示文件
	CListCtrl m_list;
	afx_msg void OnNMRClickListFile(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDownloadFile();
	afx_msg void OnDeleteFile();
	afx_msg void OnOpenFile();
	afx_msg void OnBnClickedBtnStartWatch();
	afx_msg void OnIpnFieldchangedIpaddressServ(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnEnChangeEditPort();
	afx_msg LRESULT OnSendPackAck(WPARAM wParam, LPARAM lParam);
};
