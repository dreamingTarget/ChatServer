#include "ChatGrpcClient.h"
#include "RedisManager.h"
#include "ConfigManager.h"
#include "UserMgr.h"
#include "CSession.h"

ChatGrpcClient::ChatGrpcClient()
{
	auto& cfg = ConfigManager::getInstance();
	auto server_list = cfg["PeerServer"]["servers"];

	std::vector<std::string> words;

	std::stringstream ss(server_list);
	std::string word;

	while (std::getline(ss, word, ',')) {
		words.push_back(word);
	}

	for (auto& word : words) {
		if (cfg[word]["name"].empty()) {
			continue;
		}
		m_pools[cfg[word]["name"]] = std::make_unique<ChatConPool>(5, cfg[word]["host"], cfg[word]["port"]);
	}

}

AddFriendRsp ChatGrpcClient::NotifyAddFriend(std::string server_ip, const AddFriendReq& req)
{
	AddFriendRsp rsp;
	//Defer defer([&rsp, &req]() {
	//	rsp.set_error(ErrorCodes::Success);
	//	rsp.set_applyuid(req.applyuid());
	//	rsp.set_touid(req.touid());
	//	});

	//auto find_iter = m_pools.find(server_ip);
	//if (find_iter == m_pools.end()) {
	//	return rsp;
	//}
	//
	//auto &cfg = ConfigManager::getInstance();
	//auto self_name = cfg["SelfServer"]["Name"];
	////直接通知对方有申请消息
	//if (server_ip == self_name) {
	//	auto session = UserMgr::getInstance()->getSession(req.touid());
	//	if (session) {
	//		//在内存中则直接发送通知对方
	//		Json::Value  rtvalue;
	//		rtvalue["error"] = ErrorCodes::Success;
	//		rtvalue["applyuid"] = req.applyuid();
	//		rtvalue["name"] = req.name();
	//		rtvalue["desc"] = req.desc();
	//		std::string return_str = rtvalue.toStyledString();
	//		session->send(return_str, ID_NOTIFY_ADD_FRIEND_REQ);
	//	}

	//	return rsp;
	//}

	//auto &pool = find_iter->second;
	//ClientContext context;
	//auto stub = pool->getConnection();
	//Status status = stub->NotifyAddFriend(&context, req, &rsp);
	//Defer defercon([&stub, this, &pool]() {
	//	pool->returnConnection(std::move(stub));
	//	});

	//if (!status.ok()) {
	//	rsp.set_error(ErrorCodes::RPCFailed);
	//	return rsp;
	//}

	return rsp;
}


AuthFriendRsp ChatGrpcClient::NotifyAuthFriend(std::string server_ip, const AuthFriendReq& req) {
	AuthFriendRsp rsp;
	//Defer defer([&rsp, &req]() {
	//	rsp.set_error(ErrorCodes::Success);
	//	rsp.set_fromuid(req.fromuid());
	//	rsp.set_touid(req.touid());
	//	});

	//auto find_iter = m_pools.find(server_ip);
	//if (find_iter == m_pools.end()) {
	//	return rsp;
	//}

	//auto& cfg = ConfigManager::getInstance();
	//auto self_name = cfg["SelfServer"]["Name"];
	////直接通知对方有申请消息
	//if (server_ip == self_name) {
	//	auto session = UserMgr::getInstance()->getSession(req.touid());
	//	if (session) {
	//		//在内存中则直接发送通知对方
	//		Json::Value  rtvalue;
	//		rtvalue["error"] = ErrorCodes::Success;
	//		rtvalue["fromuid"] = req.fromuid();
	//		rtvalue["touid"] = req.touid();
	//		std::string return_str = rtvalue.toStyledString();
	//		session->send(return_str, ID_NOTIFY_ADD_FRIEND_REQ);
	//	}

	//	return rsp;
	//}

	//auto& pool = find_iter->second;
	//ClientContext context;
	//auto stub = pool->getConnection();
	//Status status = stub->NofifyAuthFriend(&context, req, &rsp);
	//Defer defercon([&stub, this, &pool]() {
	//	pool->returnConnection(std::move(stub));
	//	});

	//if (!status.ok()) {
	//	rsp.set_error(ErrorCodes::RPCFailed);
	//	return rsp;
	//}

	return rsp;
}

TextChatMsgRsp ChatGrpcClient::NotifyTextChatMsg(std::string server_ip, const TextChatMsgReq& req, const Json::Value& rtvalue)
{
	return TextChatMsgRsp();
}
