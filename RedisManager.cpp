#include "RedisManager.h"
#include "ConfigManager.h"

RedisManager::~RedisManager()
{
    close();
}

//bool RedisManager::connect(const std::string& host, int port)
//{
//    m_connect = redisConnect(host.c_str(), port);
//    if (m_connect == nullptr) return false;
//    if (m_connect != nullptr && m_connect->err) {
//        std::cout << "connect error " << m_connect->errstr << std::endl;
//        return false;
//    }
//    return true;
//}

//SET name "zhangsan" get name = zhangsan
bool RedisManager::get(const std::string& key, std::string& value)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;
    auto reply = (redisReply*)redisCommand(conn, "get %s", key.c_str());
    if (reply == nullptr) {
        std::cout << "[ get" << key << " ] failed" << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    if (reply->type != REDIS_REPLY_STRING) {
        std::cout << "[ get" << key << " ] failed" << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    value = reply->str;
    freeReplyObject(reply);
    std::cout << "succeed to execute command [ get" << key << " ]" << std::endl;

    m_redisPool->retConn(conn);
    return true;
}

bool RedisManager::set(const std::string& key, const std::string& value)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;
    auto reply = (redisReply*)redisCommand(conn, "set %s %s", key.c_str(), value.c_str());
    if (reply == nullptr) {
        std::cout << "execute command [ set" << key << value << " ] failed" << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;

    }
    if (!(reply->type == REDIS_REPLY_STATUS && (strcmp(reply->str, "OK") == 0 || strcmp(reply->str, "ok") == 0))) {
        std::cout << "execute command [ set" << key << value << " ] failed" << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }

    freeReplyObject(reply);
    std::cout << "execute command [ set" << key << value << " ] success" << std::endl;

    m_redisPool->retConn(conn);
    return true;
}

bool RedisManager::auth(const std::string& password)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;
    auto reply = (redisReply*)redisCommand(conn, "auth %s", password.c_str());
    if (reply->type == REDIS_REPLY_ERROR) {
        std::cout << "auth error" << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    else {
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        std::cout << "auth success" << std::endl;
    }

    m_redisPool->retConn(conn);
    return true;
}

bool RedisManager::lpush(const std::string& key, const std::string& value)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;
    auto reply = (redisReply*)redisCommand(conn, "LPUSH %s %s", key.c_str(), value.c_str());
    if (NULL == reply)
    {
        std::cout << "Execut command [ LPUSH " << key << "  " << value << " ] failure ! " << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    if (reply->type != REDIS_REPLY_INTEGER || reply->integer <= 0) {
        std::cout << "Execut command [ LPUSH " << key << "  " << value << " ] failure ! " << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    std::cout << "Execut command [ LPUSH " << key << "  " << value << " ] success ! " << std::endl;
    freeReplyObject(reply);

    m_redisPool->retConn(conn);
    return true;
}

bool RedisManager::lpop(const std::string& key, std::string& value)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;
    auto reply = (redisReply*)redisCommand(conn, "LPOP %s ", key.c_str());
    if (reply == nullptr || reply->type == REDIS_REPLY_NIL) {
        std::cout << "Execut command [ LPOP " << key << " ] failure ! " << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    value = reply->str;
    std::cout << "Execut command [ LPOP " << key << " ] success ! " << std::endl;
    freeReplyObject(reply);

    m_redisPool->retConn(conn);
    return true;
}

bool RedisManager::rpush(const std::string& key, const std::string& value)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;
    auto reply = (redisReply*)redisCommand(conn, "RPUSH %s %s", key.c_str(), value.c_str());
    if (NULL == reply)
    {
        std::cout << "Execut command [ RPUSH " << key << "  " << value << " ] failure ! " << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    if (reply->type != REDIS_REPLY_INTEGER || reply->integer <= 0) {
        std::cout << "Execut command [ RPUSH " << key << "  " << value << " ] failure ! " << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    std::cout << "Execut command [ RPUSH " << key << "  " << value << " ] success ! " << std::endl;
    freeReplyObject(reply);

    m_redisPool->retConn(conn);
    return true;
}

bool RedisManager::rpop(const std::string& key, std::string& value)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;
    auto reply = (redisReply*)redisCommand(conn, "RPOP %s ", key.c_str());
    if (reply == nullptr || reply->type == REDIS_REPLY_NIL) {
        std::cout << "Execut command [ RPOP " << key << " ] failure ! " << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    value = reply->str;
    std::cout << "Execut command [ RPOP " << key << " ] success ! " << std::endl;
    freeReplyObject(reply);

    m_redisPool->retConn(conn);
    return true;
}

bool RedisManager::hset(const std::string& key, const std::string& hkey, const std::string& value)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;
    auto reply = (redisReply*)redisCommand(conn, "HSET %s %s %s", key.c_str(), hkey.c_str(), value.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << value << " ] failure ! " << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << value << " ] success ! " << std::endl;
    freeReplyObject(reply);

    m_redisPool->retConn(conn);
    return true;
}

bool RedisManager::hset(const char* key, const char* hkey, const char* hvalue, size_t hvaluelen)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;

    const char* argv[4];
    size_t argvlen[4];
    argv[0] = "HSET";
    argvlen[0] = 4;
    argv[1] = key;
    argvlen[1] = strlen(key);
    argv[2] = hkey;
    argvlen[2] = strlen(hkey);
    argv[3] = hvalue;
    argvlen[3] = hvaluelen;
    auto reply = (redisReply*)redisCommandArgv(conn, 4, argv, argvlen);
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << hvalue << " ] failure ! " << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << hvalue << " ] success ! " << std::endl;
    freeReplyObject(reply);

    m_redisPool->retConn(conn);
    return true;
}

std::string RedisManager::hget(const std::string& key, const std::string& hkey)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return "";

    const char* argv[3];
    size_t argvlen[3];
    argv[0] = "HGET";
    argvlen[0] = 4;
    argv[1] = key.c_str();
    argvlen[1] = key.length();
    argv[2] = hkey.c_str();
    argvlen[2] = hkey.length();
    auto reply = (redisReply*)redisCommandArgv(conn, 3, argv, argvlen);
    if (reply == nullptr || reply->type == REDIS_REPLY_NIL) {
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        std::cout << "Execut command [ HGet " << key << " " << hkey << "  ] failure ! " << std::endl;
        return "";
    }
    std::string value = reply->str;
    freeReplyObject(reply);
    std::cout << "Execut command [ HGet " << key << " " << hkey << " ] success ! " << std::endl;

    m_redisPool->retConn(conn);
    return value;
}

bool RedisManager::hdel(const std::string& key, const std::string& field)
{
    auto connect = m_redisPool->getConn();
    if (connect == nullptr) {
        return false;
    }

    Defer defer([&connect, this]() {
        m_redisPool->retConn(connect);
        });

    redisReply* reply = (redisReply*)redisCommand(connect, "HDEL %s %s", key.c_str(), field.c_str());
    if (reply == nullptr) {
        std::cerr << "HDEL command failed" << std::endl;
        return false;
    }

    bool success = false;
    if (reply->type == REDIS_REPLY_INTEGER) {
        success = reply->integer > 0;
    }

    freeReplyObject(reply);
    return success;
}

bool RedisManager::del(const std::string& key)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;
    auto reply = (redisReply*)redisCommand(conn, "DEL %s", key.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        std::cout << "Execut command [ Del " << key << " ] failure ! " << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    std::cout << "Execut command [ Del " << key << " ] success ! " << std::endl;
    freeReplyObject(reply);

    m_redisPool->retConn(conn);
    return true;
}

bool RedisManager::existsKey(const std::string& key)
{
    auto conn = m_redisPool->getConn();
    if (conn == nullptr) return false;
    auto reply = (redisReply*)redisCommand(conn, "exists %s", key.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER || reply->integer == 0) {
        std::cout << "Not Found [ Key " << key << " ]  ! " << std::endl;
        freeReplyObject(reply);

        m_redisPool->retConn(conn);
        return false;
    }
    std::cout << " Found [ Key " << key << " ] exists ! " << std::endl;
    freeReplyObject(reply);

    m_redisPool->retConn(conn);
    return true;
}

void RedisManager::close() {
    //redisFree(m_connect);
    m_redisPool->close();
}

RedisManager::RedisManager()
{
    std::string host = ConfigManager::getInstance()["Redis"]["host"];
    std::string port = ConfigManager::getInstance()["Redis"]["port"];
    std::string passwd = ConfigManager::getInstance()["Redis"]["passwd"];
    m_redisPool.reset(new RedisConnPool(5, host.c_str(), std::stoi(port), passwd.c_str()));
}
