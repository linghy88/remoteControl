// RemoteControl.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include "pch.h"
#include "framework.h"
#include "RemoteControl.h"
#include "ServerSocket.h"
#include <direct.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// 唯一的应用程序对象
// 测试
CWinApp theApp;   

using namespace std;

// 输出数据包
void Dump(BYTE* pData, size_t nSize) {
    std::string strOut;
    for (int i = 0; i < nSize; ++i) {
        char buf[8]{};
        if (i > 0 && (i % 15) == 0) strOut += "\n";
        snprintf(buf, sizeof(buf), "%02X ", pData[i] & 0xFF);
        strOut += buf;
    }
    strOut += "\n";
    OutputDebugStringA(strOut.c_str());
}

// 获取设备信息（磁盘）
int GetDriveInfo() {
    std::string result;
    for (int i = 1; i <= 26; ++i) {
        if (_chdrive(i) == 0) { // 检查分区是否存在
            //if(result.size()>0) 
            result += 'A' + i - 1;
            result += ',';
        }
    }
    CPacket pack(1, (BYTE*)result.c_str(), result.length());
    //Dump((BYTE*)pack.GetData(), pack.size());
    pack.dump();
    CServerSocket::getInstance().SendData(pack);
    return 0;
}

#include<io.h>
#include <string>
// 获取文件信息
int GetFileInfo() {
    std::string strPath;
    if (CServerSocket::getInstance().GetFilePath(strPath) == false) {
        OutputDebugString(_T("命令错误：不是获取文件列表信息！"));
        return -1;
    }
    if (_chdir(strPath.c_str()) != 0) { // 改变目录失败：目录不存在
        FileInfo finfo;
        CPacket pack(2, (BYTE*)&finfo, sizeof(finfo));
        CServerSocket::getInstance().SendData(pack);
        OutputDebugString(_T("无权限访问指定路径"));
        return -2;
    }
    _finddata_t fileData; // 接收第一个匹配文件的详细信息
    intptr_t hfind = 0; // 文件句柄,必须定义为intptr_t类型
    if ((hfind = _findfirst("*", &fileData)) == -1) {
        FileInfo finfo;
        memset(&finfo, 0, sizeof(finfo));
        CPacket pack(2, (BYTE*)&finfo, sizeof(finfo));
        CServerSocket::getInstance().SendData(pack);
        OutputDebugString(_T("指定文件路径不存在"));
        return -3;
    }
    int count = 0;
    do {
        FileInfo finfo;
        memset(&finfo, 0, sizeof(finfo));
        finfo.IsDirectory = (fileData.attrib & _A_SUBDIR); // 判断是否为文件夹
        // fileData.name为260字节，使用sizeof则为固定260，拷贝到finfo.fileName，导致栈溢出
        // strlen计算的是'\0'之前的实际字节数
        finfo.IsValid = TRUE;
        memcpy(finfo.fileName, fileData.name, strlen(fileData.name) + 1); //拷贝'\0'
        TRACE("[%s]\r\n", finfo.fileName);
        CPacket pack(2, (BYTE*)&finfo, sizeof(finfo));
        //pack.dump();
        CServerSocket::getInstance().SendData(pack); // 一个一个文件的发，提高用户交互
        count++;
    } while (_findnext(hfind, &fileData) == 0);
    TRACE("server count = %d\r\n", count);
    // 发送一个空包,表示没文件了
    FileInfo finfo;
    memset(&finfo, 0, sizeof(finfo));
    finfo.IsValid = FALSE;
    CPacket pack(2, (BYTE*)&finfo, sizeof(finfo));
    CServerSocket::getInstance().SendData(pack);
    _findclose(hfind);
    return 0;
}

// 运行指定文件
int RunFile() {
    std::string strPath;
    CServerSocket::getInstance().GetFilePath(strPath);
    //调用系统默认程序打开文件 / URL / 目录
    INT_PTR nRet = (INT_PTR)ShellExecuteA(NULL, NULL, strPath.c_str(), NULL, NULL, SW_SHOWNORMAL);
    if (nRet <= 32) {
        // 解析失败原因（可选，便于调试）
        std::string errMsg = "错误：打开文件失败，错误码=" + std::to_string(nRet);
        OutputDebugStringA(errMsg.c_str());

        // 根据错误码返回不同值（便于定位问题）
        return (int)nRet; // 失败码：2=文件未找到，3=路径未找到，5=权限拒绝等
    }
    CPacket pack(3, NULL, 0);
    CServerSocket::getInstance().SendData(pack);
    return 0;
}

// 下载指定文件
int DownloadFile() {
    std::string strPath;
    long long dataSize = 0; // 数据长度
    CServerSocket::getInstance().GetFilePath(strPath);

    FILE* pFile = NULL;
    // 打开文件，准备发送到客户端，以读、二进制方式(文本模式不能打开二进制)打开
    // 有些情况文件打开失败，返回的pFile也不为空，所以使用fopen_s更安全。
    errno_t err = fopen_s(&pFile, strPath.c_str(), "rb");
    TRACE("%s\r\n", strPath.c_str());
    if (err != 0) { // 打开失败
        CPacket pack(4, (BYTE*)&dataSize, 8); // 发送空包
        CServerSocket::getInstance().SendData(pack);
        return -1;
    }
    if (pFile != NULL) {
        fseek(pFile, 0, SEEK_END); // 文件指针移到末尾
        dataSize = _ftelli64(pFile); // 从文件开始到文件指针的长度
        CPacket head(4, (BYTE*)&dataSize, 8);
        CServerSocket::getInstance().SendData(head); // 发送文件总长度，做进度条
        fseek(pFile, 0, SEEK_SET); // ！！！重新置为文件开头

        char buf[1024]{};
        size_t readlen = 0;
        do {
            readlen = fread(buf, 1, 1024, pFile);
            CPacket pack(4, (BYTE*)buf, readlen);
            CServerSocket::getInstance().SendData(pack);
        } while (readlen >= 1024); // 只要文件数据<1024，说明后续已经没有数据了
    }
    CPacket pack(4, NULL, 0);
    CServerSocket::getInstance().SendData(pack);
    fclose(pFile);
    return 0;
}

int MouseEvent() {
    MouseEv mouse;
    if (!CServerSocket::getInstance().GetMouseData(mouse)) {
        OutputDebugString(_T("获取鼠标信息失败！"));
        return -1;
    }
    DWORD nFlags = 0; 
     // 低位表示按键
    switch (mouse.nButton) {
    case 1: // 左键
        nFlags = 1;
        break;
    case 2: // 右键
        nFlags = 2;
        break;
    case 4: // 齿轮
        nFlags = 4;
        break;
    case 8:  // 移动，无按键
        nFlags = 8;
        break;
    default:
        break;
    }
    // 记录鼠标位置
    if (nFlags != 8) SetCursorPos(mouse.ptXY.x, mouse.ptXY.y);

    // 高位表示操作,需要使用 | 操作
    switch (mouse.nAction) {
    case 1: // 单击
        nFlags |= 0x10;
        break;
    case 2: // 双击
        nFlags |= 0x20;
        break;
    case 4: // 按下
        nFlags |= 0x40;
        break;
    case 8: // 松开
        nFlags |= 0x80;
        break;
    default:
        break;
    }
    switch (nFlags) {
    case 0x21: // 左键双击
        mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, GetMessageExtraInfo()); //GetMessageExtraInfo；获取当前键盘鼠标的额外信息
        mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, GetMessageExtraInfo());
    case 0x11: // 左键单击
        mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, GetMessageExtraInfo()); 
        mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, GetMessageExtraInfo());
        break;
    case 0x41: // 左键按下
        mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, GetMessageExtraInfo());
        break;
    case 0x81: // 左键松开
        mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, GetMessageExtraInfo());
        break;
    case 0x22: // 右键双击
        mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, GetMessageExtraInfo());
        mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, GetMessageExtraInfo());
    case 0x12: // 右键单击
        mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, GetMessageExtraInfo());
        mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, GetMessageExtraInfo());
        break;
    case 0x42: // 右键按下
        mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, GetMessageExtraInfo());
        break;
    case 0x82: // 右键松开
        mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, GetMessageExtraInfo());
        break;
    case 0x24: // 中键双击
        mouse_event(MOUSEEVENTF_MIDDLEDOWN, 0, 0, 0, GetMessageExtraInfo());
        mouse_event(MOUSEEVENTF_MIDDLEUP, 0, 0, 0, GetMessageExtraInfo());
    case 0x14: // 中键单击
        mouse_event(MOUSEEVENTF_MIDDLEDOWN, 0, 0, 0, GetMessageExtraInfo());
        mouse_event(MOUSEEVENTF_MIDDLEUP, 0, 0, 0, GetMessageExtraInfo());
        break;
    case 0x44: // 中键按下
        mouse_event(MOUSEEVENTF_MIDDLEDOWN, 0, 0, 0, GetMessageExtraInfo());
        break;
    case 0x84: // 中键松开
        mouse_event(MOUSEEVENTF_MIDDLEUP, 0, 0, 0, GetMessageExtraInfo());
        break;
    case 0x08: // 移动
        mouse_event(MOUSEEVENTF_MOVE, mouse.ptXY.x, mouse.ptXY.y, 0, GetMessageExtraInfo());
        break;
    default:
        break;
    }
    CPacket pack(5, NULL, 0);
    CServerSocket::getInstance().SendData(pack); // 发送结束消息给客户端
    return 0;
}

#include<atlimage.h>
int SendScreen() {
    CImage screen; // 定义CImage对象,用于存储屏幕截图
    HDC hScreen = ::GetDC(NULL); // 获取整个屏幕的设备上下文（DC），NULL表示截取整个屏幕
    int nBitPerPixel = GetDeviceCaps(hScreen, BITSPIXEL); // 获取屏幕设备的属性：每个像素的位数（如24/32位）
    int nWidth = GetDeviceCaps(hScreen, HORZRES); // 获取屏幕的水平分辨率（宽度，像素）
    int nHeight = GetDeviceCaps(hScreen, VERTRES); // 获取屏幕的水平分辨率（高度，像素）
    screen.Create(nWidth, nHeight, nBitPerPixel); // 创建与屏幕分辨率、像素位深匹配的CImage对象，为截图分配内存
    // 参数说明：
    // screen.GetDC()：目标DC（CImage的DC）
    // 0, 0：目标DC的起始坐标
    // 1920, 1020：拷贝的宽度/高度
    // hScreen：源DC（屏幕DC）
    // 0, 0：源DC的起始坐标
    // SRCCOPY：拷贝模式（直接复制像素，无透明/混合）
    BitBlt(screen.GetDC(), 0, 0, 1920, 1020, hScreen, 0, 0, SRCCOPY); // 将屏幕DC的图像数据拷贝到CImage的DC中（核心截图操作）
    ReleaseDC(NULL, hScreen); // 释放屏幕DC（系统资源必须释放）

    // 分配可移动的全局内存块（GMEM_MOVEABLE：内存可被系统移动）
    // 第二个参数0：先分配空内存，后续由Save自动扩容
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, 0);
    if (hMem == NULL) return -1;
    IStream* pStream = nullptr; // 定义IStream指针，用于将CImage保存为内存流
    // TRUE：释放pStream时自动释放hMem
    HRESULT ret = CreateStreamOnHGlobal(hMem, TRUE, &pStream); // 创建基于全局内存的IStream对象;
    if (ret == S_OK) {
        screen.Save(pStream, Gdiplus::ImageFormatPNG); // // 注意：Save后流指针会移动到数据末尾，需重置指针才能读取完整数据
        LARGE_INTEGER bg{0};
        // 参数说明：bg=0（偏移量），STREAM_SEEK_SET（从流开头偏移），NULL（不返回新位置）
        pStream->Seek(bg, STREAM_SEEK_SET, NULL); // 流指针调整到最开始，准备完整数据
        PBYTE pData = (PBYTE)GlobalLock(hMem); // 锁定全局内存块，获取数据起始地址（可读写）
        SIZE_T size = GlobalSize(hMem);
        CPacket pack(6, pData, size);
        CServerSocket::getInstance().SendData(pack);
        GlobalUnlock(hMem);
    }
    //screen.Save(_T("test1.jpg"), Gdiplus::ImageFormatJPEG);
    /*for (int i = 0; i < 10; i++) {
        DWORD tick = GetTickCount64();
        screen.Save(_T("test1.png"), Gdiplus::ImageFormatPNG);
        TRACE("png:%d\r\n", GetTickCount64() - tick);
        tick = GetTickCount64();
        screen.Save(_T("test1.jpg"), Gdiplus::ImageFormatJPEG);
        TRACE("jpg:%d\r\n", GetTickCount64() - tick);
    }*/
    screen.ReleaseDC(); 
    GlobalFree(hMem);
    pStream->Release();
    return 0;
}

#include"LockInfoDialog.h"

CLockInfoDialog dlg;
DWORD thread_id;
void thread_lock(void* arg)
{
    thread_id = GetCurrentThreadId(); // 获取线程id赋给全局变量
    dlg.Create(IDD_DIALOG_INFO, NULL);
    dlg.ShowWindow(SW_SHOW);
    ShowCursor(FALSE); // 不展示鼠标
    // 设置对话框为置顶窗口
    // wndTopMost：将窗口设为“最顶层窗口”;
    // SWP_NOSIZE | SWP_NOMOVE：标志位，指定“不修改大小”“不修改位置”
    dlg.SetWindowPos(&dlg.wndTopMost, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);

    CRect rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = GetSystemMetrics(SM_CXFULLSCREEN); // 获取屏幕的宽度
    rect.bottom = GetSystemMetrics(SM_CYFULLSCREEN);
    TRACE("right = %d bottom:%d\r\n", rect.right, rect.bottom);
    rect.bottom = (long)(rect.bottom * 1.025);

    dlg.MoveWindow(rect); // 移动dlg到rect大小
    //dlg.GetWindowRect(&rect); // 赋予rect当前dialog大小
    ClipCursor(rect); // 裁剪鼠标范围为rect大小
    ::ShowWindow(::FindWindow(_T("Shell_TrayWnd"), NULL), SW_HIDE); // 隐藏主机状态栏
    MSG msg;
    // NULL：获取当前线程所有窗口的消息
    // 0, 0：获取所有类型的消息（无消息范围限制）
    while (GetMessage(&msg, NULL, 0, 0)) { // 从当前线程的消息队列中获取消息，阻塞式
        TranslateMessage(&msg); // 翻译消息
        DispatchMessage(&msg); // 分发消息到对应的窗口过程函数
        if (msg.message == WM_KEYDOWN) { // 键盘按下
            // 调试输出：打印消息类型、按键标识、附加参数
            TRACE("msg:%08x wparam:%08x lparam:%08x\r\n", msg.message, msg.wParam, msg.lParam);
            if (msg.wParam == 0x1b) // 0x1b:esc
                break;
        }
    }
    ShowCursor(TRUE);
    ClipCursor(NULL); //解除鼠标锁定
    ::ShowWindow(::FindWindow(_T("Shell_TrayWnd"), NULL), SW_SHOW); // 展示状态栏
    dlg.DestroyWindow();
    _endthread(); // 结束线程
}

int LockMachine() 
{
    if ((dlg.m_hWnd == NULL) || (dlg.m_hWnd == INVALID_HANDLE_VALUE)) {
        _beginthread(thread_lock, 0, NULL);
    }
    CPacket pack(7, NULL, 0);
    CServerSocket::getInstance().SendData(pack);
    return 0;
}

int UnlockMachine()
{
    // 线程间传递信息，GetMessage只能获取本线程信息
    PostThreadMessage(thread_id, WM_KEYDOWN, 0x0000001b, 0x00010001); 
    CPacket pack(8, NULL, 0);
    CServerSocket::getInstance().SendData(pack);
    return 0;
}

int DeleteLocalFile()
{
    std::string filePath;
    CServerSocket::getInstance().GetFilePath(filePath);
    DeleteFile((LPCSTR)filePath.c_str());
    CPacket pack(9, NULL, 0);
    CServerSocket::getInstance().SendData(pack);
    return 0;
}

int TestConn()
{
    CPacket pack(2001, NULL, 0);
    CServerSocket::getInstance().SendData(pack);
    TRACE("服务端接收成功\r\n");
    return 0;
}

int ExcuteCmd(int cmd)
{
    int ret = 0;
    switch (cmd) {
    case 1:// 文件需求 -》磁盘
        ret = GetDriveInfo();
        break;
    case 2: // 获取文件信息
        ret = GetFileInfo();
        break;
    case 3: // 执行文件
        ret = RunFile();
        break;
    case 4: // 下载文件
        ret = DownloadFile();
        break;
    case 5: // 鼠标操作
        ret = MouseEvent();
        break;
    case 6: // 发送屏幕内容
        ret = SendScreen();
        break;
    case 7: // 锁机
        ret = LockMachine();
        break;
    case 8: // 解锁
        ret = UnlockMachine();
        break;
    case 9: // 删除
        ret = DeleteLocalFile();
    case 2001: // 解锁
        ret = TestConn();
        break;
    default:
        break;
    }
    return ret;
}

int main()
{
    int nRetCode = 0;
    CServerSocket::getInstance();

    HMODULE hModule = ::GetModuleHandle(nullptr);

    if (hModule != nullptr)
    {
        // 初始化 MFC 并在失败时显示错误
        if (!AfxWinInit(hModule, nullptr, ::GetCommandLine(), 0))
        {
            // TODO: 在此处为应用程序的行为编写代码。
            wprintf(L"错误: MFC 初始化失败\n");
            nRetCode = 1;
        }
        else
        {
            CServerSocket& server = CServerSocket::getInstance();
            int count = 0;
            
            if (server.InitScoket() == false) {
                MessageBox(NULL, _T("网络初始化失败，请检查网络状态！"), _T("错误"), MB_OK | MB_ICONERROR);
                exit(0);
            }
            while (true) {
                while (server.AcceptClient() == false) {
                    if (count == 3) {
                        MessageBox(NULL, _T("多次接入用户失败，结束程序！"), _T("错误"), MB_OK | MB_ICONERROR);
                        exit(0);
                    }
                    MessageBox(NULL, _T("接入用户失败,自动尝试！"), _T("错误"), MB_OK | MB_ICONERROR);
                    count++;
                }
                int cmd = server.DealCommand(); // 获取命令
                TRACE("DealCommand:cmd = %d\r\n", cmd);
                if (cmd > 0) {
                    int res = ExcuteCmd(cmd);
                    if (res != 0)
                        TRACE("执行命令失败,cmd=%d errno=%d\r\n", server.GetCpacket().sCmd, res);
                }
                server.CloseClient(); // 关闭客户端套接字，实现短连接
            }
        }
    }
    else
    {
        // TODO: 更改错误代码以符合需要
        wprintf(L"错误: GetModuleHandle 失败\n");
        nRetCode = 1;
    }

    return nRetCode;
}
