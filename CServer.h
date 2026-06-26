#pragma once
#include <boost/asio.hpp>
#include "CSession.h"
#include <memory>
#include <map>
#include <mutex>
#include <string>

using namespace std;
using boost::asio::ip::tcp;

class CServer
{
public:
	CServer(boost::asio::io_context& ioc, unsigned short port);
	~CServer();
	void clearSession(string uuid);

private:
	void handleAccept(shared_ptr<CSession> session, const boost::system::error_code& e);
	void startAccept();

private:
	boost::asio::io_context& m_ioc;
	unsigned short m_port;
	tcp::acceptor m_acceptor;
	map<string, shared_ptr<CSession>> m_sessions;
	mutex m_mtx;

};

