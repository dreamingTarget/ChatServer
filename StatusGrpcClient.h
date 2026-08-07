#pragma once
#include "Const.h"
#include "Singleton.h"
#include "ConfigManager.h"
#include <grpcpp/grpcpp.h> 
#include "message.grpc.pb.h"
#include "message.pb.h"
#include <atomic>
#include <queue>

using grpc::Channel;
using grpc::Status;
using grpc::ClientContext;

using message::GetChatServerReq;
using message::GetChatServerRes;
using message::LoginRes;
using message::LoginReq;
using message::StatusService;

class StatusConPool {
public:
	StatusConPool(size_t poolSize, std::string host, std::string port)
		: m_poolSize(poolSize), m_host(host), m_port(port), m_b_stop(false) {
		for (size_t i = 0; i < m_poolSize; ++i) {

			std::shared_ptr<Channel> channel = grpc::CreateChannel(host + ":" + port,
				grpc::InsecureChannelCredentials());

			m_connections.push(StatusService::NewStub(channel));
		}
	}

	~StatusConPool() {
		std::lock_guard<std::mutex> lock(m_mutex);
		Close();
		while (!m_connections.empty()) {
			m_connections.pop();
		}
	}

	std::unique_ptr<StatusService::Stub> getConnection() {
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

	void returnConnection(std::unique_ptr<StatusService::Stub> context) {
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_b_stop) {
			return;
		}
		m_connections.push(std::move(context));
		m_cond.notify_one();
	}

	void Close() {
		m_b_stop = true;
		m_cond.notify_all();
	}

private:
	std::atomic<bool> m_b_stop;
	size_t m_poolSize;
	std::string m_host;
	std::string m_port;
	std::queue<std::unique_ptr<StatusService::Stub>> m_connections;
	std::mutex m_mutex;
	std::condition_variable m_cond;
};

class StatusGrpcClient :public Singleton<StatusGrpcClient>
{
	friend class Singleton<StatusGrpcClient>;
public:
	~StatusGrpcClient() {

	}
	GetChatServerRes getChatServer(int uid);
	LoginRes login(int uid, std::string token);
private:
	StatusGrpcClient();
	std::unique_ptr<StatusConPool> m_pool;

};