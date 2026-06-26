#include "AsioIOServicePool.h"
#include <iostream>

AsioIOServicePool::~AsioIOServicePool()
{
	stop();
	std::cout << "~AsioIOServicePool()" << std::endl;
}

AsioIOServicePool::IOService& AsioIOServicePool::getIOService()
{
	// TODO: 在此处插入 return 语句
	IOService& service = m_ioServices[m_nextIOService++];
	if (m_nextIOService == m_ioServices.size()) m_nextIOService = 0;
	return service;
}

void AsioIOServicePool::stop() {
	for (auto& it : m_works) {
		it->get_io_context().stop();
		it.reset();
	}

	for (auto& it : m_threads) {
		it.join();
	}
}

AsioIOServicePool::AsioIOServicePool(std::size_t size) : 
	m_ioServices(size), m_works(size), m_nextIOService(0)
{
	for (int i = 0; i < size; i++) {
		m_works[i] = std::unique_ptr<Work>(new Work(m_ioServices[i]));
	}
	for (int i = 0; i < m_ioServices.size(); i++) {
		m_threads.emplace_back([this, i]() {
			m_ioServices[i].run();
			});
	}
}
