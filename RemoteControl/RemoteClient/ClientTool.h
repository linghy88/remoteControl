#pragma once
#include<Windows.h>
#include<string>
#include<atlimage.h>

class CClientTool
{
public:
	static int Bytes2Image(CImage& image, const std::string& strData) {
		IStream* pStream = NULL; // 流
		HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, 0); // 内存块
		if (hMem == NULL) {
			Sleep(1); // 同下
			pStream->Release();
			return -1;;
		}
		// 创建基于内存块的流对象
		HRESULT hRet = CreateStreamOnHGlobal(hMem, TRUE, &pStream);
		if (hRet == S_OK) {
			ULONG length = 0;
			// 写到流里面
			pStream->Write(strData.data(),(ULONG)strData.length(), &length);
			LARGE_INTEGER bg = { 0 };
			pStream->Seek(bg, STREAM_SEEK_SET, NULL); //指针设为开头
			image.Load(pStream); // 加载到缓存(image变量)
		}
		else {
			pStream->Release();
			return -1;
		}
		pStream->Release();
		return hRet;
	}
	
};

