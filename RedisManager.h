#pragma once
#include "Const.h"
#include "RedisConnPool.h"
#include "Singleton.h"

class RedisManager : public Singleton<RedisManager>
{
	friend class Singleton<RedisManager>;

public:
	~RedisManager();
	//bool connect(const std::string& host, int port);
	bool get(const std::string& key, std::string& value);
	bool set(const std::string& key, const std::string& value);
	bool auth(const std::string& password);
	bool lpush(const std::string& key, const std::string& value);
	bool lpop(const std::string& key, std::string& value);
	bool rpush(const std::string& key, const std::string& value);
	bool rpop(const std::string& key, std::string& value);
	bool hset(const std::string& key, const std::string& hkey, const std::string& value);
	bool hset(const char* key, const char* hkey, const char* hvalue, size_t hvaluelen);
	std::string hget(const std::string& key, const std::string& hkey);
	bool hdel(const std::string& key, const std::string& field);
	bool del(const std::string& key);
	bool existsKey(const std::string& key);
	void close();

private:
	RedisManager();

private:
	//redisContext* m_connect;
	//redisReply* m_reply;
	std::unique_ptr<RedisConnPool> m_redisPool;

};

