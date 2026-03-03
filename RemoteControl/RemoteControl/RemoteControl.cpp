// RemoteControl.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include "pch.h"
#include "framework.h"
#include "RemoteControl.h"
#include "ServerSocket.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// 唯一的应用程序对象
// 测试
CWinApp theApp;   

using namespace std;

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
        
            while (server.AcceptClient() == false) {
                if (count == 3) {
                    MessageBox(NULL, _T("多次接入用户失败，结束程序！"), _T("错误"), MB_OK | MB_ICONERROR);
                    exit(0);
                }
                MessageBox(NULL, _T("接入用户失败,自动尝试！"), _T("错误"), MB_OK | MB_ICONERROR);
                count++;
            }  
            int ret = server.DealCommand(); // 获取命令
            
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
