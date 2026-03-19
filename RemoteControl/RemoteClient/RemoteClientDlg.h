
// RemoteClientDlg.h: 头文件
//

#pragma once
#include "StatusDlg.h"
#define WM_SEND_PACKET (WM_USER+1) // 自定义消息ID①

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
	afx_msg void OnBnClickedBtntestconn();
	DWORD m_serv_address;
	CString m_port;
	afx_msg void OnBnClickedBtnFileinfo();
	CTreeCtrl m_tree;
	afx_msg void OnNMDblclkTreeDir(NMHDR* pNMHDR, LRESULT* pResult);
	CStatusDlg m_dlgStatus;
	bool m_isClosed; // 监视对话框是否关闭
private:	
	// 获取树目录的路径
	CString GetPath(HTREEITEM hTree);
	void DeleteAllChildren(HTREEITEM hTree);
	void LoadFileInfo(); // 重新加载文件信息
	void LoadCurrentFileInfo(); // 加载当前文件信息
	
	
private:
	CImage m_image; // 缓存图片数据
	bool m_hasData; // 缓冲区是否有数据
public:
	bool isHasData() const{
		return m_hasData;
	}
	CImage& GetImage() {
		return m_image;
	}
	void SetDataStatus(bool hasData = false) {
		m_hasData = hasData;
	}
public:
	afx_msg void OnNMClickTreeDir(NMHDR* pNMHDR, LRESULT* pResult);
	// 显示文件
	CListCtrl m_list;
	afx_msg void OnNMRClickListFile(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDownloadFile();
	afx_msg void OnDeleteFile();
	afx_msg void OnOpenFile();
	afx_msg void OnBnClickedBtnStartWatch();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnIpnFieldchangedIpaddressServ(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnEnChangeEditPort();
};
