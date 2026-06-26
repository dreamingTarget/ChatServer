#include "LogicSystem.h"
#include "const.h"
#include <string>
#include "CServer.h"
#include "StatusGrpcClient.h"
#include "MysqlManager.h"

using namespace std;

LogicSystem::LogicSystem() :m_stop(false) {
	registerCallBacks();
	m_worker_thread = std::thread(&LogicSystem::dealMsg, this);
}

LogicSystem::~LogicSystem() {
	m_stop = true;
	m_consume.notify_one();
	m_worker_thread.join();
}

void LogicSystem::postMsgToQue(shared_ptr < LogicNode> msg) {
	std::unique_lock<std::mutex> unique_lk(m_mutex);
	m_msg_que.push(msg);
	//由0变为1则发送通知信号
	if (m_msg_que.size() == 1) {
		unique_lk.unlock();
		m_consume.notify_one();
	}
}

void LogicSystem::dealMsg() {
	for (;;) {
		std::unique_lock<std::mutex> unique_lk(m_mutex);
		//判断队列为空则用条件变量阻塞等待，并释放锁
		while (m_msg_que.empty() && !m_stop) {
			m_consume.wait(unique_lk);
		}

		//判断是否为关闭状态，把所有逻辑执行完后则退出循环
		if (m_stop) {
			while (!m_msg_que.empty()) {
				auto msg_node = m_msg_que.front();
				cout << "recv_msg id  is " << msg_node->m_recvnode->m_msg_id << endl;
				auto call_back_iter = m_fun_callbacks.find(msg_node->m_recvnode->m_msg_id);
				if (call_back_iter == m_fun_callbacks.end()) {
					m_msg_que.pop();
					continue;
				}
				call_back_iter->second(msg_node->m_session, msg_node->m_recvnode->m_msg_id,
					std::string(msg_node->m_recvnode->m_data, msg_node->m_recvnode->m_cur_len));
				m_msg_que.pop();
			}
			break;
		}

		//如果没有停服，且说明队列中有数据
		auto msg_node = m_msg_que.front();
		cout << "recv_msg id  is " << msg_node->m_recvnode->m_msg_id << endl;
		auto call_back_iter = m_fun_callbacks.find(msg_node->m_recvnode->m_msg_id);
		if (call_back_iter == m_fun_callbacks.end()) {
			m_msg_que.pop();
			std::cout << "msg id [" << msg_node->m_recvnode->m_msg_id << "] handler not found" << std::endl;
			continue;
		}
		call_back_iter->second(msg_node->m_session, msg_node->m_recvnode->m_msg_id,
			std::string(msg_node->m_recvnode->m_data, msg_node->m_recvnode->m_cur_len));
		m_msg_que.pop();
	}
}

void LogicSystem::registerCallBacks() {
	m_fun_callbacks[MSG_CHAT_LOGIN] = std::bind(&LogicSystem::loginHandler, this,
		placeholders::_1, placeholders::_2, placeholders::_3);

}

void LogicSystem::loginHandler(shared_ptr<CSession> session, const short& msg_id, const string& msg_data) {
	Json::Reader reader;
	Json::Value root;
	reader.parse(msg_data, root);
	auto uid = root["uid"].asInt();
	auto token = root["token"].asString();
	std::cout << "user login uid is  " << uid << " user token  is "
		<< token << endl;

	//从状态服务器获取用户token是否正确
	auto rsp = StatusGrpcClient::getInstance()->login(uid, root["token"].asString());
	Json::Value rtvalue;
	Defer defer([this, &rtvalue, session]() {
		string return_str = rtvalue.toStyledString();
		session->send(return_str, MSG_CHAT_LOGIN_RSP);
		});

	rtvalue["error"] = rsp.error();
	if (rsp.error() != ErrorCodes::Success) {
		return;
	}
	
	//内存中查询用户信息
	auto find_iter = m_users.find(uid);
	std::shared_ptr<UserInfo> user_info = nullptr;
	if (find_iter == m_users.end()) {
		//查询数据库
		user_info = MysqlManager::getInstance()->getUser(uid);
		if (user_info == nullptr) {
			rtvalue["error"] = ErrorCodes::UidInvalid;
			return;
		}
		m_users[uid] = user_info;
	}
	else {
		user_info = find_iter->second;
	}
	rtvalue["uid"] = uid;
	rtvalue["token"] = rsp.token();
	rtvalue["name"] = user_info->name;
}

