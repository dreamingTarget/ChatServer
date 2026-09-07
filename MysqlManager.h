#pragma once
#include "Const.h"
#include "MysqlDao.h"
#include "Singleton.h"
#include "Data.h"

class MysqlManager : public Singleton<MysqlManager>
{
	friend class Singleton<MysqlManager>;

public:
	~MysqlManager();
	
	int reguser(const std::string& name, const std::string& email, const std::string& pwd);

	bool checkEmail(const std::string& name, const std::string& email);
	bool updatePwd(const std::string& name, const std::string& pwd);
	bool checkPwd(const std::string& email, const std::string& pwd, UserInfo& userInfo);
	bool addFriendApply(const int& from, const int& to/*, const std::string& desc, const std::string& back_name*/);
	bool getApplyList(int touid, std::vector<std::shared_ptr<ApplyInfo>>& applyList, int begin, int limit = 10);

	std::shared_ptr<UserInfo> getUser(int uid);
	std::shared_ptr<UserInfo> getUser(std::string name);

	bool authFriendApply(const int& from, const int& to);
	bool addFriend(const int& from, const int& to, std::string back_name);
	bool getFriendList(int self_id, std::vector<std::shared_ptr<UserInfo> >& user_info);

private:
	MysqlManager() = default;

private:
	MysqlDao m_dao;

};

