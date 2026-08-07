#pragma once
#include "const.h"
#include "Singleton.h"
#include "ConfigManager.h"
#include <grpcpp/grpcpp.h> 
#include "message.grpc.pb.h"
#include "message.pb.h"
#include <queue>
#include "Data.h"
#include <json/json.h>
#include <json/value.h>
#include <json/reader.h>

using grpc::Channel;
using grpc::Status;
using grpc::ClientContext;

using message::AddFriendReq;
using message::AddFriendRsp;

using message::AuthFriendReq;
using message::AuthFriendRsp;

using message::GetChatServerRes;
using message::LoginRes;
using message::LoginReq;
using message::ChatService;

using message::TextChatData;
using message::TextChatMsgReq;
using message::TextChatMsgRsp;

class ChatConPool {
public:
	ChatConPool(size_t poolSize, std::string host, std::string port)
		: m_poolSize(poolSize), m_host(host), m_port(port), m_b_stop(false) {
		for (size_t i = 0; i < m_poolSize; ++i) {

			std::shared_ptr<Channel> channel = grpc::CreateChannel(host + ":" + port,
				grpc::InsecureChannelCredentials());

			m_connections.push(ChatService::NewStub(channel));
		}
	}

	~ChatConPool() {
		std::lock_guard<std::mutex> lock(m_mutex);
		close();
		while (!m_connections.empty()) {
			m_connections.pop();
		}
	}

	std::unique_ptr<ChatService::Stub> getConnection() {
		std::unique_lock<std::mutex> lock(m_mutex);
		m_cond.wait(lock, [this] {
			if (m_b_stop) {
				return true;
			}
			return !m_connections.empty();
			});
		//如果停止则直接返回空指针
		if (m_b_stop) {
			return  nullptr;
		}
		auto context = std::move(m_connections.front());
		m_connections.pop();
		return context;
	}

	void returnConnection(std::unique_ptr<ChatService::Stub> context) {
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_b_stop) {
			return;
		}
		m_connections.push(std::move(context));
		m_cond.notify_one();
	}

	void close() {
		m_b_stop = true;
		m_cond.notify_all();
	}

private:
	std::atomic<bool> m_b_stop;
	size_t m_poolSize;
	std::string m_host;
	std::string m_port;
	std::queue<std::unique_ptr<ChatService::Stub>> m_connections;
	std::mutex m_mutex;
	std::condition_variable m_cond;
};

class ChatGrpcClient :public Singleton<ChatGrpcClient>
{
	friend class Singleton<ChatGrpcClient>;
public:
	~ChatGrpcClient() {

	}

	AddFriendRsp NotifyAddFriend(std::string server_ip, const AddFriendReq& req);
	AuthFriendRsp NotifyAuthFriend(std::string server_ip, const AuthFriendReq& req);
	bool getBaseInfo(std::string base_key, int uid, std::shared_ptr<UserInfo>& userinfo);
	TextChatMsgRsp NotifyTextChatMsg(std::string server_ip, const TextChatMsgReq& req, const Json::Value& rtvalue);

private:
	ChatGrpcClient();
	std::unordered_map<std::string, std::unique_ptr<ChatConPool>> m_pools;	
};



