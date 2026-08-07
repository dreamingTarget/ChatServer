// ChatServer.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include "LogicSystem.h"
#include <csignal>
#include <thread>
#include <mutex>
#include "AsioIOServicePool.h"
#include "CServer.h"
#include "ConfigManager.h"
#include "RedisManager.h"
#include "ChatServiceImpl.h"

using namespace std;
bool bstop = false;
std::condition_variable cond_quit;
std::mutex mutex_quit;

int main()
{
	auto& cfg = ConfigManager::getInstance();
	auto server_name = cfg["SelfServer"]["name"];
	try {
		auto pool = AsioIOServicePool::getInstance();
		//将登录数设置为0
		RedisManager::getInstance()->hset(LOGIN_COUNT, server_name, "0");

		//定义一个GrpcServer

		std::string server_address(cfg["SelfServer"]["host"] + ":" + cfg["SelfServer"]["rpcport"]);
		ChatServiceImpl service;
		grpc::ServerBuilder builder;
		// 监听端口和添加服务
		builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
		builder.RegisterService(&service);
		// 构建并启动gRPC服务器
		std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
		std::cout << "RPC Server listening on " << server_address << std::endl;

		//单独启动一个线程处理grpc服务
		std::thread  grpc_server_thread([&server]() {
			server->Wait();
			});

		boost::asio::io_context  io_context;
		boost::asio::signal_set signals(io_context, SIGINT, SIGTERM);
		signals.async_wait([&io_context, pool, &server](auto, auto) {
			io_context.stop();
			pool->stop();
			server->Shutdown();
			});
		auto port_str = cfg["SelfServer"]["port"];
		CServer s(io_context, atoi(port_str.c_str()));
		io_context.run();
		RedisManager::getInstance()->hdel(LOGIN_COUNT, server_name);
		RedisManager::getInstance()->close();
		grpc_server_thread.join();
	}
	catch (std::exception& e) {
		std::cerr << "Exception: " << e.what() << endl;
		RedisManager::getInstance()->hdel(LOGIN_COUNT, server_name);
		RedisManager::getInstance()->close();
	}

}
