#include "StatusGrpcClient.h"

GetChatServerRes StatusGrpcClient::getChatServer(int uid)
{
	ClientContext context;
	GetChatServerRes reply;
	GetChatServerReq request;
	request.set_uid(uid);
	auto stub = m_pool->getConnection();
	Status status = stub->getChatServer(&context, request, &reply);
	Defer defer([&stub, this]() {
		m_pool->returnConnection(std::move(stub));
		});
	if (status.ok()) {
		return reply;
	}
	else {
		reply.set_error(ErrorCodes::RPCFailed);
		return reply;
	}
}

LoginRes StatusGrpcClient::login(int uid, std::string token)
{
	ClientContext context;
	LoginRes reply;
	LoginReq request;
	request.set_uid(uid);
	request.set_token(token);

	auto stub = m_pool->getConnection();
	Status status = stub->login(&context, request, &reply);
	Defer defer([&stub, this]() {
		m_pool->returnConnection(std::move(stub));
		});
	if (status.ok()) {
		return reply;
	}
	else {
		reply.set_error(ErrorCodes::RPCFailed);
		return reply;
	}
}

StatusGrpcClient::StatusGrpcClient()
{
	auto& gCfgMgr = ConfigManager::getInstance();
	std::string host = gCfgMgr["StatusServer"]["host"];
	std::string port = gCfgMgr["StatusServer"]["port"];
	m_pool.reset(new StatusConPool(5, host, port));
}
