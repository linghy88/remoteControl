#pragma once
#include <list>
template <typename T>
class CEdouyunQueue
{
public:
	CEdouyunQueue();
	~CEdouyunQueue();
	bool PushBack(const T& data);
	bool PopFront(T& data);
	size_t Size();
	void Clear();
private:
	static void threadEntry(void* arg);
	void threadQueue();
private:
	std::list<T> m_lstData;
	HANDLE m_hCompeletionPort;
	HANDLE m_hTread;
	typedef struct IocpParam
	{
		int nOperator; // ²Ù×÷
		T strData; // Êý¾Ý
		HANDLE hEvent;
		IocpParam(int op, const char* pData) {
			nOperator = op;
			strData = pData;
			cbFunc = cb;
		}
		IocpParam() {
			nOperator = -1;
		}
	}PPARAM; // post parameter
	enum
	{
		EQPush,
		EQPop, 
		EQSize,
		EQClear
	};
};

