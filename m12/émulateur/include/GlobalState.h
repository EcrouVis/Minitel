#ifndef GLOBALSTATE_H
#define GLOBALSTATE_H
#include <atomic>
#include <cstdio>
#include <mutex>

struct GlobalState{
	//std::atomic_bool shutdown=false;
	std::atomic_bool minitelOn=false;
	std::atomic_bool stepByStep=false;
};

#endif