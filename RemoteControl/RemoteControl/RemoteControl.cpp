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
            if(result.size()>0)
                result += ',';
            result += 'A' + i - 1;
            
        }
    }
    CPacket pack(1, (BYTE*)result.c_str(), result.length());
    //Dump((BYTE*)pack.GetData(), pack.size());
    pack.dump();
    CServerSocket::getInstance().SendData(pack);
    return 0;
}

// 存储文件信息
typedef struct fileinfo {
    fileinfo() { // 构造
        IsDirectory = -1; // 无效
        IsInvalid = FALSE; // 合法
        HasNext = TRUE;
        memset(fileName, 0, sizeof(fileName));
    }
    BOOL IsDirectory; // 是否是目录
    BOOL IsInvalid; // 是否是非法的 1:非法
    BOOL HasNext;
    char fileName[256];
}FileInfo,*pFileInfo;

#include<io.h>
// 获取文件信息
int GetFileInfo() {
    std::string strPath;
    if (CServerSocket::getInstance().GetFilePath(strPath) == false) {
        OutputDebugString(_T("命令错误：不是获取文件列表信息！"));
        return -1;
    }
    if (_chdir(strPath.c_str()) != 0) { // 改变目录失败：目录不存在
        FileInfo finfo;
        finfo.IsDirectory = TRUE;
        finfo.IsInvalid = TRUE;
        finfo.HasNext = FALSE; 
        memcpy(finfo.fileName, strPath.c_str(), sizeof(strPath));
        // 一个一个文件的发，提高用户交互
        CPacket pack(2, (BYTE*)&finfo, sizeof(finfo));
        CServerSocket::getInstance().SendData(pack);
        OutputDebugString(_T("无权限访问指定路径"));
        return -2;
    }
    _finddata_t fileData; // 接收第一个匹配文件的详细信息
    int hfind = 0; // 文件句柄
    if (hfind = _findfirst("*", &fileData) == -1) {
        OutputDebugString(_T("指定文件路径不存在"));
        return -3;
    }
    do {
        FileInfo finfo;
        finfo.IsDirectory = ((fileData.attrib & _A_SUBDIR) != 0); // 判断是否为文件
        // fileData.name为260字节，使用sizeof则为固定260，拷贝到finfo.fileName，导致栈溢出
        // strlen计算的是'\0'之前的实际字节数
        memcpy(finfo.fileName, fileData.name, strlen(fileData.name)); 
        CPacket pack(2, (BYTE*)&finfo, sizeof(finfo));
        CServerSocket::getInstance().SendData(pack);
    } while (_findnext(hfind, &fileData) == 0);
    // 最后一个文件
    FileInfo finfo;
    finfo.HasNext = FALSE;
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
    ShellExecuteA(NULL, NULL, strPath.c_str(), NULL, NULL, SW_SHOWNORMAL); 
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
            //CServerSocket& server = CServerSocket::getInstance();
            //int count = 0;
            //
            //if (server.InitScoket() == false) {
            //    MessageBox(NULL, _T("网络初始化失败，请检查网络状态！"), _T("错误"), MB_OK | MB_ICONERROR);
            //    exit(0);
            //}
            //while (server.AcceptClient() == false) {
            //    if (count == 3) {
            //        MessageBox(NULL, _T("多次接入用户失败，结束程序！"), _T("错误"), MB_OK | MB_ICONERROR);
            //        exit(0);
            //    }
            //    MessageBox(NULL, _T("接入用户失败,自动尝试！"), _T("错误"), MB_OK | MB_ICONERROR);
            //    count++;
            //}  
            //int ret = server.DealCommand(); // 获取命令

            int cmd = 1;
            switch (cmd) {
            case 1:// 文件需求 -》磁盘
                GetDriveInfo();
                break;
            case 2: // 获取文件信息
                GetFileInfo(); 
                break;
            case 3: // 执行文件
                RunFile();
                break;
            case 4: // 下载文件
                DownloadFile();
                break;
            case 5: // 鼠标操作
                MouseEvent();
                break;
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
