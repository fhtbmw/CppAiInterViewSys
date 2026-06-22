#pragma once
#include <thread>
#include <utility>

namespace interview {
	namespace common {
	
	/*
	* @brief RAII 封装线程类
	* 
	* feature:
	* - 析构或赋值时自动join,多次调用本类生成thread时,之前的thread会join避免崩溃
	* - 接口与std::thread兼容
	*/
		class MyThread {
		public:

			MyThread()noexcept = default;

			template<typename Func, typename... Args>
			MyThread(Func&& func, Args&&... args)
				: thread_(std::forward<Func>(func), std::forward<Args>(args)...) {
			}

			MyThread(MyThread&& other)noexcept = default;
			MyThread& operator= (MyThread&& other) {
				if (thread_.joinable()) {
					thread_.join();
				}

				thread_ = std::move(other.thread_);
				return *this;
			}

			MyThread(const MyThread&) = delete;
			MyThread& operator=(const MyThread&) = delete;

			~MyThread() {
				if (thread_.joinable()) {
					thread_.join();
				}
			}

			bool joinable() const noexcept {
				return thread_.joinable();
			}

			std::thread::id get_id() const noexcept {
				return thread_.get_id();
			}

			void join() {
				thread_.join();
			}

			void detach() {
				thread_.detach();
			}

		private:

			std::thread thread_;
		};
	};
};
