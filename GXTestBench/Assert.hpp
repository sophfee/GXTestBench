#pragma once

#include <cassert>
#include <exception>

namespace GX::Detail
{
	template <std::size_t Ne, std::size_t Nt, std::size_t Nf>
	class GxAssertException : public std::exception
	{
	public:
		GxAssertException(const char(&expression)[Ne], const char(&message)[Nt], const char(&filename)[Nf], std::size_t line) : std::exception(message), expression(expression), filename(filename), line(line) {}

		char expression[Ne];
		char filename[Nf];
		std::size_t line;
	};

	template <std::size_t Ne, std::size_t Nt, std::size_t Nf>
	class Assert
	{
	public:
		static void Throw(const char(&eq)[Ne], const char(&message)[Nt], const char(&filename)[Nf], std::size_t line)
		{
			std::cerr << "Assertion failed: " << message << " in file \"" << filename << "\" at line #" << line << std::endl;
			throw GxAssertException(message, filename, line);
		}
		static void Equals(bool condition, const char(&expression)[Ne], const char(&message)[Nt], const char(&filename)[Nf], std::size_t line)
		{
			if (!condition)
				Throw(expression, message, filename, line);
		}
		static void NotEquals(bool condition, const char(&expression)[Ne], const char(&message)[Nt], const char(&filename)[Nf], std::size_t line)
		{
			if (condition)
				Throw(expression, message, filename, line);
		}
	};
}

#define Assert(condition, message) GX::Detail::Assert::Equals(condition, ##condition, message, __FILE__, __LINE__)
#define AssertEq(condition, message) GX::Detail::Assert::Equals(condition, ##condition, message, __FILE__, __LINE__)
#define AssertNq(condition, message) GX::Detail::Assert::NotEquals(condition, ##condition, message, __FILE__, __LINE__)