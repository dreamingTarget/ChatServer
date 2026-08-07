#pragma once
#include <boost/asio.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast.hpp>
#include <queue>
#include <mutex>
#include <memory>
#include "const.h"
#include "MsgNode.h"

using namespace std;

namespace beast = boost::beast;         // from <boost/beast.hpp>
namespace http = beast::http;           // from <boost/beast/http.hpp>
namespace net = boost::asio;            // from <boost/asio.hpp>
using tcp = boost::asio::ip::tcp;       // from <boost/asio/ip/tcp.hpp>

class CServer;
class LogicSystem;

class CSession : public std::enable_shared_from_this<CSession>
{
public:
	CSession(boost::asio::io_context& io_context, CServer* server);
	~CSession();
	tcp::socket& getSocket();
	std::string& getSessionId();
	void setUserId(int uid);
	int getUserId();
	void start();
	void send(char* msg, short max_length, short msgid);
	void send(std::string msg, short msgid);
	void close();
	std::shared_ptr<CSession> SharedSelf();
	void asyncReadBody(int length);
	void asyncReadHead(int total_len);

private:
	void asyncReadFull(std::size_t maxLength, std::function<void(const boost::system::error_code&, std::size_t)> handler);
	void asyncReadLen(std::size_t  read_len, std::size_t total_len,
		std::function<void(const boost::system::error_code&, std::size_t)> handler);
	void handleWrite(const boost::system::error_code& error, std::shared_ptr<CSession> shared_self);

private:
	tcp::socket m_socket;
	std::string m_session_id;
	int m_user_id;
	char m_data[MAX_LENGTH];
	CServer* m_server;
	bool m_close;
	std::queue<shared_ptr<SendNode> > m_send_que;
	std::mutex m_send_lock;
	//收到的消息结构
	std::shared_ptr<RecvNode> m_recv_msg_node;
	bool m_head_parse;
	//收到的头部结构
	std::shared_ptr<MsgNode> m_recv_head_node;

};

class LogicNode {
	friend class LogicSystem;
public:
	LogicNode(shared_ptr<CSession>, shared_ptr<RecvNode>);
private:
	shared_ptr<CSession> m_session;
	shared_ptr<RecvNode> m_recvnode;
};