// Minimal test harness shared by the logic test files (no third-party dependency).
#pragma once

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace BFTest
{
	struct FTestCase
	{
		std::string Name;
		std::function<void()> Body;
	};

	inline std::vector<FTestCase>& Registry()
	{
		static std::vector<FTestCase> Tests;
		return Tests;
	}

	inline int& Failures()
	{
		static int Count = 0;
		return Count;
	}

	inline int& Checks()
	{
		static int Count = 0;
		return Count;
	}

	inline void Check(bool bCondition, const char* Expr, const char* File, int Line)
	{
		++Checks();
		if (!bCondition)
		{
			++Failures();
			std::printf("    FAILED: %s (%s:%d)\n", Expr, File, Line);
		}
	}

	inline bool Near(float A, float B, float Tolerance = 1e-4f)
	{
		return std::fabs(A - B) <= Tolerance;
	}

	struct FRegistrar
	{
		FRegistrar(const char* Name, std::function<void()> Body) { Registry().push_back({Name, std::move(Body)}); }
	};
}

#define CHECK(Expr) ::BFTest::Check((Expr), #Expr, __FILE__, __LINE__)
#define TEST(Name) \
	static void Name(); \
	static ::BFTest::FRegistrar Name##_Registrar(#Name, Name); \
	static void Name()
