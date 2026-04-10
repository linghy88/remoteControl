#pragma once
#include <atomic>
#include <mutex>
#include <Windows.h>
#include <vector>
#include "pch.h"
class ThreadBase {}; // 所有线程任务类的基类,仅作为统一标识（无成员），用于约束FUNCTYPE的函数所属类。

using FUNCTYPE = int (ThreadBase::*)(); // 定义了线程池可执行的任务函数规范,必须是ThreadBase子类的成员函数

// 封装一个待执行的任务，保存 “任务所属对象（ThreadBase*）” 和 “要执行的成员函数
class ThreadWorker {
public:
	ThreadWorker() :thiz(nullptr), func(nullptr) {}

	// 多继承进行转换的时候,会携带每个基类的信息
	// 即AcceptOverlapped转换为ThreadBase会携带另一个基类;OverLapped,导致地址发生偏移
	// 使用void可以避免发生地址偏移
	//ThreadWorker(ThreadBase* obj, FUNCTYPE f) :thiz(obj), func(f) {}
	ThreadWorker(void* obj, FUNCTYPE f) :thiz((ThreadBase*)obj), func(f) {}

	ThreadWorker(const ThreadWorker& obj) {
		thiz = obj.thiz;
		func = obj.func;
	}
	ThreadWorker& operator=(const ThreadWorker& obj) {
		if (this != &obj) {
			thiz = obj.thiz;
			func = obj.func;
		}
		return *this;
	}
	int operator()() {
		if (isValid()) {
			return (thiz->*func)();
		}
		return 0;
	}
	bool isValid() const {
		if (thiz != nullptr && func != nullptr) {
			return true;
		}
		return false;
	}
private:
	ThreadBase* thiz;
	FUNCTYPE func;
};

// 单个工作线程类
class LingThread
{
public:
	LingThread() {
		m_thread = NULL;
		m_valid = false;
	}
	~LingThread() {
		stop();
	}
	bool Start() {
		m_thread = (HANDLE)_beginthread(threadEntry, 0, this);
		if (!isValid()) {
			return false;
		}
		m_valid = true;
		return true;
	}
	bool isValid() {
		if (m_thread == NULL || m_thread == INVALID_HANDLE_VALUE) return false;
		// WAIT_TIMEOUT：等待超时，设置等待时间0，用来检测句柄是否存在
		return WaitForSingleObject(m_thread, 0) == WAIT_TIMEOUT;
	}
	bool stop() {
		if (m_valid == false) return true;
		m_valid = false;
		// WAIT_OBJECT_0:等待成功：线程结束、事件触发等
		bool ret = WaitForSingleObject(m_thread, INFINITE) == WAIT_OBJECT_0;
		UpdateWorker();
		return ret;
	}
	// 加载
	void UpdateWorker(const ThreadWorker& worker = ::ThreadWorker()) {
		// 旧worker存在：先取出、置空、销毁
		if (m_worker.load() != nullptr) {
			ThreadWorker* pWorker = m_worker.load();
			m_worker.store(nullptr);
			delete pWorker;
		}
		if (m_worker.load() == &worker) return;
		if (!worker.isValid()) {
			m_worker.store(nullptr);
			return;
		}
		m_worker.store(new ThreadWorker(worker));
	}
	// 是否空闲
	bool isIdel() {
		//if (m_worker.load() == nullptr) return true; // 空闲
		return m_worker.load() == nullptr;
	}
private:
	void threadWorker() {
		while (m_valid) {
			if (m_worker.load() == NULL) {
				Sleep(1);
				continue;
			}
			::ThreadWorker work = *m_worker.load();
			if (work.isValid()) {
				int ret = work(); // 执行线程函数
				if (ret != 0) {
					CString str;
					str.Format(_T("thread found warning code:%d\r\n"), ret);
					OutputDebugString(str);
				}					
			}
			else {
				Sleep(1);
			}
			// 无论成功还是失败，执行完一次任务就必须清空！
			// 只有清空了，下一次循环才会进入 Sleep(1) 等待新的 IOCP 通知
			ThreadWorker* pOld = m_worker.exchange(nullptr);
			if (pOld != nullptr) {
				delete pOld; // 释放 UpdateWorker 时 new 出来的内存，防止内存泄漏
			}
		}
	}
	static void threadEntry(void* arg) {
		LingThread* thiz = (LingThread*)arg;
		thiz->threadWorker();
		_endthread();
	}
private:
	HANDLE m_thread;
	bool m_valid;
	std::atomic<ThreadWorker*> m_worker;
};

// 管理一组 LingThread，提供 “任务分发” 能力，是上层业务（Server）和底层线程的中间层。
class ThreadPool {
public:
	ThreadPool(size_t size) {
		// 1. 显式创建对象并存入 vector
		for (size_t i = 0; i < size; i++) {
			m_pools.push_back(std::make_unique<LingThread>());
		}
	}
	~ThreadPool() {
		Stop();
		m_pools.clear();
	}
	bool Invoke() {
		bool ret = true;
		for (size_t i = 0; i < m_pools.size(); i++) {
			if (m_pools[i]->Start() == false) { // 初始化全部线程
				ret = false;
				break;
			}
		}
		if (ret == false) { // 只要有一个初始化失败，就全部停止
			Stop();
		}
		return ret;
	}
	void Stop() {
		for (size_t i = 0; i < m_pools.size(); i++) {
			m_pools[i]->stop();
		}
	}
	// 返回空闲的线程编号,从0开始;无空闲就返回-1
	int DispatchWorker(const ThreadWorker& worker) {
		int index = -1;
		m_lock.lock();
		for (size_t i = 0; i < m_pools.size(); i++) {
			if (m_pools[i]->isIdel()) {
				m_pools[i]->UpdateWorker(worker);
				index = (int)i;
				break;
			}
		}
		m_lock.unlock();
		return index;
	}
	bool CheckThreadValid(size_t index) {
		if (index < m_pools.size())
			return m_pools[index]->isValid();
		return false;
	}
private:
	std::mutex m_lock;
	//std::vector<LingThread> m_pools;
	std::vector<std::unique_ptr<LingThread>> m_pools;
};