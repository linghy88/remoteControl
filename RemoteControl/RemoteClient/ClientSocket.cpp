#include "pch.h"
#include "ClientSocket.h"

std::string GetErrorInfo(int wsaErrorCode)
{
	std::string strInfo;
	LPVOID lpMsgBuf = NULL;
	FormatMessage(
		FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_ALLOCATE_BUFFER,
		NULL,
		wsaErrorCode,
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
		(LPTSTR)&lpMsgBuf, NULL, 0
	);
	strInfo = (char*)lpMsgBuf;
	LocalFree(lpMsgBuf); // 释放系统分配的
	return strInfo;
}