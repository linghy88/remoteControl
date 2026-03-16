#include "pch.h"
#include "Command.h"

CCommand::CCommand() :thread_id(0)
{
	struct {
		int cmd;
		CMDFUNC func;
	}data[] = {
		{1,&CCommand::GetDriveInfo},// 文件需求 -》磁盘
		{2,&CCommand::GetFileInfo},// 获取文件信息
		{3,&CCommand::RunFile},// 执行文件
		{4,&CCommand::DownloadFile},// 下载文件
		{5,&CCommand::MouseEvent},// 鼠标操作
		{6,&CCommand::SendScreen},// 发送屏幕内容
		{7,&CCommand::LockMachine},// 锁机
		{8,&CCommand::UnlockMachine},// 解锁
		{9,&CCommand::DeleteLocalFile},// 删除
		{2001,&CCommand::TestConn}, // 测试
		{-1,nullptr}
	};
	for (int i = 0; data[i].cmd != -1; i++) {
		m_mapFunction[data[i].cmd] = data[i].func;
		//m_mapFunction.insert(std::pair<int, CMDFUNC>(data[i].cmd, data[i].func));
	}
}

int CCommand::ExcuteCmd(int cmd, std::list<CPacket>& lstPackets, CPacket& inPack)
{
	auto it = m_mapFunction.find(cmd);
	if (it == m_mapFunction.end()) {
		TRACE("命令错误！");
		return -1;
	}
	CMDFUNC func = it->second;
	return (this->*func)(lstPackets, inPack); // 使用this，为func指向的成员函数提供对象
}



