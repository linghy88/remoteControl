#pragma once
#include <list>
#include <conio.h>
#include <mutex>
#include "pch.h"
#include "framework.h"
#include <atomic>

template <typename T>
class CEdouyunQueue
{
private:
	enum
	{
		EQNone,
		EQPush,
		EQPop,
		EQSize,
		EQClear
	};
	typedef struct IocpParam
	{
		size_t nOperator; // 操作
		T strData; // 数据
		HANDLE hEvent;
		IocpParam(size_t op, const T& data, HANDLE hEve = NULL) {
			nOperator = op;
			strData = data;
			hEvent = hEve;
		}
		IocpParam() {
			nOperator = EQNone;
		}
	}PPARAM; // post parameter
public:
	CEdouyunQueue() {
		m_hCompeletionPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, NULL, 1);
		m_hTread = INVALID_HANDLE_VALUE;
		if (m_hCompeletionPort != NULL) {
			m_hTread = (HANDLE)_beginthread(
				&CEdouyunQueue<T>::threadEntry,
				0, this);
		}
	}
	~CEdouyunQueue() {
		if (m_lock == true)return;
		
		PostQueuedCompletionStatus(m_hCompeletionPort, NULL, NULL, 0); // 唤醒阻塞的IOCP线程
		WaitForSingleObject(m_hTread, INFINITE); // 等待线程结束
		if (m_hCompeletionPort != NULL) {
			HANDLE hTemp = m_hCompeletionPort;
			m_hCompeletionPort = NULL;
			CloseHandle(hTemp);
		}
	}
	bool PushBack(const T& data) {
		if (m_lock == true) { // 已经析构了
			return false;
		}
		IocpParam* pParam = new IocpParam(EQPush, data); // 构造参数
		bool ret = PostQueuedCompletionStatus(m_hCompeletionPort,
			sizeof(IocpParam), (ULONG_PTR)pParam, NULL);
		if (ret == false) delete pParam;
		return ret;
	}
	bool PopFront(T& data) {
		HANDLE hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
		IocpParam pParam(EQPop, data, hEvent); // 构造参数
		if (m_lock == true) { // 已经析构了
			return false;
		}
		bool ret = PostQueuedCompletionStatus(m_hCompeletionPort,
			sizeof(IocpParam), (ULONG_PTR)&pParam, NULL);
		if (ret == false) {
			CloseHandle(hEvent);
			return false;
		}
		ret = WaitForSingleObject(hEvent, INFINITE) == WAIT_OBJECT_0;
		if (ret) {
			data = pParam.strData; // 获取数据
		}
		return ret;
	}

	// 将需要的数据，通过发送请求到IOCP线程，等待IOCP线程返回队列大小
	size_t Size() {
		HANDLE hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
		IocpParam pParam(EQSize, T(), hEvent); // 构造参数
		if (m_lock == true) { // 已经析构了
			return -1;
		}
		bool ret = PostQueuedCompletionStatus(m_hCompeletionPort,
			sizeof(IocpParam), (ULONG_PTR)&pParam, NULL);
		if (ret == false) {
			CloseHandle(hEvent);
			return -1;
		}
		ret = WaitForSingleObject(hEvent, INFINITE) == WAIT_OBJECT_0;
		if (ret) {
			return pParam.nOperator; // 获取数据
		}
		return -1;
	}
	bool Clear() {
		if (m_lock == true) return false;
		// 构造参数:确保线程收到，使用new
		IocpParam* pParam = new IocpParam(EQClear, T());
		bool ret = PostQueuedCompletionStatus(m_hCompeletionPort,
			sizeof(IocpParam), (ULONG_PTR)pParam, NULL);
		if (ret == false) delete pParam;
		return ret;
	}
private:
	static void threadEntry(void* arg) {
		CEdouyunQueue* thiz = (CEdouyunQueue*)arg;
		thiz->threadQueue();
		_endthread();
	}
	void DealParam(PPARAM* pParam) {
		switch (pParam->nOperator)
		{
		case EQPush:
			m_lstData.push_back(pParam->strData);
			delete pParam;
			break;
		case EQPop:
			if (m_lstData.size() > 0) {
				pParam->strData = m_lstData.front();
				m_lstData.pop_front();
			}
			if (pParam->hEvent != NULL) {
				SetEvent(pParam->hEvent);
			}
			break;
		case EQSize:
			pParam->nOperator = m_lstData.size();
			if (pParam->hEvent != NULL) {
				SetEvent(pParam->hEvent);
			}
			break;
		case EQClear:
			m_lstData.clear();
			delete pParam;
			break;
		default:
			OutputDebugStringA("未知操作!\r\n");
			break;
		}
	}
	void threadQueue() {
		DWORD dwTransformed = 0;
		ULONG_PTR CompeletionKey = 0;
		OVERLAPPED* pOverLapped = NULL;
		// 无限等待线程事件通知,获取数据状态
		while (GetQueuedCompletionStatus(
			m_hCompeletionPort,
			&dwTransformed,
			&CompeletionKey,
			&pOverLapped, INFINITE))
		{
			if (dwTransformed == 0 || CompeletionKey == 0) {
				printf("thread is perpare to exit!");
				break;
			}
			PPARAM* pParam = (PPARAM*)CompeletionKey;
			DealParam(pParam);
		}
		// 防御性编程：最后再获取一次，防止数据残留
		while (GetQueuedCompletionStatus(
			m_hCompeletionPort,
			&dwTransformed,
			&CompeletionKey,
			&pOverLapped, 0))
		{
			if (dwTransformed == 0 || CompeletionKey == 0) {
				printf("thread is perpare to exit!");
				continue;
			}
			PPARAM* pParam = (PPARAM*)CompeletionKey;
			DealParam(pParam);
		}
		HANDLE hTemp = m_hCompeletionPort;
		m_hCompeletionPort = NULL;
		CloseHandle(hTemp);
	}
private:
	std::list<T> m_lstData;
	HANDLE m_hCompeletionPort;
	HANDLE m_hTread;
	std::atomic<bool> m_lock;
};

