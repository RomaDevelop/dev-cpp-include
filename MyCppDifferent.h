//--------------------------------------------------------------------------------------------------------------------------
#ifndef MyCppDifferent_H
#define MyCppDifferent_H
//--------------------------------------------------------------------------------------------------------------------------
#include <direct.h>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <optional>
#include <functional>
#include <algorithm>
#include <iomanip>

#include "CodeMarkers.h"
//--------------------------------------------------------------------------------------------------------------------------
class MyCppDifferent
{
public:
	inline static std::string ToDiapasons(const std::vector<int> &vect);
	inline static std::vector<ushort> Digits(uint number);

	inline static std::string GetPathToExe();	
	// если программа запускается из среды Qt creator, то выдаёт путь не до конца
	// пропускает последнюю папку debug или release
	// если программа запущена уже как выпущенный exe-файл, то всё норм

	inline static std::string current_date_time(const char *format = "%Y.%m.%d %H-%M-%S");

	inline static void sleep_ms(uint milliseconds) { std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds)); }

	/// Ожидание постепенно увеличивающимися интервалами до истечения максимального ожидания или наступления события
	/// Возвращает true если condition_to_interrupt выполнилось.
	/// Единичный интервал ожидания начинается с 1 мс и увеличивается на 1 мс каждую итерацию до 30 мс максимум.
	template<typename Condition>
	inline static bool wait_for_ms_increasing(unsigned int max_wait_milliseconds, const Condition& condition_to_interrupt);

	template<class T>
	struct reverted_container
	{
		T *container_ptr;

		reverted_container(T &aContainer): container_ptr{&aContainer} {}

		auto begin() { return container_ptr->rbegin(); }
		auto begin() const { return container_ptr->rbegin(); }
		auto end() { return container_ptr->rend(); }
		auto end() const { return container_ptr->rend(); }
	};

	template<class T>
	inline static auto reverse(T &aContainer) { return reverted_container(aContainer); }

	inline static std::array<unsigned char,4> to_bytes(float value); // return[0] - нулевой байт value
	inline static float to_float(std::array<unsigned char,4> bytes); // нулевой байт в return = bytes[0]
	inline static bool test_float_to_bytes_conversion();

	// Нужная функция для set, map до С++ 20, там есть готовая
	template <typename Container, typename Predicate>
	inline static auto erase_if_with_cycle(Container& c, Predicate pred) {
		auto old_size = c.size();

		for (auto it = c.begin(); it != c.end(); ) {
			if (pred(*it)) {
				it = c.erase(it);
			} else {
				++it;
			}
		}

		return old_size - c.size();
	}
};

/// namespace any_guard contains universal RAII guards that sets and restores a variable
/// or executes custom functions on scope enter and exit
namespace any_guard {

	// class var_setter
	/// A universal RAII guard that sets and restores a variable
	// Separate VarT and ValT types are required to support proxy/wrapper types (such as std::atomic<T>),
	// which are non-copyable/non-movable and prevent template argument deduction when assigned raw values.
	template <class VarT, class ValT>
	class [[nodiscard]] var_setter
	{
	public:
		/// Sets variable to startValue on construction, and to endValue on destruction
		var_setter(VarT &variable, ValT startValue, ValT endValue):
			m_variable {variable}
		{
			m_variable = std::move(startValue);
			m_end_value = std::move(endValue);
		}

		~var_setter() { m_variable = std::move(m_end_value); }

	private:
		VarT &m_variable;
		ValT m_end_value;
	};

	// class function_caller
	/// A universal RAII guard that calls function with args
	template <class T, typename Function>
	class [[nodiscard]] function_caller
	{
	public:
		/// Call function with startArg on construction, and endArg on destruction
		function_caller(Function foo, const T& startArg, T endArg):
			m_foo {std::move(foo)},
			m_end_value{std::move(endArg)}
		{
			m_foo(startArg);
		}

		~function_caller() { if(m_foo) m_foo(m_end_value); }

	private:
		Function m_foo;
		T m_end_value;
	};

	// class functions_caller
	/// A universal RAII guard that calls functions
	class [[nodiscard]] functions_caller
	{
	public:

		/// Call startFoo on construction, and endFoo on destruction
		functions_caller(const std::function<void()> &startFoo, std::function<void()> endFoo):
			m_endFoo {std::move(endFoo)}
		{
			if(startFoo) startFoo();
		}

		~functions_caller()
		{
			if(m_endFoo) m_endFoo();
		}

	private:
		std::function<void()> m_endFoo;
	};
}

//--------------------------------------------------------------------------------------------------------------------------

std::string MyCppDifferent::ToDiapasons(const std::vector<int> &vect)
{
	std::string resOff;
	if(vect.size())
	{
		resOff = std::to_string(vect[0]);
		int interval = 1;
		for(int i=1; i<(int)vect.size(); i++)
		{
			if(vect[i] - vect[i-1] == 1)
			{
				if(resOff[static_cast<int>(resOff.size())-1] != '-') resOff += "-";
				interval++;

			}
			else
			{
				if(resOff[static_cast<int>(resOff.size())-1] == '-')
				{
					if(interval == 2)
					{
						resOff[static_cast<int>(resOff.size())-1] = ',';
						resOff += " ";
					}
					resOff += std::to_string(vect[i-1]) + ", " + std::to_string(vect[i]);
				}
				else resOff += ", " + std::to_string(vect[i]);
				interval = 1;
			}
		}

		if(resOff[static_cast<int>(resOff.size())-1] == '-') resOff += std::to_string(vect.back());
	}
	return resOff;
}

std::vector<ushort> MyCppDifferent::Digits(uint number)
{
	std::vector<ushort> digits;
	while(number > 0)
	{
		digits.insert(digits.begin(), number % 10);
		number /= 10;
	}
	return digits;
}

std::string MyCppDifferent::GetPathToExe()
{
	char buffer[_MAX_PATH];
	if(getcwd(buffer, _MAX_PATH) != NULL)
	{
		std::string path(buffer);
		std::replace(path.begin(), path.end(), '\\', '/');
		return path;
	}
	else
	{
		std::cerr << "GetPathToExe ERROR getcwd returned NULL" << std::endl;
		return "ERROR";
	}
}

std::string MyCppDifferent::current_date_time(const char * format)
{
	if(0) CodeMarkers::to_do("нужно пределать эту функцию, убрать stringstream и put_time, сделать быстрее");

	time_t now = time(nullptr); // Получаем текущее время как количество секунд с начала 1970 года
	struct tm timeinfo;
	localtime_s(&timeinfo, &now); // Преобразуем время в структуру tm с локальным временем
	std::stringstream ss;
	ss << std::put_time(&timeinfo, format);
	std::string time_str = ss.str();
	return time_str;
}

template<typename Condition>
bool MyCppDifferent::wait_for_ms_increasing(unsigned int max_wait_milliseconds, const Condition& condition_to_interrupt)
{
	using clock = std::chrono::steady_clock;
	const auto deadline = clock::now() + std::chrono::milliseconds(max_wait_milliseconds);

	unsigned int one_wait = 1;

	while (!condition_to_interrupt())
	{
		const auto now = clock::now();
		if (now >= deadline) return false;

		const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count();
		if (left <= 0) return false;

		const auto actual_wait = std::min<long long>(one_wait, left);
		std::this_thread::sleep_for(std::chrono::milliseconds(actual_wait));

		// Постепенно увеличиваем до потолка в 30 мс
		if (one_wait < 30) ++one_wait;
	}

	return true;
}

std::array<unsigned char, 4> MyCppDifferent::to_bytes(float value)
{
	const int size = 4;
	const int sizeOf = sizeof(value);
	if(sizeOf != size) { std::cerr << "ToBytes error, sizeof(float) = " + std::to_string(sizeOf); return {}; }

	std::array<unsigned char,size> ret;
	unsigned char* ptr = reinterpret_cast<unsigned char*>(&value);
	for(int i=0; i<size; i++)
	{
		ret[i] = ptr[i];
	}

	return ret;
}

float MyCppDifferent::to_float(std::array<unsigned char, 4> bytes)
{
	const int size = bytes.size();
	const int sizeOf = sizeof(float);
	if(sizeOf != size) { std::cerr << "ToBytes error, sizeof(float) = " + std::to_string(sizeOf); return {}; }

	float ret;
	unsigned char* ptr = reinterpret_cast<unsigned char*>(&ret);
	for(int i=0; i<size; i++)
	{
		ptr[i] = bytes[i];
	}

	return ret;
}

bool MyCppDifferent::test_float_to_bytes_conversion()
{
	bool res = true;
	srand(time(nullptr));

	float from;
	std::array<unsigned char,4> bytes;
	float to;
	std::cerr.precision(15);
	for(int i=0; i<10; i++)
	{
		from = (float) rand() / rand();
		bytes = to_bytes(from);
		to = to_float(bytes);
		if(fabs(from - to) > fabs(from) * 0.00001)
		{ std::cerr << "bad conversion " << from << " -> " << to << " fabs=" << fabs(from - to) << std::endl; res = false; }

		from = (float) rand() / - rand();
		bytes = to_bytes(from);
		to = to_float(bytes);
		if(fabs(from - to) > fabs(from) * 0.00001)
		{ std::cerr << "bad conversion " << from << " -> " << to << " fabs=" << fabs(from - to) << std::endl; res = false; }

		from = (float) rand() / rand() * 999999.0f;
		bytes = to_bytes(from);
		to = to_float(bytes);
		if(fabs(from - to) > fabs(from) * 0.00001)
		{ std::cerr << "bad conversion " << from << " -> " << to << " fabs=" << fabs(from - to) << std::endl; res = false; }

		from = (float) rand() / - rand() * 999999.0f;
		bytes = to_bytes(from);
		to = to_float(bytes);
		if(fabs(from - to) > fabs(from) * 0.000001)
		{ std::cerr << "bad conversion " << from << " -> " << to << " fabs=" << fabs(from - to) << std::endl; res = false; }
	}

	return res;
}

//--------------------------------------------------------------------------------------------------------------------------
#endif
//--------------------------------------------------------------------------------------------------------------------------
