#include "MysqlManager.h"

MysqlManager::~MysqlManager()
{
}

int MysqlManager::reguser(const std::string& name, const std::string& email, const std::string& pwd)
{
	int ret = m_dao.regUser(name, email, pwd);
	return ret;
}

bool MysqlManager::checkEmail(const std::string& name, const std::string& email)
{
	return m_dao.checkEmail(name, email);
}

bool MysqlManager::updatePwd(const std::string& name, const std::string& pwd)
{
	return m_dao.updatePwd(name, pwd);
}

bool MysqlManager::checkPwd(const std::string& email, const std::string& pwd, UserInfo& userInfo)
{
	return m_dao.checkPwd(email, pwd, userInfo);
}

std::shared_ptr<UserInfo> MysqlManager::getUser(int uid)
{
	return m_dao.getUser(uid);
}

std::shared_ptr<UserInfo> MysqlManager::getUser(std::string name)
{
	return m_dao.getUser(name);
}

bool MysqlManager::authFriendApply(const int& from, const int& to)
{
	return m_dao.authFriendApply(from, to);
}

bool MysqlManager::addFriend(const int& from, const int& to, std::string back_name)
{
	return m_dao.addFriend(from, to, back_name);
}

bool MysqlManager::addFriendApply(const int& from, const int& to/*, const std::string& desc, const std::string& back_name*/) {
	return m_dao.addFriendApply(from, to);
}

bool MysqlManager::getApplyList(int touid, std::vector<std::shared_ptr<ApplyInfo>>& applyList, int begin, int limit)
{
	return m_dao.getApplyList(touid, applyList, begin, limit);
}

bool MysqlManager::getFriendList(int self_id, std::vector<std::shared_ptr<UserInfo> >& user_info) {
	return m_dao.getFriendList(self_id, user_info);
}


