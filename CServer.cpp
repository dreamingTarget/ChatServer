#include "CServer.h"
#include <iostream>
#include "AsioIOServicePool.h"
#include "UserMgr.h"

CServer::CServer(boost::asio::io_context& ioc, unsigned short port) : m_ioc(ioc), m_port(port), 
m_acceptor(ioc, tcp::endpoint(tcp::v4(), port))
{
	cout << "server start success, listen on port: " << port << endl;
	startAccept();
}

CServer::~CServer()
{
	cout << "server destruct listen on port: " << m_port << endl;

}

void CServer::clearSession(string session_id)
{
	if (m_sessions.find(session_id) != m_sessions.end()) {
		//移除用户和session的关联
		UserMgr::getInstance()->rmvUserSession(m_sessions[session_id]->getUserId());
	}

	{
		lock_guard<mutex> locker(m_mtx);
		m_sessions.erase(session_id);
	}
}

void CServer::handleAccept(shared_ptr<CSession> session, const boost::system::error_code& e)
{
	if (!e) {
		session->start();
		lock_guard<mutex> locker(m_mtx);
		m_sessions.insert(make_pair(session->getSessionId(), session));
	}
	else {
		cout << "session accept failed, error is " << e.what() << endl;
	}

	startAccept();
}

void CServer::startAccept()
{
	auto& ioc = AsioIOServicePool::getInstance()->getIOService();
	shared_ptr<CSession> session = make_shared<CSession>(ioc, this);
	m_acceptor.async_accept(session->getSocket(), bind(&CServer::handleAccept, this, session, placeholders::_1));
}

