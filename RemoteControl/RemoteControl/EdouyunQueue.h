#pragma once	
#include <list>
#include <mutex>
#include<atomic>

template<typename T>
class DataQueue {
public:
	DataQueue() {
		m_valid = true;
	}
	~DataQueue() {
		m_valid = false;
	}
	bool PushBack(const T& data) {
		if (!m_valid) return false;

		std::lock_guard<std::mutex> lock(m_mtx);
		m_lstData.push_back(data);
		return true;
	}
	bool PopFront(T& data) {
		if (!m_valid) return false;

		std::lock_guard<std::mutex> lock(m_mtx);
		if (m_lstData.empty()) {
			return false;
		}
		data = m_lstData.front();
		m_lstData.pop_front();
		return true;
	}
	// 获取大小
	size_t Size() {
		if (!m_valid) return 0;

		std::lock_guard<std::mutex> lock(m_mtx);
		return m_lstData.size();
	}
	// 清空队列
	bool Clear() {
		if (!m_valid) return false;

		std::lock_guard<std::mutex> lock(m_mtx);
		m_lstData.clear();
		return true;
	}
private:
	std::list<T> m_lstData;
	std::mutex m_mtx;
	std::atomic<bool> m_valid; // 析构状态:是否有效
};