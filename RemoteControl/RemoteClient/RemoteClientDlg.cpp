
// RemoteClientDlg.cpp: 实现文件

#include "pch.h"
#include "framework.h"
#include "RemoteClient.h"
#include "RemoteClientDlg.h"
#include "afxdialogex.h"
#include "ClientSocket.h"
#include "StatusDlg.h"
#include "WatchDlg.h"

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
	, m_hasData(false)
	, m_isClosed(true)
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
	// 注册消息ID对应的响应函数③
	ON_MESSAGE(WM_SEND_PACKET, &CRemoteClientDlg::OnSendPacket)
	ON_BN_CLICKED(IDC_BTN_START_WATCH, &CRemoteClientDlg::OnBnClickedBtnStartWatch)
	ON_WM_TIMER()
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

	// 设置此对话框的图标。  当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	//m_serv_address = 0x7F000001; //127.0.0.1
	m_serv_address = 0xC0A8F483; // 192.168.244.131(虚拟机)
	m_port = "8889";
	UpdateData(false); // 变量流到控件
	m_dlgStatus.Create(IDD_DLG_STATUS);
	m_dlgStatus.ShowWindow(SW_HIDE);
	m_hasData = false;// 初始化为没有数据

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

int CRemoteClientDlg::SendCommandPack(int nCmd, bool isAutoClose, BYTE* pData, size_t nLength)
{
	UpdateData(); // 将控件数据流向绑定的变量，如下两个
	if (!CClientSocket::getInstance().InitScoket(m_serv_address, atoi((LPCTSTR)m_port))) {
		return -1;
	}
	CPacket pack(nCmd, pData, nLength);
	//pack.dump();
	//TRACE("%s\r\n", pack.strData.c_str());
	if (!CClientSocket::getInstance().SendData(pack)) {
		TRACE("发送失败%d\r\n", __LINE__);
		return -1;
	}
	int ret = CClientSocket::getInstance().DealCommand();
	TRACE("ack:cmd = %d\r\n", ret);
	if (isAutoClose)
		CClientSocket::getInstance().CloseSock();
	return ret;
}

// 连接测试
void CRemoteClientDlg::OnBnClickedBtntestconn()
{
	int ret = SendCommandPack(2001);
}

// 获取磁盘分区信息
void CRemoteClientDlg::OnBnClickedBtnFileinfo()
{
	int ret = SendCommandPack(1);
	if (ret < 0) {
		AfxMessageBox("发送命令包失败");
	}
	CClientSocket& pClient = CClientSocket::getInstance();
	std::string drivers = pClient.GetCpacket().strData;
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
	CPoint ptMouse;
	GetCursorPos(&ptMouse); // 获取鼠标在屏幕坐标系下的位置
	m_tree.ScreenToClient(&ptMouse); // 把屏幕坐标转换为树形控件的客户区坐标
	HTREEITEM hTreeSelect = m_tree.HitTest(ptMouse, 0); // 检测鼠标位置是否命中树形控件的某个节点，返回该节点句柄
	CString strPath = GetPath(hTreeSelect);
	if (hTreeSelect == NULL)
		return;
	if (m_tree.GetChildItem(hTreeSelect) == NULL) // 没有子目录，即文件，直接返回，不展开
		return;

	DeleteAllChildren(hTreeSelect); // 在每次双击之前，先清空当前子文件，避免无限添加文件
	m_list.DeleteAllItems();
	// 需要不断接收服务端发过来的文件信息，要长连接
	int ret = SendCommandPack(2, false, (BYTE*)(LPCTSTR)strPath, strPath.GetLength());
	if (ret < 0) return;
	int count = 0;
	pFileInfo pInfo = (pFileInfo)CClientSocket::getInstance().GetCpacket().strData.data(); // 拿到服务端返回的数据
	while (pInfo->IsValid) { // 是否为有效文件
		TRACE("isdir:%01x filename:[%s]\r\n", pInfo->IsDirectory, pInfo->fileName);
		if (pInfo->IsDirectory) {
			if (!strcmp(pInfo->fileName, ".") || !strcmp(pInfo->fileName, "..")) {
				int cmd = CClientSocket::getInstance().DealCommand(); // 再次接收下一个数据
				TRACE("ack:%d\r\n,", cmd);
				if (cmd < 0) return;
				pInfo = (pFileInfo)CClientSocket::getInstance().GetCpacket().strData.data(); // 更新pInfo

				continue;
			}
			HTREEITEM hTemp = m_tree.InsertItem(pInfo->fileName, hTreeSelect, TVI_LAST);
			m_tree.InsertItem(_T(""), hTemp, TVI_LAST);
			count++;
		}
		else { // 文件
			m_list.InsertItem(0, pInfo->fileName); // 插入到m_list
			count++;
		}
		int cmd = CClientSocket::getInstance().DealCommand(); // 再次接收下一个数据
		TRACE("ack:%d\r\n,", cmd);
		if (cmd < 0) return;
		pInfo = (pFileInfo)CClientSocket::getInstance().GetCpacket().strData.c_str(); // 更新pInfo

	}
	TRACE("client count = %d\r\n", count);
	CClientSocket::getInstance().CloseSock();
}

void CRemoteClientDlg::LoadCurrentFileInfo()
{
	HTREEITEM hTree = m_tree.GetSelectedItem(); // 获取当前文件夹item
	CString strPath = GetPath(hTree);
	m_list.DeleteAllItems();

	// 获取文件信息
	int ret = SendCommandPack(2, false, (BYTE*)(LPCTSTR)strPath, strPath.GetLength());
	if (ret < 0) return;
	pFileInfo pInfo = (pFileInfo)CClientSocket::getInstance().GetCpacket().strData.data(); // 拿到服务端返回的数据
	while (pInfo->IsValid) { // 是否为有效文件
		TRACE("isdir:%01x filename:[%s]\r\n", pInfo->IsDirectory, pInfo->fileName);
		if (!pInfo->IsDirectory) {
			m_list.InsertItem(0, pInfo->fileName); // 插入到m_list
		}
		int cmd = CClientSocket::getInstance().DealCommand(); // 再次接收下一个数据
		TRACE("ack:%d\r\n,", cmd);
		if (cmd < 0) return;
		pInfo = (pFileInfo)CClientSocket::getInstance().GetCpacket().strData.c_str(); // 更新pInfo
	}

	CClientSocket::getInstance().CloseSock();
}



void CRemoteClientDlg::OnNMDblclkTreeDir(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	LoadFileInfo();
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

void CRemoteClientDlg::threadDownloadFile()
{
	int mark = m_list.GetSelectionMark();
	CString strFile = m_list.GetItemText(mark, 0);
	// 打开文件选择对话框
	CFileDialog dlg(TRUE, "*", strFile, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, NULL, this);
	if (dlg.DoModal() != IDOK) {
		m_dlgStatus.ShowWindow(SW_HIDE); // 下载完成/失败，就隐藏窗口
		return; // 用户没有选择文件，直接返回
	}

	CClientSocket& client = CClientSocket::getInstance();
	FILE* pFile = NULL;
	errno_t err = fopen_s(&pFile, dlg.GetPathName(), "wb+");
	if (err != 0) {
		EndWaitCursor();
		AfxMessageBox("打开文件失败");
		m_dlgStatus.ShowWindow(SW_HIDE); // 下载完成/失败，就隐藏窗口
		client.CloseSock();
		EndWaitCursor();
		return;
	}
	do {
		HTREEITEM selectItem = m_tree.GetSelectedItem();
		CString strPath = GetPath(selectItem); // 获取目录路径
		CString filePath = strPath + strFile;
		TRACE("%s\r\n", (LPCSTR)filePath);
		//int ret = SendCommandPack(4, false, (BYTE*)(LPCSTR)filePath, filePath.GetLength());
		// 使用消息ID对应的函数，并传入参数⑤
		int ret = (int)SendMessage(WM_SEND_PACKET, 4 << 1 | 0, (LPARAM)(LPCSTR)filePath);
		if (ret < 0) {
			TRACE("ret = %d\r\n", ret);
			AfxMessageBox("下载文件失败");
			break;
		}

		long long nLength = *(long long*)client.GetCpacket().strData.c_str(); // 获取长度
		if (nLength == 0) {
			AfxMessageBox("文件下载失败或者文件为空");
			break;
		}
		long long count = 0;

		do {
			ret = client.DealCommand();
			if (ret < 0) {
				TRACE("ret = %d\r\n", ret);
				AfxMessageBox("处理文件数据失败");
				fclose(pFile);
				m_dlgStatus.ShowWindow(SW_HIDE);
				client.CloseSock();
				EndWaitCursor();
				return;
			}
			// 写入文件
			size_t wLen = fwrite(client.GetCpacket().strData.c_str(), 1, client.GetCpacket().strData.size(), pFile);
			count += (long long)wLen;
		} while (count < nLength);
		MessageBox("下载完成", "完成");
	} while (0);

	if (pFile) {
		fclose(pFile);
	}
	m_dlgStatus.ShowWindow(SW_HIDE);
	client.CloseSock();
	EndWaitCursor();
}

void CRemoteClientDlg::threadEntryDownloadFile(void* arg)
{
	CRemoteClientDlg* thiz = (CRemoteClientDlg*)arg;
	thiz->threadDownloadFile();
	_endthread();
}

// 下载文件
void CRemoteClientDlg::OnDownloadFile()
{
	// 传入this这个类
	_beginthread(CRemoteClientDlg::threadEntryDownloadFile, 0, this);
	BeginWaitCursor(); // 将光标设置为等待状态
	m_dlgStatus.ShowWindow(SW_SHOW); // 先展示主窗口
	m_dlgStatus.m_info.SetWindowText("文件下载中");
	m_dlgStatus.m_info.ShowWindow(SW_SHOW); // 再展示Edit控件
	m_dlgStatus.CenterWindow(this);
	m_dlgStatus.m_info.SetActiveWindow(); // 激活窗口
}

void CRemoteClientDlg::threadEntryWatchData(void* arg)
{
	
	CRemoteClientDlg* thiz = (CRemoteClientDlg*)arg;
	thiz->threadWatchData();
	_endthread();
}

void CRemoteClientDlg::threadWatchData()
{
	Sleep(50);
	//CClientSocket* client = nullptr;
	//do {
	//	client = &CClientSocket::getInstance();
	//} while (client == nullptr); // 循环直到成功
	CClientSocket* client = &CClientSocket::getInstance();
	while (m_isClosed == false) { // 对话框没有关闭
		if (m_hasData == false) {
			CPacket pack(6, NULL, 0);
			// 包含了初始化网络，1：自动关闭，表示只需要发送一个请求
			int ret = (int)SendMessage(WM_SEND_PACKET, 6 << 1 | 1, NULL);
			if (ret == 6) {
				BYTE* pData = (BYTE*)client->GetCpacket().strData.c_str();
				IStream* pStream = NULL; // 流
				HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, 0); // 内存块
				if (hMem == NULL) {
					Sleep(1); // 同下
					continue;
				}
				// 创建基于内存块的流对象
				HRESULT hRet = CreateStreamOnHGlobal(hMem, TRUE, &pStream);
				if (hRet == S_OK) {
					ULONG length = 0;
					// 写到流里面
					pStream->Write(pData, (ULONG)client->GetCpacket().strData.length(), &length);
					LARGE_INTEGER bg = { 0 };
					pStream->Seek(bg, STREAM_SEEK_SET, NULL); //指针设为开头
					m_image.Load(pStream); // 加载到缓存(image变量)
					m_hasData = true;
				}
				pStream->Release();
			}
		}
		else {
			// 避免SendData时，客户端连接异常断开，导致CPU无限循环发CPacket
			Sleep(1);
		}
	}
}

// 删除文件
void CRemoteClientDlg::OnDeleteFile()
{
	HTREEITEM hSelected = m_tree.GetSelectedItem();
	CString strPath = GetPath(hSelected);
	int mark = m_list.GetSelectionMark();
	CString strFile = m_list.GetItemText(mark, 0);
	strPath += strFile;
	int ret = SendCommandPack(9, true, (BYTE*)(LPCSTR)strPath, strPath.GetLength());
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
	int ret = SendCommandPack(3, true, (BYTE*)(LPCSTR)strPath, strPath.GetLength());
	if (ret < 0) {
		AfxMessageBox("打开文件失败");
	}
}
// 实现消息响应函数④
LRESULT CRemoteClientDlg::OnSendPacket(WPARAM wParam, LPARAM lParam)
{
	int ret = -1;
	int cmd = (int)(wParam >> 1);
	CString strPath;
	switch (cmd)
	{
	case 4: // 请求文件下载
		strPath = (LPCSTR)lParam; // 需要具体的文件名长度，因此单独定义strPath
		ret = SendCommandPack(cmd, wParam & 1, (BYTE*)(LPCSTR)strPath, strPath.GetLength());
		break;
	case 5: // 鼠标操作
		ret = SendCommandPack(cmd, wParam & 1, (BYTE*)(LPCSTR)lParam, sizeof(MouseEv));
	case 6: // 请求屏幕数据
		ret = SendCommandPack(cmd, wParam & 1);
		break;
	case 7: // 锁机
		ret = SendCommandPack(cmd, NULL);
		break;
	case 8: // 解锁
		ret = SendCommandPack(cmd, NULL);
		break;
	}
	return ret;
}


void CRemoteClientDlg::OnBnClickedBtnStartWatch()
{
	m_isClosed = false; // 开启监视线程
	CWatchDlg dlg(this); // 实例化，开启定时
	HANDLE hTread = (HANDLE)_beginthread(threadEntryWatchData, 0, this);
	dlg.DoModal(); // 模态对话框,阻塞直到对话框关闭
	m_isClosed = true; // 关闭监视线程
	// 让主线程等 500ms，给线程足够的时间回收资源
	WaitForSingleObject(hTread,500); 
}

void CRemoteClientDlg::OnTimer(UINT_PTR nIDEvent)
{
	CDialogEx::OnTimer(nIDEvent);
}
