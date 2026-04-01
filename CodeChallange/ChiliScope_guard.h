//## Day 1：实现 `scope_guard`
//
//### 目标
//
//写一个作用域退出自动执行的工具。
//
//### 示例
//
//```cpp
//auto guard = scope_guard([] {
//    std::cout << "cleanup\n";
//    });
//```
//S
//### 要求
//
//* 构造时接收可调用对象
//* 析构时执行
//* 支持 `dismiss()`，取消执行
//* 禁止 copy
//* 支持 move
//
//### 训练重点
//
//* RAII
//* 生命周期
//* move 语义
//* 小工具类设计
//
//-- -  scope guard 创建局部对象 里面保存一个回调函数  在析构函数判断自动执行回调
#pragma once
#include <utility>
#include <type_traits>
#include <stdexcept>

template<typename F>
class Scope_Exit
{
public:
	Scope_Exit(F&& f) : func(std::forward<F>(f)), active(true)
	{

	}
	Scope_Exit(const F& f) : func(f), active(true)
	{

	}
	~Scope_Exit() noexcept
	{
		if (active)
		{
			func();
		}
	}
	//拷贝构造/赋值
	Scope_Exit(const Scope_Exit&) = delete;
	Scope_Exit& operator=(const Scope_Exit&) = delete;
	//移动构造/赋值
	Scope_Exit(Scope_Exit&& other)noexcept : func(std::move(other.func)), active(other.active)
	{
		other.active = false;
	}
	Scope_Exit& operator=(Scope_Exit&& other) = delete;
	void dismiss() noexcept
	{
		active = false;
	}

private:
	F func;
	bool active;
};

template<typename F>
class Scope_Exit_Success
{
public:
	Scope_Exit_Success(F&& f) : func(std::forward<F>(f)), active(true),exception_count(std::uncaught_exceptions())
	{

	}
	Scope_Exit_Success(const F& f) : func(f), active(true),exception_count(std::uncaught_exceptions())
	{

	}
	~Scope_Exit_Success() noexcept
	{
		if (active && (std::uncaught_exceptions() == exception_count))
		{
			func();
		}
	}
	//拷贝构造/赋值
	Scope_Exit_Success(const Scope_Exit_Success&) = delete;
	Scope_Exit_Success& operator=(const Scope_Exit_Success&) = delete;
	//移动构造/赋值
	Scope_Exit_Success(Scope_Exit_Success&& other)noexcept : func(std::move(other.func)), active(other.active), exception_count(other.exception_count)
	{
		other.active = false;
	}
	Scope_Exit_Success& operator=(Scope_Exit_Success&& other) = delete;
		void dismiss() noexcept
	{
		active = false;
	}

private:
	F func;
	bool active;
	size_t exception_count;
};


template<typename F>
class Scope_Exit_Fail
{
public:
	Scope_Exit_Fail(F&& f) : func(std::forward<F>(f)), active(true), exception_count(std::uncaught_exceptions())
	{

	}
	Scope_Exit_Fail(const F& f) : func(f), active(true), exception_count(std::uncaught_exceptions())
	{

	}
	~Scope_Exit_Fail() noexcept
	{
		if (active && (std::uncaught_exceptions() > exception_count))
		{
			func();
		}
	}
	//拷贝构造/赋值
	Scope_Exit_Fail(const Scope_Exit_Fail&) = delete;
	Scope_Exit_Fail& operator=(const Scope_Exit_Fail&) = delete;
	//移动构造/赋值
	Scope_Exit_Fail(Scope_Exit_Fail&& other)noexcept : func(std::move(other.func)), active(other.active), exception_count(other.exception_count)
	{
		other.active = false;
	}
	Scope_Exit_Fail& operator=(Scope_Exit_Fail&& other) = delete;
		void dismiss() noexcept
	{
		active = false;
	}

private:
	F func;
	bool active;
	size_t exception_count;
};


template<typename F>
auto make_scope_exit(F&& f)
{
	return Scope_Exit<std::decay_t<F>>(std::forward<F>(f));
}

template<typename F>
auto make_scope_success(F&& f)
{
	return Scope_Exit_Success<std::decay_t<F>>(std::forward<F>(f));
}

template<typename F>
auto make_scope_fail(F&& f)
{
	return Scope_Exit_Fail<std::decay_t<F>>(std::forward<F>(f));
}