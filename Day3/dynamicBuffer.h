#pragma once
#include <vector>
#include <cassert>
namespace Chili
{
	template<typename T>
	class ringbuffer
	{
	public:
		explicit ringbuffer(size_t capacity) : buffers(capacity), head(0), currentCount(0)
		{
			assert(capacity > 0);
		}
		
		size_t capacity()const noexcept
		{
			return buffers.size();
		}
		size_t size() const noexcept
		{
			return currentCount;
		}

		size_t count() const noexcept
		{
			return currentCount;
		}

		bool full() const noexcept
		{
			return (currentCount >= capacity());
		}

		bool empty()const noexcept
		{
			return currentCount == 0;
		}

		T& front()
		{
			assert(!empty());
			return buffers[head];
		}

		const T& front()const 
		{
			assert(!empty());
			return buffers[head];
		}

		void pop()
		{
			assert(!empty());
			head = nextIndex(head);
			--currentCount;
		}

		void push(const T& value)
		{
			if (full())
			{
				buffers[getPhysicalIndex(currentCount)] = value;
				head = nextIndex(head);
			}
			else
			{
				buffers[getPhysicalIndex(currentCount)] = value;
				++currentCount;
			}
		}

		void push(T&& value)
		{
			if (full())
			{
				buffers[getPhysicalIndex(currentCount)] = std::move(value);
				head = nextIndex(head);
			}
			else
			{
				buffers[getPhysicalIndex(currentCount)] = std::move(value);
				++currentCount;
			}
		}

		T& latest()
		{
			assert(!empty());
			return buffers[getlatestIndex()];
		}

		const T& latest()const
		{
			assert(!empty());
			return buffers[getlatestIndex()];
		}

	private:
		size_t nextIndex(size_t index)const noexcept
		{
			return ((index + 1) % capacity());
		}

		size_t getlatestIndex()const noexcept
		{
			return getPhysicalIndex(currentCount - 1);
		}

		size_t getPhysicalIndex(size_t count)const noexcept
		{
			return (head + count) % capacity();
		}
		
	private:
		std::vector<T> buffers;
		size_t head;
		size_t currentCount;
	};
	
}