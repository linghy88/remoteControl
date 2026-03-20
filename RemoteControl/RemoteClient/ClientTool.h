#pragma once
#include<Windows.h>
#include<string>
#include<atlimage.h>

class CClientTool
{
public:
	static int Bytes2Image(CImage& image, const std::string& strData) {
		HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, strData.length()); // 内存块
		// 内存分配失败直接返回
		if (hMem == NULL) {
			TRACE("内存分配失败\r\n");
			return -1;
		}
		IStream* pStream = NULL; // 流
		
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
			// [修复点] 创建流失败时，流并没有接管内存，需要手动释放 hMem
			GlobalFree(hMem);
			return -1;
		}
		pStream->Release();
		return hRet;
	}
};

