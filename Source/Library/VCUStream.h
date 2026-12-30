#pragma once

#include <functional>
#include <iostream>
#include <ostream>
#include <streambuf>
#include <string_view>
#include <utility>

namespace cha
{
	class FunctionStreamBuf : public std::streambuf
	{
	  public:
		using Sink = std::function<void(std::string_view)>;

		explicit FunctionStreamBuf(
		    Sink sink) :
		    sink_(std::move(sink))
		{
		}

	  protected:
		int_type overflow(
		    int_type ch) override
		{
			if (traits_type::eq_int_type(ch, traits_type::eof()))
			{
				return traits_type::not_eof(ch);
			}
			if (sink_)
			{
				const char c = traits_type::to_char_type(ch);
				sink_(std::string_view{ &c, 1 });
			}
			return ch;
		}

		std::streamsize xsputn(
		    const char_type* s,
		    std::streamsize count) override
		{
			if (count <= 0)
			{
				return 0;
			}
			if (sink_)
			{
				sink_(std::string_view{ s, static_cast<std::size_t>(count) });
			}
			return count;
		}

	  private:
		Sink sink_;
	};

	class FunctionOStream : public std::ostream
	{
	  public:
		explicit FunctionOStream(
		    FunctionStreamBuf::Sink sink) :
		    std::ostream(&buf_),
		    buf_(std::move(sink))
		{
		}

	  private:
		FunctionStreamBuf buf_;
	};
}  // namespace cha

#define VCU_STREAM()            \
	FunctionOStream             \
	{                           \
		[](std::string_view sv) \
		{                       \
			VCU_LOG(sv);        \
		}                       \
	}\
