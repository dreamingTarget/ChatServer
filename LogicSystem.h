#pragma once
#include "Singleton.h"
#include <queue>
#include <thread>
#include "CSession.h"
#include <map>
#include <functional>
#include "const.h"
#include <json/json.h>
#include <json/value.h>
#include <json/reader.h>
#include <unordered_map>
#include "Data.h"

class CServer;

typedef  function<void(shared_ptr<CSession>, const short& msg_id, const string& msg_data)> FunCallBack;

class LogicSystem :public Singleton<LogicSystem>
{
	friend class Singleton<LogicSystem>;

public:
	~LogicSystem();
	void postMsgToQue(shared_ptr < LogicNode> msg);

private:
	LogicSystem();
	void dealMsg();
	void registerCallBacks();
	void loginHandler(shared_ptr<CSession> session, const short& msg_id, const string& msg_data);
	bool getBaseInfo(std::string base_key, int uid, std::shared_ptr<UserInfo>& userinfo);
	void searchInfo(std::shared_ptr<CSession> session, const short& msg_id, const string& msg_data);
	bool isPureDigit(const std::string& str);
	void getUserByUid(std::string uid_str, Json::Value& rtvalue);
	void getUserByName(std::string name, Json::Value& rtvalue);
	void addFriendApply(std::shared_ptr<CSession> session, const short& msg_id, const string& msg_data);
	bool getFriendApplyInfo(int to_uid, std::vector<std::shared_ptr<ApplyInfo>>& list);
	void authFriendApply(std::shared_ptr<CSession> session, const short& msg_id, const string& msg_data);
	bool getFriendList(int self_id, std::vector<std::shared_ptr<UserInfo>>& user_list);

private:
	std::thread m_worker_thread;
	std::queue<shared_ptr<LogicNode>> m_msg_que;
	std::mutex m_mutex;
	std::condition_variable m_consume;
	bool m_stop;
	std::map<short, FunCallBack> m_fun_callbacks;
	//std::unordered_map<int, std::shared_ptr<UserInfo>> m_users;
};