#include "MysqlDao.h"
#include "ConfigManager.h"

MysqlPool::MysqlPool(const std::string& url, const std::string& user, const std::string& pass, const std::string& schema, int poolsize)
	: m_url(url), m_user(user), m_pass(pass), m_schema(schema), m_poolsize(poolsize), m_b_stop(false)
{
	try {
		for (int i = 0; i < poolsize; i++) {
			sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
			auto* conn = driver->connect(url, user, pass);

			std::cout << "url: " << url << std::endl;

			conn->setSchema(schema);
			//获取当前时间戳
			auto currtime = std::chrono::system_clock::now().time_since_epoch();
			//将时间戳转换为秒
			long long timestamp = std::chrono::duration_cast<std::chrono::seconds>(currtime).count();
			m_pool.push(std::make_unique<SqlConnection>(conn, timestamp));
		}

		m_check_thread = std::thread([this]() {
			while (!m_b_stop) {
				checkConnection();
				std::this_thread::sleep_for(std::chrono::seconds(60));
			}
			});

		m_check_thread.detach();
	}
	catch (sql::SQLException& e) {
		// 处理异常
		std::cout << "mysql pool init failed, error is " << e.what() << std::endl;
	}
}

MysqlPool::~MysqlPool()
{
	std::lock_guard<std::mutex> locker(m_mtx);
	while (!m_pool.empty()) {
		m_pool.pop();
	}
}

void MysqlPool::checkConnection()
{
	std::lock_guard<std::mutex> locker(m_mtx);
	int poolsize = m_pool.size();
	//获取当前时间戳
	auto currtime = std::chrono::system_clock::now().time_since_epoch();
	//将时间戳转换为秒
	long long timestamp = std::chrono::duration_cast<std::chrono::seconds>(currtime).count();
	for (int i = 0; i < poolsize; i++) {
		auto conn = std::move(m_pool.front());
		m_pool.pop();
		Defer defer([this, &conn]() {
			m_pool.push(std::move(conn));
			});

		if (timestamp - conn->m_last_oper_time < 5) continue;

		try {
			std::unique_ptr<sql::Statement> state(conn->m_conn->createStatement());
			state->executeQuery("select 1");
			conn->m_last_oper_time = timestamp;
			//std::cout << "execute timer alive query , cur is " << timestamp << std::endl;
		}
		catch (sql::SQLException& e) {
			std::cout << "error keeping connection alive: " << e.what() << std::endl;
			//重新创建连接并替换旧的连接
			sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
			auto* newconn = driver->connect(m_url, m_user, m_pass);
			newconn->setSchema(m_schema);
			conn->m_conn.reset(newconn);
			conn->m_last_oper_time = timestamp;
		}
	}
}

std::unique_ptr<SqlConnection> MysqlPool::getConnection()
{
	std::unique_lock<std::mutex> locker(m_mtx);
	m_cond.wait(locker, [this]() {
		if (m_b_stop) return true;
		return !m_pool.empty();
		});

	if (m_b_stop) return nullptr;

	auto conn = std::move(m_pool.front());
	m_pool.pop();
	return conn;
}

void MysqlPool::retConnection(std::unique_ptr<SqlConnection> conn)
{
	std::unique_lock<std::mutex> locker(m_mtx);
	if (m_b_stop) return;
	m_pool.push(std::move(conn));
	m_cond.notify_one();
}

void MysqlPool::close() {
	m_b_stop = true;
	m_cond.notify_all();
}

MysqlDao::MysqlDao()
{
	auto& config = ConfigManager::getInstance();
	const auto& host = config["Mysql"]["host"];
	const auto& port = config["Mysql"]["port"];
	const auto& pwd = config["Mysql"]["passwd"];
	const auto& schema = config["Mysql"]["schema"];
	const auto& user = config["Mysql"]["user"];

	std::cout << host << ", " << port << ", " << pwd << ", " << schema << ", " << user << std::endl;

	m_sqlpool = std::make_unique<MysqlPool>(host + ":" + port, user, pwd, schema, 5);
}

MysqlDao::~MysqlDao()
{
	m_sqlpool->close();
}

int MysqlDao::regUser(const std::string& name, const std::string& email, const std::string& pwd)
{
	auto conn = m_sqlpool->getConnection();

	// 优化：使用Defer，保证连接必归还，无需重复写retConnection
	Defer defer([this, &conn]() {
		m_sqlpool->retConnection(std::move(conn));
		});

	try {
		if (conn == nullptr) return -1;
		//准备调用存储过程
		std::unique_ptr<sql::PreparedStatement> state(conn->m_conn->prepareStatement("CALL reg_user(?, ?, ?, @result)"));
		//设置输入参数
		state->setString(1, name);
		state->setString(2, email);
		state->setString(3, pwd);
		//由于PreparedStatement不直接支持注册输出参数，我们需要使用会话变量或其他方法来获取输出参数的值
		//执行存储过程
		state->execute();
		//如果存储过程设置了会话变量或有其他方式获取输出参数的值，你可以在这里执行SELECT查询来获取它们
	    //例如，如果存储过程设置了一个会话变量@result来存储输出结果，可以这样获取：
		std::unique_ptr<sql::Statement> stateres(conn->m_conn->createStatement());
		std::unique_ptr<sql::ResultSet> res(stateres->executeQuery("select @result as result"));
		if (res->next()) {
			int result = res->getInt("result");
			std::cout << "result: " << result << std::endl;
			//m_sqlpool->retConnection(std::move(conn));
			return result;
		}
		//m_sqlpool->retConnection(std::move(conn));
		return -1;

	}
	catch (sql::SQLException& e) {
		//m_sqlpool->retConnection(std::move(conn));
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return -1;
	}

	return 0;
}

bool MysqlDao::checkEmail(const std::string& name, const std::string& email) {
	auto conn = m_sqlpool->getConnection();
	Defer defer([this, &conn]() {m_sqlpool->retConnection(std::move(conn)); });
	try {
		if (conn == nullptr) return false;
		//准备查询语句
		std::unique_ptr<sql::PreparedStatement> state(conn->m_conn->prepareStatement("select email from user where name = ?"));
		//绑定参数
		state->setString(1, name);
		//执行查询
		std::unique_ptr<sql::ResultSet> res(state->executeQuery());
		//遍历结果集
		while (res->next()) {
			std::cout << "check email: " << res->getString("email") << std::endl;
			if (email != res->getString("email")) {
				return false;
			}
			return true;
		}
		return true;
	}
	catch (sql::SQLException& e) {
		//m_sqlpool->retConnection(std::move(conn));
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return false;
	}
}

bool MysqlDao::updatePwd(const std::string& name, const std::string& pwd) {
	auto conn = m_sqlpool->getConnection();
	Defer defer([this, &conn]() {m_sqlpool->retConnection(std::move(conn)); });
	try {
		if (conn == nullptr) return false;
		//准备查询语句
		std::unique_ptr<sql::PreparedStatement> state(conn->m_conn->prepareStatement("update user set pwd = ? where name = ?"));
		//绑定参数
		state->setString(1, pwd);
		state->setString(2, name);
		int updateCnt = state->executeUpdate();
		std::cout << "updateCnt: " << updateCnt << std::endl;
		return true;
	}
	catch (sql::SQLException& e) {
		//m_sqlpool->retConnection(std::move(conn));
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return false;
	}

}

bool MysqlDao::checkPwd(const std::string& email, const std::string& pwd, UserInfo& userInfo)
{
	auto con = m_sqlpool->getConnection();
	if (con == nullptr) {
		return false;
	}

	Defer defer([this, &con]() {
		m_sqlpool->retConnection(std::move(con));
		});

	try {
		// 准备SQL语句
		std::unique_ptr<sql::PreparedStatement> pstmt(con->m_conn->prepareStatement("SELECT * FROM user WHERE email = ?"));
		pstmt->setString(1, email); // 将username替换为你要查询的用户名

		// 执行查询
		std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
		std::string origin_pwd = "";
		// 遍历结果集
		while (res->next()) {
			origin_pwd = res->getString("pwd");
			// 输出查询到的密码
			std::cout << "Password: " << origin_pwd << std::endl;
			break;
		}

		if (pwd != origin_pwd) {
			return false;
		}
		userInfo.name = res->getString("name");
		userInfo.email = res->getString("email");
		userInfo.uid = res->getInt("uid");
		userInfo.pwd = origin_pwd;
		return true;
	}
	catch (sql::SQLException& e) {
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return false;
	}
}

std::shared_ptr<UserInfo> MysqlDao::getUser(int uid)
{
	auto conn = m_sqlpool->getConnection();
	if (conn == nullptr) {
		return nullptr;
	}

	Defer defer([this, &conn]() {
		m_sqlpool->retConnection(std::move(conn));
		});

	try {
		// 准备SQL语句
		std::unique_ptr<sql::PreparedStatement> pstmt(conn->m_conn->prepareStatement("SELECT * FROM user WHERE uid = ?"));
		pstmt->setInt(1, uid); // 将uid替换为你要查询的uid

		// 执行查询
		std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
		std::shared_ptr<UserInfo> user_ptr = nullptr;
		// 遍历结果集
		while (res->next()) {
			user_ptr.reset(new UserInfo);
			user_ptr->pwd = res->getString("pwd");
			user_ptr->email = res->getString("email");
			user_ptr->name = res->getString("name");
			user_ptr->nick = res->getString("nick");
			user_ptr->desc = res->getString("desc");
			user_ptr->sex = res->getInt("sex");
			user_ptr->uid = res->getInt("uid");
			user_ptr->icon = res->getString("icon");
			break;
		}
		return user_ptr;
	}
	catch (sql::SQLException& e) {
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return nullptr;
	}
}

std::shared_ptr<UserInfo> MysqlDao::getUser(std::string name)
{
	auto con = m_sqlpool->getConnection();
	if (con == nullptr) {
		return nullptr;
	}

	Defer defer([this, &con]() {
		m_sqlpool->retConnection(std::move(con));
		});

	try {
		// 准备SQL语句
		std::unique_ptr<sql::PreparedStatement> pstmt(con->m_conn->prepareStatement("SELECT * FROM user WHERE name = ?"));
		pstmt->setString(1, name); // 将uid替换为你要查询的uid

		// 执行查询
		std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
		std::shared_ptr<UserInfo> user_ptr = nullptr;
		// 遍历结果集
		while (res->next()) {
			user_ptr.reset(new UserInfo);
			user_ptr->pwd = res->getString("pwd");
			user_ptr->email = res->getString("email");
			user_ptr->name = res->getString("name");
			user_ptr->nick = res->getString("nick");
			user_ptr->desc = res->getString("desc");
			user_ptr->sex = res->getInt("sex");
			user_ptr->uid = res->getInt("uid");
			user_ptr->icon = res->getString("icon");
			break;
		}
		return user_ptr;
	}
	catch (sql::SQLException& e) {
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return nullptr;
	}
}

bool MysqlDao::addFriendApply(const int& from, const int& to)
{
	auto con = m_sqlpool->getConnection();
	if (con == nullptr) {
		return false;
	}

	Defer defer([this, &con]() {
		m_sqlpool->retConnection(std::move(con));
		});

	try {
		// 准备SQL语句
		std::unique_ptr<sql::PreparedStatement> pstmt(con->m_conn->prepareStatement("INSERT INTO friend_apply (from_uid, to_uid) values (?,?) "
			"ON DUPLICATE KEY UPDATE from_uid = from_uid, to_uid = to_uid"));
		pstmt->setInt(1, from); // from id
		pstmt->setInt(2, to);
		// 执行更新
		int rowAffected = pstmt->executeUpdate();
		if (rowAffected < 0) {
			return false;
		}
		return true;
	}
	catch (sql::SQLException& e) {
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return false;
	}


	return true;
}

bool MysqlDao::getApplyList(int touid, std::vector<std::shared_ptr<ApplyInfo>>& applyList, int begin, int limit)
{
	auto con = m_sqlpool->getConnection();
	if (con == nullptr) {
		return false;
	}

	Defer defer([this, &con]() {
		m_sqlpool->retConnection(std::move(con));
		});


	try {
		// 准备SQL语句, 根据起始id和限制条数返回列表
		std::unique_ptr<sql::PreparedStatement> pstmt(con->m_conn->prepareStatement("select apply.from_uid, apply.status, user.name, "
			"user.nick, user.sex from friend_apply as apply join user on apply.from_uid = user.uid where apply.to_uid = ? "
			"and apply.id > ? order by apply.id ASC LIMIT ? "));

		pstmt->setInt(1, touid); // 将uid替换为你要查询的uid
		pstmt->setInt(2, begin); // 起始id
		pstmt->setInt(3, limit); //偏移量
		// 执行查询
		std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
		// 遍历结果集
		while (res->next()) {
			auto name = res->getString("name");
			auto uid = res->getInt("from_uid");
			auto status = res->getInt("status");
			auto nick = res->getString("nick");
			auto sex = res->getInt("sex");
			auto apply_ptr = std::make_shared<ApplyInfo>(uid, name, "", "", nick, sex, status);
			applyList.push_back(apply_ptr);
		}
		return true;
	}
	catch (sql::SQLException& e) {
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return false;
	}
}

bool MysqlDao::authFriendApply(const int& from, const int& to) {
	auto con = m_sqlpool->getConnection();
	if (con == nullptr) {
		return false;
	}

	Defer defer([this, &con]() {
		m_sqlpool->retConnection(std::move(con));
		});

	try {
		// 准备SQL语句
		std::unique_ptr<sql::PreparedStatement> pstmt(con->m_conn->prepareStatement("UPDATE friend_apply SET status = 1 "
			"WHERE from_uid = ? AND to_uid = ?"));
		//反过来的申请时from，验证时to
		pstmt->setInt(1, to); // from id
		pstmt->setInt(2, from);
		// 执行更新
		int rowAffected = pstmt->executeUpdate();
		if (rowAffected < 0) {
			return false;
		}
		return true;
	}
	catch (sql::SQLException& e) {
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return false;
	}


	return true;
}

bool MysqlDao::addFriend(const int& from, const int& to, std::string back_name) {
	auto con = m_sqlpool->getConnection();
	if (con == nullptr) {
		return false;
	}

	Defer defer([this, &con]() {
		m_sqlpool->retConnection(std::move(con));
		});

	try {

		//开始事务
		con->m_conn->setAutoCommit(false);

		// 准备第一个SQL语句, 插入认证方好友数据
		std::unique_ptr<sql::PreparedStatement> pstmt(con->m_conn->prepareStatement("INSERT IGNORE INTO friend(self_id, friend_id, back) "
			"VALUES (?, ?, ?) "
		));
		//反过来的申请时from，验证时to
		pstmt->setInt(1, from); // from id
		pstmt->setInt(2, to);
		pstmt->setString(3, back_name);
		// 执行更新
		int rowAffected = pstmt->executeUpdate();
		if (rowAffected < 0) {
			con->m_conn->rollback();
			return false;
		}

		//准备第二个SQL语句，插入申请方好友数据
		std::unique_ptr<sql::PreparedStatement> pstmt2(con->m_conn->prepareStatement("INSERT IGNORE INTO friend(self_id, friend_id, back) "
			"VALUES (?, ?, ?) "
		));
		//反过来的申请时from，验证时to
		pstmt2->setInt(1, to); // from id
		pstmt2->setInt(2, from);
		pstmt2->setString(3, "");
		// 执行更新
		int rowAffected2 = pstmt2->executeUpdate();
		if (rowAffected2 < 0) {
			con->m_conn->rollback();
			return false;
		}

		// 提交事务
		con->m_conn->commit();
		std::cout << "addfriend insert friends success" << std::endl;

		return true;
	}
	catch (sql::SQLException& e) {
		// 如果发生错误，回滚事务
		if (con) {
			con->m_conn->rollback();
		}
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return false;
	}


	return true;
}

bool MysqlDao::getFriendList(int self_id, std::vector<std::shared_ptr<UserInfo> >& user_info_list) {
	auto con = m_sqlpool->getConnection();
	if (con == nullptr) {
		return false;
	}

	Defer defer([this, &con]() {
		m_sqlpool->retConnection(std::move(con));
		});


	try {
		// 准备SQL语句, 根据起始id和限制条数返回列表
		std::unique_ptr<sql::PreparedStatement> pstmt(con->m_conn->prepareStatement("select * from friend where self_id = ? "));

		pstmt->setInt(1, self_id); // 将uid替换为你要查询的uid

		// 执行查询
		std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
		// 遍历结果集
		while (res->next()) {
			auto friend_id = res->getInt("friend_id");
			auto back = res->getString("back");
			//再一次查询friend_id对应的信息
			auto user_info = getUser(friend_id);
			if (user_info == nullptr) {
				continue;
			}

			user_info->back = user_info->name;
			user_info_list.push_back(user_info);
		}
		return true;
	}
	catch (sql::SQLException& e) {
		std::cerr << "SQLException: " << e.what();
		std::cerr << " (MySQL error code: " << e.getErrorCode();
		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
		return false;
	}

	return true;
}

