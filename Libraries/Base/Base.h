#pragma once

//#pragma execution_character_set("utf-8")
#define NOMINMAX

//=========================================================
// STANDARD
//=========================================================
#include <stdio.h>
#include <assert.h>
#include <iostream>
#include <chrono>
#include <memory>
#include <mutex>
#include <future>
#include <thread>
#include <condition_variable>
#include <atomic>
#include <set>
#include <limits>
#include <queue>
#include <vector>
#include <algorithm>
#include <ranges>
#include <forward_list>
#include <unordered_map>
#include <unordered_set>
#include <array>
#include <bitset>
#include <string>
#include <functional>
#include <type_traits>
#include <concepts>
#include <utility>
#include <sstream>
#include <random>
#include <regex>
#include <tuple>
#include <iterator>
#include <fstream>
#include <numeric>
#include <cmath>
#include <corecrt_math_defines.h>
#include <cctype>
#include <shared_mutex>
#include <codecvt>

#include <stddef.h>
#include <fcntl.h>
#include <io.h>
#include <cwctype>
#include <any>
#include <variant>

#include <strsafe.h>
#include <string.h>
#include <atlbase.h>
#include <atlconv.h>
#include <concrt.h>

#include <filesystem>
#include <windows.h>
//#undef MOUSE_MOVED
//#include <curses.h>


#include <dbghelp.h>
#include <signal.h>
#include <strsafe.h>
#include <direct.h>

//	Memory Leak
#include <crtdbg.h>
#include <csignal>

//=========================================================
// PPL
//=========================================================
#include <ppl.h>
#include <concurrent_vector.h>
#include <concurrent_unordered_map.h>
#include <concurrent_unordered_set.h>

//=========================================================
// TBB
//=========================================================
//#include <tbb/tbb.h>
//#include <tbb/scalable_allocator.h>
//#include <tbb/parallel_invoke.h>
//#include <tbb/concurrent_vector.h>

//=========================================================
// JSONCPP
//=========================================================
#include <json/json.h>

//=========================================================
// ZLIB
//=========================================================
#include <zlib.h>

//=========================================================
// Agent - exec file
//=========================================================
#include <TlHelp32.h>
//=========================================================
// SQL - 
//=========================================================
#include <sqltypes.h>

//=========================================================
//	spdlog
//	Very fast, header only, C++ logging library
#include <spdlog/spdlog.h>


//=========================================================
// magic_enum
//=========================================================
#define MAGIC_ENUM_RANGE_MIN 0			//    Global settings
#define MAGIC_ENUM_RANGE_MAX 1024		//    Global settings
#include <magic_enum.hpp>

//=========================================================
// core
//=========================================================
#include "DefType.h"
#include "Core/Instance.h"
#include "Core/Singleton.h"

//=========================================================
//	Console
//=========================================================
#include "Core/UInt128.h"
#include "Core/EnumHash.h"
#include "Core/EnumHelper.h"
#include "Core/RangeAdapter.h"
#include "Core/RealTimeClock.h"

#include "ObjID/ContentID.h"
#include "ObjID/ObjID.h"
#include "ObjID/ObjID64.h"
#include "Core/Container.h"
#include "Core/Switcher.h"
#include "Core/CmdTarget.h"

#include "String/String.h"
#include "Core/FileSystem.h"

#include "Core/Util.h"

#include "Json/JsonHelper.h"
#include "Json/JsonWrapper.h"

#ifdef _EXCEL_GENERATER_H
	//=========================================================
	// OpenXLSX
	//=========================================================
	#include <OpenXLSX.hpp>
	#include <OpenXLSX-Exports.hpp>
	#include <headers/XLException.hpp>

	#include <openxlsx/OpenXLSX.hpp>
	#include <openxlsx/OpenXLSX-Exports.hpp>
	#include <openxlsx/headers/XLException.hpp>
	//=========================================================
	//	Excel Reader
	//=========================================================
	#include "Excel/ValueType.h"
	#include "Excel/XLSXReader.h"
	#include "Excel/Sheet-Common.h"
	#include "Excel/Sheet-Enum.h"
	#include "Excel/Sheet-Const.h"
#endif

