// WatchDlg.cpp: 实现文件
//

#include "pch.h"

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
	ON_WM_LBUTTONDBLCLK()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_RBUTTONDBLCLK()
	ON_WM_RBUTTONDOWN()
	ON_WM_RBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_STN_CLICKED(IDC_WATCH, &CWatchDlg::OnStnClickedWatch)
	ON_BN_CLICKED(IDC_BTN_LOCK, &CWatchDlg::OnBnClickedBtnLock)
	ON_BN_CLICKED(IDC_BTN_UNLOCK, &CWatchDlg::OnBnClickedBtnUnlock)
END_MESSAGE_MAP()


// CWatchDlg 消息处理程序

// 参数的point是控件的
CPoint CWatchDlg::UserPoint2ServerPoint(CPoint& point, bool isGlobalPoint)
{
	CRect rect;
	if (isGlobalPoint) ScreenToClient(&point); // 全局坐标转换为控件
	TRACE("x:%d y:%d\r\n", point.x, point.y);
	m_picture.GetWindowRect(rect);  // 获取控件信息
	TRACE("x:%d y:%d\r\n", rect.Width(), rect.Height());
	// 将控件坐标转换为服务端为图像分辨率下的全局坐标；
	// 先乘可以避免更大的精度丢失
	return CPoint(point.x * m_ObjWidth / rect.Width(),
		point.y * m_ObjHeight / rect.Height());
}

BOOL CWatchDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	SetTimer(0, 10, NULL); // 10ms发送一个WM_TIMER消息，取数据
	m_ObjHeight = -1;
	m_ObjWidth = -1;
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
			// 将数据拷贝到image
			pParent->GetImage().StretchBlt(hdc, 0, 0, rect.Width(), rect.Height(), SRCCOPY);
			// 获取图像长宽
			if ((m_ObjWidth == -1) || (m_ObjHeight == -1)) {
				m_ObjWidth = pParent->GetImage().GetWidth();
				m_ObjHeight = pParent->GetImage().GetHeight();
			}
			pParent->GetImage().GetWidth();
			m_picture.InvalidateRect(NULL);
			pParent->GetImage().Destroy();
			pParent->SetDataStatus(); // 设为false，即没有数据，被取走了
		}
	}
	CDialog::OnTimer(nIDEvent);
}

void CWatchDlg::OnLButtonDblClk(UINT nFlags, CPoint point)
{
	// 保证鼠标没有获得更新前，不会发送鼠标信息到服务端
	if ((m_ObjWidth != -1) && (m_ObjHeight != -1)) {
		TRACE("x:%d y:%d\r\n", point.x, point.y);
		CPoint servPoint = UserPoint2ServerPoint(point);
		TRACE("x:%d y:%d\r\n", point.x, point.y);
		// 封装
		MouseEvent mouse;
		mouse.ptXY = servPoint;
		mouse.nButton = 1; // 左键
		mouse.nAction = 2; // 双击
		// 包
		CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
		pParent->SendMessage(WM_SEND_PACKET, 5 << 1 | 1, (LPARAM)&mouse);
	}
	CDialog::OnLButtonDblClk(nFlags, point);
}

// 事件而非消息
void CWatchDlg::OnStnClickedWatch()
{
	if ((m_ObjWidth != -1) && (m_ObjHeight != -1)) {
		CPoint point;
		GetCursorPos(&point);
		CPoint servPoint = UserPoint2ServerPoint(point, true);
		// 封装
		MouseEvent mouse;
		mouse.ptXY = servPoint;
		mouse.nButton = 1; // 左键
		mouse.nAction = 1; // 单击
		// 包
		CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
		pParent->SendMessage(WM_SEND_PACKET, 5 << 1 | 1, (LPARAM)&mouse);
	}
}

void CWatchDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
	if ((m_ObjWidth != -1) && (m_ObjHeight != -1)) {
		CPoint servPoint = UserPoint2ServerPoint(point);
		// 封装
		MouseEvent mouse;
		mouse.ptXY = servPoint;
		mouse.nButton = 1; // 左键
		mouse.nAction = 4; // 按下
		// 包
		CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
		pParent->SendMessage(WM_SEND_PACKET, 5 << 1 | 1, (LPARAM)&mouse);
	}
	CDialog::OnLButtonDown(nFlags, point);
}

void CWatchDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
	if ((m_ObjWidth != -1) && (m_ObjHeight != -1)) {
		CPoint servPoint = UserPoint2ServerPoint(point);
		// 封装
		MouseEvent mouse;
		mouse.ptXY = servPoint;
		mouse.nButton = 1; // 左键
		mouse.nAction = 8; // 松开
		// 包
		CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
		pParent->SendMessage(WM_SEND_PACKET, 5 << 1 | 1, (LPARAM)&mouse);
	}
	CDialog::OnLButtonUp(nFlags, point);
}

void CWatchDlg::OnRButtonDblClk(UINT nFlags, CPoint point)
{
	if ((m_ObjWidth != -1) && (m_ObjHeight != -1)) {
		CPoint servPoint = UserPoint2ServerPoint(point);
		// 封装
		MouseEvent mouse;
		mouse.ptXY = servPoint;
		mouse.nButton = 2; // 右键
		mouse.nAction = 2; // 双击
		// 包
		CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
		pParent->SendMessage(WM_SEND_PACKET, 5 << 1 | 1, (LPARAM)&mouse);
	}
	CDialog::OnRButtonDblClk(nFlags, point);
}

void CWatchDlg::OnRButtonDown(UINT nFlags, CPoint point)
{
	if ((m_ObjWidth != -1) && (m_ObjHeight != -1)) {
		CPoint servPoint = UserPoint2ServerPoint(point);
		// 封装
		MouseEvent mouse;
		mouse.ptXY = servPoint;
		mouse.nButton = 2; // 右键
		mouse.nAction = 4; // 按下
		// 包
		CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
		pParent->SendMessage(WM_SEND_PACKET, 5 << 1 | 1, (LPARAM)&mouse);
	}
	CDialog::OnRButtonDown(nFlags, point);
}

void CWatchDlg::OnRButtonUp(UINT nFlags, CPoint point)
{
	if ((m_ObjWidth != -1) && (m_ObjHeight != -1)) {
		CPoint servPoint = UserPoint2ServerPoint(point);
		// 封装
		MouseEvent mouse;
		mouse.ptXY = servPoint;
		mouse.nButton = 2; // 右键
		mouse.nAction = 8; // 松开
		// 包
		CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
		pParent->SendMessage(WM_SEND_PACKET, 5 << 1 | 1, (LPARAM)&mouse);
	}
	CDialog::OnRButtonUp(nFlags, point);
}

void CWatchDlg::OnMouseMove(UINT nFlags, CPoint point)
{
	if ((m_ObjWidth != -1) && (m_ObjHeight != -1)) {
		CPoint servPoint = UserPoint2ServerPoint(point);
		// 封装
		MouseEvent mouse;
		mouse.ptXY = servPoint;
		mouse.nAction = 0; // 无按键
		mouse.nButton = 8; // 移动
		// 包
		CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
		pParent->SendMessage(WM_SEND_PACKET, 5 << 1 | 1, (LPARAM)&mouse);
	}
	CDialog::OnMouseMove(nFlags, point);
}



void CWatchDlg::OnOK()
{
	// 重写：关闭回车键信息接收

	//CDialog::OnOK();
}

void CWatchDlg::OnBnClickedBtnLock()
{

	CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
	pParent->SendMessage(WM_SEND_PACKET, 7 << 1 | 1);
}

void CWatchDlg::OnBnClickedBtnUnlock()
{
	CRemoteClientDlg* pParent = (CRemoteClientDlg*)GetParent();
	pParent->SendMessage(WM_SEND_PACKET, 8 << 1 | 1);
}
