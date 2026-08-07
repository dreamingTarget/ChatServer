#include "UserMgr.h"
#include "CSession.h"
#include "RedisManager.h"

UserMgr:: ~ UserMgr(){
	m_uid_to_session.clear();
}


std::shared_ptr<CSession> UserMgr::getSession(int uid)
{
	std::lock_guard<std::mutex> lock(m_session_mtx);
	auto iter = m_uid_to_session.find(uid);
	if (iter == m_uid_to_session.end()) {
		return nullptr;
	}

	return iter->second;
}

void UserMgr::setUserSession(int uid, std::shared_ptr<CSession> session)
{
	std::lock_guard<std::mutex> lock(m_session_mtx);
	m_uid_to_session[uid] = session;
}

void UserMgr::rmvUserSession(int uid/*, std::string session_id*/)
{ 
	//{
	//	std::lock_guard<std::mutex> lock(m_session_mtx);
	//	auto iter = m_uid_to_session.find(uid);
	//	if (iter == m_uid_to_session.end()) {
	//		return;
	//	}
	//
	//	auto session_id_ = iter->second->getSessionId();
	//	//不相等说明是其他地方登录了
	//	if (session_id_ != session_id) {
	//		return;
	//	}
	//	m_uid_to_session.erase(uid);
	//}

	auto uid_str = std::to_string(uid);
	{
		std::lock_guard<std::mutex> lock(m_session_mtx);
		m_uid_to_session.erase(uid);
	}
}

UserMgr::UserMgr()
{

}
