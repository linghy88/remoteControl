#pragma once
#include "pch.h"
#include "framework.h"
#include <string>
#include <vector>
#include <map>
#include <list>
#include <mutex>

#define WM_SEND_PACK (WM_USER+1) // 发包
#define WM_SEND_PACK_ACK (WM_USER+2) // 发送响应包

#pragma pack(push)
#pragma pack(1)
class CPacket
{
public:
	CPacket() :sHead(0), nLength(0), sCmd(0), sSum(0) {}
	// 拷贝构造
	CPacket(const CPacket& pack) {
		sHead = pack.sHead;
		nLength = pack.nLength;
		sCmd = pack.sCmd;
		strData = pack.strData;
		sSum = pack.sSum;
	}

	// 赋值构造
	CPacket& operator=(const CPacket& pack) {
		sHead = pack.sHead;
		nLength = pack.nLength;
		sCmd = pack.sCmd;
		strData = pack.strData;
		sSum = pack.sSum;
		return *this;
	}

	// 数据解析构造
	CPacket(const BYTE* pData, int& nSize) :sHead(0), nLength(0), sCmd(0), sSum(0) {
		int pos = 0;
		// 包头获取
		for (; pos < nSize - 1; ++pos) {
			WORD val = (pData[pos + 1] << 8) + pData[pos]; // 大端序
			if (val == 0xFEFF) {
				sHead = val;
				pos += 2; // 跳过包头的长度，指向下一个数据段
				break;
			}
		}
		// 数据包不完整 ：长度 + 命令 + 检验和（数据可能为空，不计算）
		if (pos + 4 + 2 + 2 > nSize) {
			nSize = 0;
			return;
		}
		// 长度获取(包含了命令、数据、校验的长度)
		nLength = *(DWORD*)(pData + pos);
		pos += 4; // 跳过长度字节

		// 包未完全收到，比如缓冲区太小
		if (nLength + pos > (unsigned int)nSize) {
			nSize = 0;
			return;
		}

		// 命令获取
		sCmd = *(WORD*)(pData + pos);
		pos += 2;

		// 数据拷贝
		if (nLength > 4) { // 是否存在数据
			strData.resize(nLength - 2 - 2);// 除去命令和校验和的长度
			memcpy((void*)strData.c_str(), (pData + pos), nLength - 4);
			pos += nLength - 4;
		}
		// 和校验
		sSum = *(WORD*)(pData + pos);
		pos += 2;
		WORD sum = 0;
		for (char c : strData) { // 转换为char
			sum += (c & 0xFF);
		}
		if (sum == sSum) {
			nSize = pos; // 已经用掉的长度
			return;
		}
		nSize = 0;
	}

	// 封装命令
	CPacket(WORD cmd, const BYTE* pData, size_t nSize) {
		sHead = 0xFEFF;
		nLength = (DWORD)(nSize + 4); // 加上命令、校验和
		sCmd = cmd;
		if (nSize > 0) {
			strData.resize(nSize);
			memcpy((void*)strData.data(), pData, nSize);
		}
		else {
			strData.clear();
		}
		sSum = 0;
		for (size_t i = 0; i < nSize; ++i) {
			sSum += (pData[i] & 0xFF);
		}
	}

	// 包总长度
	size_t size() {
		return nLength + 6;
	}

	std::string GetData() {
		std::string dataPack;
		dataPack.resize(nLength + 6);
		BYTE* pData = (BYTE*)dataPack.c_str(); // 转换为unsigned char填充数据
		*(WORD*)pData = sHead; pData += 2;
		*(DWORD*)pData = nLength; pData += 4;
		*(WORD*)pData = sCmd; pData += 2;
		memcpy(pData, strData.c_str(), strData.length()); pData += strData.length();
		*(WORD*)pData = sSum;
		return dataPack;
	}

	void dump() {
		std::string strOut;
		std::string temp = GetData(); // 延长生命周期
		BYTE* pData = (BYTE*)temp.data();
		for (int i = 0; i < size(); ++i) {
			char buf[8]{};
			if (i > 0 && (i % 15) == 0) strOut += "\n";
			snprintf(buf, sizeof(buf), "%02X ", pData[i] & 0xFF);
			strOut += buf;
		}
		strOut += "\n";
		OutputDebugStringA(strOut.c_str());
	}

	// 析构
	~CPacket() {}

public:
	WORD sHead; // 包头
	DWORD nLength; // 长度
	WORD sCmd; // 命令
	std::string strData; // 数据
	WORD sSum; // 校验和
};
#pragma pack(pop)

typedef struct MouseEvent {
	MouseEvent() { // 构造
		nAction = 0;
		nButton = -1; // 避免默认操作
		ptXY.x = 0;
		ptXY.y = 0;
	}
	WORD nAction; // 单击、双击、按下、松开
	WORD nButton; // 左键、右键、齿轮、移动
	POINT ptXY;
}MouseEv, * pMouseEv;

// 存储文件信息
typedef struct fileinfo {
	fileinfo() { // 构造
		IsDirectory = -1; // 无效
		IsValid = FALSE; // 非法
		HasNext = TRUE;
		memset(fileName, 0, sizeof(fileName));
	}
	BOOL IsDirectory; // 是否是目录
	BOOL IsValid; // 是否是合法的
	BOOL HasNext;
	char fileName[256];
}FileInfo, * pFileInfo;

enum {
	CSM_AUTOCLOSE = 1, // Client Socket Mode
};

// ACK包结构
struct PacketData {
	std::string strData; // 数据
	UINT nMode; // 关闭模式
	LPARAM lParam; // 传递额外参数
	PacketData(const char* pData, size_t nLen, UINT mode, LPARAM param) {
		strData.resize(nLen);
		memcpy((char*)strData.data(), pData, nLen);
		nMode = mode;
		lParam = param;
	}
	PacketData(const PacketData& data) {
		strData = data.strData;
		nMode = data.nMode;
		lParam = data.lParam;
	}
	PacketData& operator=(const PacketData& data) {
		if (&data != this) {
			strData = data.strData;
			nMode = data.nMode;
		}
		return *this;
	}
};

// 将wsa错误码转换为字符串信息
std::string GetErrorInfo(int wsaErrorCode);
static long conCount = 0;
class CClientSocket
{
public:
	// 单例模式
	static CClientSocket& getInstance() {
		// 局部静态变量：static保证该对象仅初始化一次，全局唯一，程序退出时自动析构
		static CClientSocket m_instance; // c++11之后，静态变量是线程安全的
		return m_instance;
	}
	
	bool InitScoket() {
		TRACE("请求连接次数：%d\r\n", ++conCount);
		if (m_clnt != INVALID_SOCKET) CloseSock();
		m_clnt = socket(PF_INET, SOCK_STREAM, 0);
		TRACE("新sock=%d\r\n", m_clnt);
		sockaddr_in serv_adr;
		memset(&serv_adr, 0, sizeof(serv_adr));
		serv_adr.sin_family = AF_INET;
		serv_adr.sin_port = htons(m_port);
		//serv_adr.sin_addr.s_addr = inet_addr("127.0.0.1");
		serv_adr.sin_addr.s_addr = htonl(m_ip);
		if (serv_adr.sin_addr.s_addr == INADDR_NONE) {
			AfxMessageBox("指定的IP不存在");
			return false;
		}
		if (connect(m_clnt, (sockaddr*)&serv_adr, sizeof(serv_adr)) != 0) {
			TRACE("连接失败，%d %s\r\n", WSAGetLastError(), GetErrorInfo(WSAGetLastError()).c_str());
			AfxMessageBox("连接失败");
			return false;
		}
		return true;
	}

#define BUF_SIZE (1024*1024*20)
	int DealCommand() {
		if (m_clnt == -1) return -1;
		char* buf = m_buffer.data();
		static size_t index = 0; // 记录缓冲区数据长度
		static int readlen = 0;
		while (true) {
			if (index > 0) {
				readlen = (int)index;
				m_pack = CPacket((BYTE*)buf, readlen);
				if (readlen > 0) {
					// mommove相比于memcpy可以安全处理重叠区域
					// 将没有使用的空间移动到buf前端，即清除使用的空间 
					if (index >= readlen)
						memmove(buf, buf + readlen, index - readlen);
					index -= readlen;
					return m_pack.sCmd;
				}
			}

			readlen = recv(m_clnt, buf + index, (int)(BUF_SIZE - index), 0);
			if ((readlen <= 0) && (int)index <= 0) { // 读完 && 数据处理完
				index = 0;
				return -1;
			}
			index += readlen;
			readlen = (int)index;
			m_pack = CPacket((BYTE*)buf, readlen); // readlen = 解包使用的长度
			//m_pack.dump();
			// 解析成功
			if (readlen > 0) {
				// mommove相比于memcpy可以安全处理重叠区域
				// 将没有使用的空间移动到buf前端，即清除使用的空间 
				if (index >= readlen)
					memmove(buf, buf + readlen, index - readlen);
				index -= readlen;
				return m_pack.sCmd;
			}
			// 数据未被处理
			if (index >= BUF_SIZE) {
				TRACE("缓冲区不够！");
				return -1;
			}
		}
	}

	//bool SendPack(CPacket& pack, std::list<CPacket>& lstPack, bool AutoClose = true);
	bool SendPack(HWND hWnd, CPacket& pack, bool AutoClose = true, LPARAM lParam = NULL);

	// 获取文件路径
	bool GetFilePath(std::string& filepath) {
		if ((m_pack.sCmd == 2) || (m_pack.sCmd == 3) || (m_pack.sCmd == 4)) {
			filepath = m_pack.strData;
			return true;
		}
		return false;
	}
	// 获取鼠标操作数据
	bool GetMouseData(MouseEv& mouse) {
		if (m_pack.sCmd == 5) {
			memcpy(&mouse, m_pack.strData.c_str(), sizeof(MouseEv)); // 拷贝到
			return true;
		}
		return false;
	}
	CPacket& GetCpacket()
	{
		return m_pack;
	}
	void CloseSock() {
		TRACE("关闭sock=%d\r\n", m_clnt);
		closesocket(m_clnt);
		m_clnt = INVALID_SOCKET;
	}

	void UpdataAddress(int ip, int port) {
		m_ip = ip;
		m_port = port;
	}

private:
	HANDLE threadInvoke;
	UINT m_threadId;
	// 函数指针
	using MSGFUNC = void(CClientSocket::*)(UINT Msg, WPARAM wParam, LPARAM lParam);
	std::map<UINT, MSGFUNC> m_mapFunc; // 消息映射函数
	HANDLE m_hThread; // 
	HANDLE m_threadDealInfo;
	std::mutex m_mtx;

	int m_port, m_ip;
	SOCKET m_clnt;
	CPacket m_pack;
	std::vector<char> m_buffer;
	CClientSocket& operator=(const CClientSocket& ss) = delete; // 赋值构造
	CClientSocket(const CClientSocket& ss) = delete; // 拷贝构造

	CClientSocket() :m_ip(INADDR_ANY), m_port(0), m_clnt(INVALID_SOCKET),
		m_threadDealInfo(INVALID_HANDLE_VALUE),
		m_hThread(INVALID_HANDLE_VALUE){
		if (!InitScokEnv()) {
			MessageBox(NULL, _T("无法初始化套接字环境"), _T("初始化错误"), MB_OK | MB_ICONERROR);
			exit(0);
		}
		threadInvoke = CreateEvent(NULL, TRUE, FALSE, NULL);
		m_hThread = (HANDLE)_beginthreadex(NULL, 0, threadEntry, this, 0, &m_threadId);
		if (threadInvoke && WaitForSingleObject(threadInvoke, 100)==WAIT_TIMEOUT) {
			TRACE("消息处理线程，创建失败！\r\n");
		}
		struct
		{
			UINT msg;
			MSGFUNC func;
		}Funcs[] = {
			{WM_SEND_PACK,&CClientSocket::DealPacket},
			{(UINT)-1,nullptr}
		};
		for (int i = 0; Funcs[i].msg != -1; i++) {
			m_mapFunc[Funcs[i].msg] = Funcs[i].func;
		}
	}

	~CClientSocket() {
		closesocket(m_clnt);
		m_buffer.clear();
		m_buffer.shrink_to_fit();
		WSACleanup(); // 关闭资源
	}

	bool SendData(const char* pData, int nsize) {
		if (m_clnt == -1) return false;
		return send(m_clnt, pData, nsize, 0) > 0 ? true : false;
	}

	bool SendData(CPacket& pack) {
		if (m_clnt == -1) return false;
		return send(m_clnt, pack.GetData().data(), pack.nLength + 6, 0) > 0 ? true : false;
	}

	void DealPacket(UINT Msg, WPARAM wParam, LPARAM lParam);

	static unsigned __stdcall threadEntry(void* arg);
	//void threadRecvData();
	void threadRecvData2();

	BOOL InitScokEnv() {
		WSADATA data; // 准备存储信息的结构体
		if (WSAStartup(MAKEWORD(1, 1), &data) != 0) // 初始化WinSock所有信息
			return FALSE;
		return TRUE;
	}
};