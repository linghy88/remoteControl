#pragma once
#include "pch.h" 
#include "framework.h"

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
			//WORD val = (pData[pos] << 8) + pData[pos + 1]; // 大端序
			WORD val = ((pData[pos + 1]) << 8) + pData[pos]; // 大端序
			TRACE("pos=%d: pData[pos]=0x%02X, pData[pos+1]=0x%02X, val=0x%04X\n", pos, pData[pos], pData[pos + 1], val);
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
		for (char c : strData) {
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
			memcpy((void*)strData.c_str(), pData, nSize);
		}
		else {
			strData.clear();
		}
		sSum = 0;
		for (int i = 0; i < nSize; ++i) {
			sSum += pData[i] & 0xFF;
		}
	}
	// 包长度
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
#pragma pack(pop)

// 封装套接字相关功能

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
