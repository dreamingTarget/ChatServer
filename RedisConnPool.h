#pragma once
#include "Const.h"
#include <hiredis.h>
#include <mutex>
#include <iostream>
#include <queue>

class RedisConnPool
{
public:
	RedisConnPool(size_t poolsize, const char* host, int port, const char* passwd) :
		m_poolsize(poolsize), m_host(host), m_port(port), m_b_stop(false)
	{
		for (size_t i = 0; i < poolsize; i++) {
			auto* context = redisConnect(host, port);
			if (context == nullptr || context->err != 0) {
				if (context != nullptr) {
					redisFree(context);
				}
				continue;
			}

			auto reply = (redisReply*)redisCommand(context, "auth %s", passwd);
			if (reply->type == REDIS_REPLY_ERROR) {
				std::cout << "auth error" << std::endl;
				freeReplyObject(reply);
				continue;
			}

			freeReplyObject(reply);
			std::cout << "auth success" << std::endl;
			m_conns.push(context);
		}
	}

	~RedisConnPool() {
		std::lock_guard<std::mutex> locker(m_mtx);
		//close();

		while (!m_conns.empty()) {
			redisFree(m_conns.front());
			m_conns.pop();
		}
	}

	redisContext* getConn() {
		std::unique_lock<std::mutex> locker(m_mtx);
		m_cond.wait(locker, [this]() {
			if (m_b_stop) return true;
			return !m_conns.empty();
			});

		if (m_b_stop) return nullptr;
		auto* conn = m_conns.front();
		m_conns.pop();
		return conn;
	}

	void retConn(redisContext* conn) {
		std::lock_guard<std::mutex> locker(m_mtx);
		if (m_b_stop) return;
		m_conns.push(conn);
		m_cond.notify_one();
	}

	void close() {
		m_b_stop = true;
		m_cond.notify_all();
	}

private:
	std::atomic<bool> m_b_stop;
	size_t m_poolsize;
	const char* m_host;
	int m_port;
	std::queue<redisContext*> m_conns;
	std::mutex m_mtx;
	std::condition_variable m_cond;

};

