#pragma once
#include <string>
#include "const.h"
#include <iostream>
#include <boost/asio.hpp>

using namespace std;
using boost::asio::ip::tcp;

class LogicSystem;

class MsgNode
{
public:
	MsgNode(short max_len) :m_total_len(max_len), m_cur_len(0) {
		m_data = new char[m_total_len + 1]();
		m_data[m_total_len] = '\0';
	}

	~MsgNode() {
		std::cout << "destruct MsgNode" << endl;
		delete[] m_data;
	}

	void Clear() {
		::memset(m_data, 0, m_total_len);
		m_cur_len = 0;
	}

	short m_cur_len;
	short m_total_len;
	char* m_data;
};

class RecvNode :public MsgNode {
	friend class LogicSystem;

public:
	RecvNode(short max_len, short msg_id);

private:
	short m_msg_id;
};

class SendNode :public MsgNode {
	friend class LogicSystem;

public:
	SendNode(const char* msg, short max_len, short msg_id);

private:
	short m_msg_id;
};
