
// RemoteClientDlg.cpp: 实现文件

#include "pch.h"
#include "framework.h"
#include "RemoteClientDlg.h"
#include"ClientController.h"
#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 用于应用程序“关于”菜单项的 CAboutDlg 对话框
// main分支内容
class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

	// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	// 实现
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CRemoteClientDlg 对话框
CRemoteClientDlg::CRemoteClientDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_REMOTECLIENT_DIALOG, pParent)
	, m_serv_address(0)
	, m_port(_T(""))
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CRemoteClientDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_IPAddress(pDX, IDC_IPADDRESS_SERV, m_serv_address);
	DDX_Text(pDX, IDC_EDIT_PORT, m_port);
	DDX_Control(pDX, IDC_TREE_DIR, m_tree);
	DDX_Control(pDX, IDC_LIST_FILE, m_list);
}

BEGIN_MESSAGE_MAP(CRemoteClientDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(BtnTestConn, &CRemoteClientDlg::OnBnClickedBtntestconn)
	ON_BN_CLICKED(IDC_BTN_FILEINFO, &CRemoteClientDlg::OnBnClickedBtnFileinfo)
	ON_NOTIFY(NM_DBLCLK, IDC_TREE_DIR, &CRemoteClientDlg::OnNMDblclkTreeDir)
	ON_NOTIFY(NM_CLICK, IDC_TREE_DIR, &CRemoteClientDlg::OnNMClickTreeDir)
	ON_NOTIFY(NM_RCLICK, IDC_LIST_FILE, &CRemoteClientDlg::OnNMRClickListFile)
	ON_COMMAND(ID_DOWNLOAD_FILE, &CRemoteClientDlg::OnDownloadFile)
	ON_COMMAND(ID_DELETE_FILE, &CRemoteClientDlg::OnDeleteFile)
	ON_COMMAND(ID_OPEN_FIEL, &CRemoteClientDlg::OnOpenFile)
	ON_BN_CLICKED(IDC_BTN_START_WATCH, &CRemoteClientDlg::OnBnClickedBtnStartWatch)
	ON_WM_TIMER()
	ON_NOTIFY(IPN_FIELDCHANGED, IDC_IPADDRESS_SERV, &CRemoteClientDlg::OnIpnFieldchangedIpaddressServ)
	ON_EN_CHANGE(IDC_EDIT_PORT, &CRemoteClientDlg::OnEnChangeEditPort)
	ON_MESSAGE(WM_SEND_PACK_ACK, &CRemoteClientDlg::OnSendPackAck)
END_MESSAGE_MAP()


// CRemoteClientDlg 消息处理程序

BOOL CRemoteClientDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 将“关于...”菜单项添加到系统菜单中。

	// IDM_ABOUTBOX 必须在系统命令范围内。
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	InitUiData();

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CRemoteClientDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。  对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CRemoteClientDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CRemoteClientDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

// 连接测试
void CRemoteClientDlg::OnBnClickedBtntestconn()
{
	CClientController::getInstance().SendCommandPack(GetSafeHwnd(), 2001);
}

// 获取磁盘分区信息
void CRemoteClientDlg::OnBnClickedBtnFileinfo()
{

	bool ret = CClientController::getInstance().SendCommandPack(GetSafeHwnd(), 1);
	if (!ret) {
		AfxMessageBox("发送命令包失败");
	}
}

// 获取根目录
CString CRemoteClientDlg::GetPath(HTREEITEM hTree)
{
	CString strRet, strTmp;
	do { // 从目录最里层开始向外遍历
		strTmp = m_tree.GetItemText(hTree); // 获取里层文件:"1" -> "2"
		strRet = strTmp + "\\" + strRet; // "1\\" -> "2\\1\\"
		hTree = m_tree.GetParentItem(hTree); // 转到父节点
	} while (hTree);
	return strRet;
}

// 清空子文件
void CRemoteClientDlg::DeleteAllChildren(HTREEITEM hTree)
{
	HTREEITEM sub = m_tree.GetChildItem(hTree);
	while (sub != NULL) {
		m_tree.DeleteItem(sub);
		sub = m_tree.GetChildItem(hTree); // 获取下一个
	}
}

void CRemoteClientDlg::LoadFileInfo()
{
	CClientController& controller = CClientController::getInstance();
	CPoint ptMouse;
	GetCursorPos(&ptMouse); // 获取鼠标在屏幕坐标系下的位置
	m_tree.ScreenToClient(&ptMouse); // 把屏幕坐标转换为树形控件的客户区坐标
	HTREEITEM hTreeSelect = m_tree.HitTest(ptMouse, 0); // 检测鼠标位置是否命中树形控件的某个节点，返回该节点句柄
	CString strPath = GetPath(hTreeSelect);
	if (hTreeSelect == NULL)
		return;
	DeleteAllChildren(hTreeSelect); // 在每次双击之前，先清空当前子文件，避免无限添加文件
	m_list.DeleteAllItems();
	TRACE("hTreeSelect = %08x\r\n", hTreeSelect);
	bool ret = controller.SendCommandPack(GetSafeHwnd(), 2, false, (BYTE*)(LPCTSTR)strPath,
		strPath.GetLength(), (LPARAM)hTreeSelect);
	if (!ret) {
		TRACE("ret = %d\r\b", ret);
		return;
	}
}

void CRemoteClientDlg::LoadCurrentFileInfo()
{
	CClientController& controller = CClientController::getInstance();
	HTREEITEM hTree = m_tree.GetSelectedItem(); // 获取当前文件夹item
	CString strPath = GetPath(hTree);
	m_list.DeleteAllItems();
	controller.SendCommandPack(GetSafeHwnd(), 2, false, (BYTE*)(LPCTSTR)strPath,
		strPath.GetLength());
}



void CRemoteClientDlg::OnNMDblclkTreeDir(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	LoadFileInfo();
}

void CRemoteClientDlg::InitUiData()
{
	// 设置此对话框的图标。当应用程序主窗口不是对话框时，框架将自动执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	//m_serv_address = 0x7F000001; //127.0.0.1
	m_serv_address = 0xC0A8F483; // 192.168.244.131(虚拟机)
	m_port = "8889";
	CClientController& Controller = CClientController::getInstance();
	Controller.UpdateAddress(m_serv_address, atoi(m_port));
	UpdateData(false); // 变量流到控件
	m_dlgStatus.Create(IDD_DLG_STATUS);
	m_dlgStatus.ShowWindow(SW_HIDE);
}

void CRemoteClientDlg::AckDrivers(const std::string& drivers)
{
	std::string dr;
	m_tree.DeleteAllItems(); // 先清空
	for (auto c : drivers) {
		if (c == ',') {
			dr += ":"; // 磁盘下面以“:”结束
			HTREEITEM hTemp = m_tree.InsertItem(dr.c_str(), TVI_ROOT, TVI_LAST); // 追加到根目录的最后
			m_tree.InsertItem(_T(""), hTemp, TVI_LAST); // 添加一个空目录在下面
			dr.clear();
			continue;
		}
		dr += c;
	}
}

void CRemoteClientDlg::AckFileInfo(const FileInfo& Info, HTREEITEM hParent)
{
	if (Info.IsValid) { // 是否为有效文件
		TRACE("isdir:%01x filename:[%s]\r\n", Info.IsDirectory, Info.fileName);
		if (Info.IsDirectory) {
			if (!strcmp(Info.fileName, ".") || !strcmp(Info.fileName, ".."))
				return;
			HTREEITEM hTemp = m_tree.InsertItem(Info.fileName, hParent, TVI_LAST);
			m_tree.InsertItem(_T(""), hTemp, TVI_LAST);
			m_tree.Expand(hParent, TVE_EXPAND);
		}
		else { // 文件
			m_list.InsertItem(0, Info.fileName); // 插入到m_list
		}
	}
}

void CRemoteClientDlg::AckDownLoadFile(const std::string& strData, FILE* pFile)
{
	static long long nLength = 0, count = 0;
	if (nLength == 0) {
		nLength = *(long long*)strData.c_str(); // 获取长度
		if (nLength == 0) {
			CClientController::getInstance().DownLoadEnd();
			TRACE("文件长度为0\r\n");
		}
	}
	else if (nLength > 0 && count >= nLength) {
		fclose(pFile);
		nLength = 0;
		count = 0;
		CClientController::getInstance().DownLoadEnd();
		MessageBox("下载文件完成", "完成");
	}
	else {
		// 写入文件
		size_t wLen = fwrite(strData.c_str(), 1, strData.size(), pFile);
		count += (long long)wLen;
	}
}

void CRemoteClientDlg::AckDeleteFile(const FileInfo& Info)
{
	while (Info.IsValid) { // 是否为有效文件
		TRACE("isdir:%01x filename:[%s]\r\n", Info.IsDirectory, Info.fileName);
		if (!Info.IsDirectory) {
			m_list.InsertItem(0, Info.fileName); // 插入到m_list
		}
	}
}

void CRemoteClientDlg::DealCommand(WORD cmd, std::string& strData, LPARAM lParam)
{
	switch (cmd) {
	case 1: // 驱动信息
		AckDrivers(strData);
		TRACE("展示驱动\r\n");
		break;
	case 2: //展示文件信息			
		AckFileInfo(*(FileInfo*)strData.data(), (HTREEITEM)lParam);
		TRACE("展示文件\r\n");
		break;
	case 3:
		MessageBox("打开文件完成", "操作完成", MB_ICONINFORMATION);
		break;
	case 4: // 文件下载	
		AckDownLoadFile(strData, (FILE*)lParam);
		TRACE("下载文件\r\n");
		break;
	case 9: // 删除
		AckDeleteFile(*(FileInfo*)strData.data());
		MessageBox("删除文件完成", "操作完成", MB_ICONINFORMATION);
		break;
	case 2001: // 测试连接
		MessageBox("连接测试成功", "操作完成", MB_ICONINFORMATION);
		break;
	default:
		TRACE("cmd错误\r\n");
		break;
	}
}

void CRemoteClientDlg::OnNMClickTreeDir(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	LoadFileInfo();
}

// 右键单击
void CRemoteClientDlg::OnNMRClickListFile(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	*pResult = 0;
	CPoint ptMouse, ptList;
	GetCursorPos(&ptMouse); // 获取鼠标当前的屏幕坐标
	ptList = ptMouse;
	m_list.ScreenToClient(&ptList); // 转换为客户端坐标
	int ListSelected = m_list.HitTest(ptList); // 检测鼠标坐标是否落在 m_list 的有效列表项上
	if (ListSelected < 0) return;
	CMenu menu;
	menu.LoadMenu(IDR_MENU_RCLICK);
	CMenu* pPup = menu.GetSubMenu(0);
	if (pPup) {
		// 使用原始坐标
		pPup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, ptMouse.x, ptMouse.y, this);
	}
}

void CRemoteClientDlg::OnDownloadFile()
{
	HTREEITEM hTree = m_tree.GetSelectedItem();
	CString strPath = GetPath(hTree); // 文件夹绝对路径
	int mark = m_list.GetSelectionMark();
	CString strFile = m_list.GetItemText(mark, 0); // 获取文件名
	CClientController::getInstance().DownloadFile(strPath + strFile);
}

// 删除文件
void CRemoteClientDlg::OnDeleteFile()
{
	HTREEITEM hSelected = m_tree.GetSelectedItem();
	CString strPath = GetPath(hSelected);
	int mark = m_list.GetSelectionMark();
	CString strFile = m_list.GetItemText(mark, 0);
	strPath += strFile;
	int ret = CClientController::getInstance().SendCommandPack(GetSafeHwnd(),
		9, true, (BYTE*)(LPCSTR)strPath, strPath.GetLength());
	if (ret < 0) {
		TRACE("ret = %d\r\n", ret);
		AfxMessageBox("删除文件失败");
	}
	LoadCurrentFileInfo(); // 重新加载文件
}
// 运行/打开文件
void CRemoteClientDlg::OnOpenFile()
{
	HTREEITEM hSelected = m_tree.GetSelectedItem();
	CString strPath = GetPath(hSelected); // 获取路径
	int mark = m_list.GetSelectionMark();
	CString strFile = m_list.GetItemText(mark, 0); // 获取文件名
	strPath += strFile;
	int ret = CClientController::getInstance().SendCommandPack(GetSafeHwnd(),
		3, true, (BYTE*)(LPCSTR)strPath, strPath.GetLength());
	if (ret < 0) {
		AfxMessageBox("打开文件失败");
	}
}

void CRemoteClientDlg::OnBnClickedBtnStartWatch()
{
	CClientController::getInstance().WatchData();
}

void CRemoteClientDlg::OnIpnFieldchangedIpaddressServ(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMIPADDRESS pIPAddr = reinterpret_cast<LPNMIPADDRESS>(pNMHDR);
	UpdateData(); // 将控件数据流向绑定的变量，如下两个
	CClientController& Controller = CClientController::getInstance();
	Controller.UpdateAddress(m_serv_address, atoi(m_port));
	*pResult = 0;
}

void CRemoteClientDlg::OnEnChangeEditPort()
{
	UpdateData(); // 将控件数据流向绑定的变量，如下两个
	CClientController& Controller = CClientController::getInstance();
	Controller.UpdateAddress(m_serv_address, atoi(m_port));
}

// 对应答包单独做处理
LRESULT CRemoteClientDlg::OnSendPackAck(WPARAM wParam, LPARAM lParam) {
	CPacket* pack = (CPacket*)wParam;
	if (lParam == -1 || lParam == -2) {
		TRACE("失败：%d\r\n", (int)lParam);
	}
	else if (lParam == 1) {
		TRACE("对方套接字关闭失败：%d\r\n", (int)lParam);
	}
	else {
		if (pack != nullptr) {
			CPacket head = *pack;
			TRACE("cmd=%d\r\n", pack->sCmd);
			DealCommand(pack->sCmd, head.strData, lParam);
		}
	}
	delete pack;
	return 0;
}