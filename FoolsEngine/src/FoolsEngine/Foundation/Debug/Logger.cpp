#include "Logger.h"

namespace fe
{
	thread_local char Logger::mSuffixes[256];
	thread_local UInt Logger::mSuffixesCount;
}