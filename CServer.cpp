#include "CServer.h"
#include <iostream>
#include "AsioIOServicePool.h"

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

void CServer::clearSession(string uuid)
{
	lock_guard<mutex> locker(m_mtx);
	m_sessions.erase(uuid);
}

void CServer::handleAccept(shared_ptr<CSession> session, const boost::system::error_code& e)
{
	if (!e) {
		session->start();
		lock_guard<mutex> locker(m_mtx);
		m_sessions.insert(make_pair(session->getUuid(), session));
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

