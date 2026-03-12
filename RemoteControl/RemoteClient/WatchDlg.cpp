// WatchDlg.cpp: 实现文件
//

#include "pch.h"
#include "RemoteClient.h"
#include "afxdialogex.h"
#include "WatchDlg.h"
#include "RemoteClientDlg.h"

// CWatchDlg 对话框

IMPLEMENT_DYNAMIC(CWatchDlg, CDialog)

CWatchDlg::CWatchDlg(CWnd* pParent /*=nullptr*/)
	: CDialog(IDD_DLG_WATCH, pParent)
{

}

CWatchDlg::~CWatchDlg()
{
}

void CWatchDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_WATCH, m_picture);
}


BEGIN_MESSAGE_MAP(CWatchDlg, CDialog)
	ON_WM_TIMER()
END_MESSAGE_MAP()


// CWatchDlg 消息处理程序

BOOL CWatchDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	SetTimer(0, 45, NULL); // 50ms发送一个WM_TIMER消息
	return TRUE;  // return TRUE unless you set the focus to a control
	// 异常: OCX 属性页应返回 FALSE
}

void CWatchDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == 0) {
		// 获取启动该对话框的主窗口（CRemoteClientDlg）的指针
		CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
		if (pParent->isHasData()) {
			CRect rect;
			m_picture.GetWindowRect(rect);
			HDC hdc = m_picture.GetDC()->GetSafeHdc();
			// 【关键修复 1】：设置高质量的平滑缩放模式
			SetStretchBltMode(hdc, HALFTONE);
			// 【关键修复 2】：配合 HALFTONE 使用，防止画刷起点错位导致的花屏
			SetBrushOrgEx(hdc, 0, 0, NULL);
			pParent->GetImage().StretchBlt(hdc, 0, 0, rect.Width(), rect.Height(), SRCCOPY);
			// 将数据拷贝到image
			//pParent->GetImage().BitBlt(m_picture.GetDC()->GetSafeHdc(), 0, 0, SRCCOPY);
			m_picture.InvalidateRect(NULL);
			pParent->GetImage().Destroy();
			pParent->SetDataStatus(); // 设为false，即没有数据，被取走了
		}
	}
	CDialog::OnTimer(nIDEvent);
}
