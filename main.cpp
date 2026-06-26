#include <iostream>
#include "LogicSystem.h"
#include <csignal>
#include <thread>
#include <mutex>
#include "AsioIOServicePool.h"
#include "CServer.h"
#include "ConfigManager.h"

using namespace std;
condition_variable cond_quit;
mutex mtx_quit;
bool stop = false;

int main() {
	cout << "hello chatserver" << endl;

	try {
		auto& config = ConfigManager::getInstance();
		auto pool = AsioIOServicePool::getInstance();
		boost::asio::io_context ioc;
		boost::asio::signal_set sig(ioc, SIGINT, SIGTERM);
		sig.async_wait([&ioc, pool](auto, auto) {
			ioc.stop();
			pool->stop();
			});

		auto port_str = config["SelfServer"]["port"];
		CServer server(ioc, stoi(port_str));
		ioc.run();
	}
	catch (exception& e) {
		cerr << "exception is " << e.what() << endl;
	}

	return 0;
}
