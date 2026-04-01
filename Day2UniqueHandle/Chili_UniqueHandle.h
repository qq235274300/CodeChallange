#pragma once
#include <utility>
namespace Chili
{
	template<typename Handle, Handle InvalidVlaue, typename Deleter>
	class unique_handle
	{
	public:
		unique_handle()noexcept : handle(InvalidVlaue), deleter()
		{
			
		}
		unique_handle(Handle h, Deleter del = Deleter())noexcept : handle(h), deleter(std::move(del))
		{
			
		}
		~unique_handle()noexcept
		{
			if (valid())
			{
				deleter(handle);
			}
		}


		unique_handle(const unique_handle&) = delete;
		unique_handle& operator=(const unique_handle&) = delete;
		//移动构造
		unique_handle(unique_handle&& other)noexcept : handle(other.handle),deleter(std::move(other.deleter))
		{
			other.handle = InvalidVlaue;
		}
		unique_handle& operator=(unique_handle&& other)noexcept
		{
			if (this != &other)
			{
				reset();
				handle = other.handle;
				deleter=std::move(other.deleter);
				other.handle = InvalidVlaue;
			}
			return *this;
		}

		void reset(Handle newhandle = InvalidVlaue)
		{
			if (valid())
			{
				deleter(handle);
			}
			handle = newhandle;
		}

		Handle release() noexcept
		{
			//将所有权交出去 但是不释放资源
			Handle old = handle;
			handle = InvalidVlaue;
			return old;
		}
		Handle get() const noexcept
		{
			return handle;
		}
		explicit operator  bool() const noexcept
		{
			return valid();
		}
		bool valid() const noexcept
		{
			return handle != InvalidVlaue;
		}

	private:
		Handle handle;
		Deleter deleter;
	};
	
}