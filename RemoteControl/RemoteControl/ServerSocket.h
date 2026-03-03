#pragma once

// 基本功能头文件，比如：winsock2.h
#include "pch.h" 
#include "framework.h"

// 封装套接字相关功能

#pragma pack(push)
#pragma pack(1)
class CPacket
{
public:
	CPacket():sHead(0),nLength(0),sCmd(0),sSum(0) {}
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
	CPacket(const BYTE* pData, size_t& nSize):sHead(0), nLength(0), sCmd(0),sSum(0){
		int pos = 0;
		// 包头获取
		for (; pos < nSize - 1; ++pos) {
			WORD val = (pData[pos] << 8) + pData[pos + 1]; // 大端序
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
		if (nLength + pos > nSize) {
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
		WORD sum = 0;
		for (WORD c : strData) { // 转换为unsigned char
			sum += c;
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
		strData.resize(nSize);
		memcpy((void*)strData.c_str(), pData, nSize);
		sSum = 0;
		for (int i = 0; i < nSize; ++i) {
			sSum += pData[i];
		}
	}

	size_t size() {
		return nLength + 6;
	}

	const char* GetData() {
		dataPack.resize(nLength + 6);
		BYTE* pData = (BYTE*)dataPack.c_str(); // 转换为unsigned char填充数据
		*(WORD*)pData = sHead; pData += 2;
		*(DWORD*)pData = nLength; pData += 4;
		*(WORD*)pData = sCmd; pData += 2;
		memcpy(pData, strData.c_str(), strData.length()); pData += strData.length();
		*(WORD*)pData = sSum;
		return dataPack.c_str();
	}

	void dump() {
		std::string strOut;
		BYTE* pData = (BYTE*)GetData();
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
	std::string dataPack; // 完整数据包 
};
//std::ostream& operator<<(std::ostream& os,CPacket& pack) {
//	//std::string strOut;
//	//BYTE* pData = (BYTE*)pack.GetData();
//	//OutputDebugStringA(pack.GetData());
//	//size_t nSize = pack.size();
//	//for (int i = 0; i < nSize; ++i) {
//	//	char buf[8]{};
//	//	if (i > 0 && (i % 15) == 0) strOut += "\n";
//	//	snprintf(buf, sizeof(buf), "%02X ", pData[i] & 0xFF);
//	//	strOut += buf;
//	//}
//	///*strOut += "\n";*/
//	os << pack.GetData();
//	return os;
//}

#pragma pack(pop)



class CServerSocket
{
public:
	// 单例模式
	static CServerSocket& getInstance() {
		// 局部静态变量：static保证该对象仅初始化一次，全局唯一，程序退出时自动析构
		static CServerSocket m_instance; // c++11之后，静态变量是线程安全的
		return m_instance;
	}
	bool InitScoket() {
		sockaddr_in serv_adr;
		memset(&serv_adr, 0, sizeof(serv_adr));
		serv_adr.sin_family = AF_INET;
		serv_adr.sin_port = htons(8889);
		serv_adr.sin_addr.s_addr = INADDR_ANY;

		if (bind(m_serv, (sockaddr*)&serv_adr, sizeof(serv_adr)) == -1) {
			return false;
		}

		// 远控只需要一对一
		if (listen(m_serv, 1) == -1) {
			return false;
		}
		return true;
	}

	bool AcceptClient() {
		sockaddr_in clnt_adr;
		int addrlen = sizeof(clnt_adr);
		if (m_clnt = accept(m_serv, (sockaddr*)&clnt_adr, &addrlen)) {
			return false;
		}
		return true;
	}

#define BUF_SIZE 4096
	int DealCommand() {
		if (m_clnt == -1) return -1;
		char* buf = new char[BUF_SIZE];
		memset(buf, 0, sizeof(buf));
		size_t index = 0; // 记录缓冲区数据长度
		while (true) {
			size_t readlen = 0;
			if ((readlen = recv(m_clnt, buf + index, (int)(BUF_SIZE - index), 0)) <= 0) {
				delete[] buf;
				return -1;
			}
			index += readlen;
			readlen = index;
			m_pack = CPacket((BYTE*)buf, readlen); // readlen = 解包使用的长度
			// 解析成功
			if (readlen > 0) {
				// mommove相比于memcpy可以安全处理重叠区域
				// 将没有使用的空间移动到buf前端，即清除使用的空间
				if(index - readlen > 0)
					memmove(buf, buf + readlen, index - readlen);
				index -= readlen;
				return m_pack.sCmd;
			}
			// 超出缓冲区
			if (index >= BUF_SIZE) {
				delete[] buf;
				return -1;
			}
		}
		
	}

	bool SendData(const char* pData, int nsize) {
		if (m_clnt == -1) return false;
		return send(m_clnt, pData, nsize, 0) > 0 ? true : false;
	}

	bool SendData(const CPacket& pack) {
		if (m_clnt == -1) return false;
		return send(m_clnt, (const char*)&pack, pack.nLength + 6, 0) > 0 ? true : false;
	}

private:
	SOCKET m_serv, m_clnt;
	CPacket m_pack;
	CServerSocket& operator=(const CServerSocket& ss) = delete; // 赋值构造
	CServerSocket(const CServerSocket& ss) = delete; // 拷贝构造

	CServerSocket() {
		m_clnt = INVALID_SOCKET; // -1
		if (!InitScokEnv()) {
			MessageBox(NULL, _T("无法初始化套接字环境"), _T("初始化错误"), MB_OK | MB_ICONERROR);
			exit(0);
		}
		m_serv = socket(PF_INET, SOCK_STREAM, 0);
	}

	~CServerSocket() {
		closesocket(m_serv);
		WSACleanup(); // 关闭资源
	}

	BOOL InitScokEnv() {
		WSADATA data; // 准备存储信息的结构体
		if (WSAStartup(MAKEWORD(1, 1), &data) != 0) // 初始化WinSock所有信息
			return FALSE;
		return TRUE;
	}
};

//extern CServerSocket server; // 声明外部变量（在其它文件定义的）:实现全局

