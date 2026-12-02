#pragma once

#include <bit>//字节序
#include <limits>//std::numeric_limits
#include <stdint.h>//定义
#include <stddef.h>//size_t
#include <concepts>//std::integral, std::unsigned_integral
#include <utility>//std::index_sequence, std::make_index_sequence
#include <type_traits>//std::make_unsigned_t

#if defined(_MSC_VER)
#define COMPILER_MSVC 1
#define COMPILER_GCC 0
#define COMPILER_CLANG 0
#define COMPILER_NAME "MSVC"
#elif defined(__clang__)
#define COMPILER_MSVC 0
#define COMPILER_GCC 0
#define COMPILER_CLANG 1
#define COMPILER_NAME "Clang"
#elif defined(__GNUC__)
#define COMPILER_MSVC 0
#define COMPILER_GCC 1
#define COMPILER_CLANG 0
#define COMPILER_NAME "GCC"
#else
#define COMPILER_MSVC 0
#define COMPILER_GCC 0
#define COMPILER_CLANG 0
#define COMPILER_NAME "Unknown"
#endif

class Endian_Helper
{
	Endian_Helper(void) = delete;
	~Endian_Helper(void) = delete;
	
private:
	constexpr static bool IsLittleEndian(void) noexcept
	{
		return std::endian::native == std::endian::little;
	}

	constexpr static bool IsBigEndian(void) noexcept
	{
		return std::endian::native == std::endian::big;
	}

	template<std::unsigned_integral UT, size_t S>
	requires(S >= 1 && ((size_t)std::numeric_limits<UT>::digits % (2 * S) == 0))
	static constexpr UT LowMask = (UT)((UT)(~((UT)0)) / (UT)((UT)((UT)1 << S) + (UT)1));

	template<std::unsigned_integral UT, size_t S>
	requires(S >= 1 && ((size_t)std::numeric_limits<UT>::digits % (2 * S) == 0))
	static constexpr UT HighMask = (UT)(~LowMask<UT, S>);

public:
	template<std::integral T>
	requires(std::has_single_bit(sizeof(T)) && std::numeric_limits<uint8_t>::digits == 8)//必须是2的幂才能正确执行byteswap
		constexpr static T ByteSwapAny(T data) noexcept
	{
		//如果大小是1直接返回
		if constexpr (sizeof(T) == 1)
		{
			return data;
		}
		else
		{
			//统一到无符号类型
			using UT = std::make_unsigned_t<T>;

			//临时交换量
			UT uTmp = (UT)data;

			constexpr size_t szBytes = sizeof(T);
			constexpr size_t szExponent = std::countr_zero(szBytes);//确定数值由多少个2组成（2的指数）
			[&] <size_t... i>(std::index_sequence<i...>) -> void
			{
				((uTmp = (UT)(uTmp & LowMask<UT, (8ULL << i)>) << (8ULL << i) | (UT)(uTmp & HighMask<UT, (8ULL << i)>) >> (8ULL << i)), ...);
			}(std::make_index_sequence<szExponent>{});

			//转换回原先的类型并返回
			return (T)uTmp;
		}
	}

	static uint16_t ByteSwap16(uint16_t data) noexcept
	{
		//根据编译器切换内建指令或使用默认位移实现
#if COMPILER_MSVC
		return _byteswap_ushort(data);
#elif COMPILER_GCC || COMPILER_CLANG
		return __builtin_bswap16(data);
#else
		return ByteSwapAny(data);
#endif
	}

	static uint32_t ByteSwap32(uint32_t data) noexcept
	{
		//根据编译器切换内建指令或使用默认位移实现
#if COMPILER_MSVC
		return _byteswap_ulong(data);
#elif COMPILER_GCC || COMPILER_CLANG
		return __builtin_bswap32(data);
#else
		return ByteSwapAny(data);
#endif
	}

	static uint64_t ByteSwap64(uint64_t data) noexcept
	{
		//根据编译器切换内建指令或使用默认位移实现
#if COMPILER_MSVC
		return _byteswap_uint64(data);
#elif COMPILER_GCC || COMPILER_CLANG
		return __builtin_bswap64(data);
#else
		return ByteSwapAny(data);
#endif
	}

	template<typename T>
	requires std::integral<T>
	constexpr static T AutoByteSwap(T data) noexcept
	{
		//如果是已知大小，优先走重载，因为重载更有可能是指令集支持的高效实现
		//否则走位操作实现，效率更低但是兼容性更好
		if constexpr (sizeof(T) == sizeof(uint8_t))
		{
			return data;
		}
		else if constexpr (sizeof(T) == sizeof(uint16_t))
		{
			return (T)ByteSwap16((uint16_t)data);
		}
		else if constexpr (sizeof(T) == sizeof(uint32_t))
		{
			return (T)ByteSwap32((uint32_t)data);
		}
		else if constexpr (sizeof(T) == sizeof(uint64_t))
		{
			return (T)ByteSwap64((uint64_t)data);
		}
		else
		{
			return ByteSwapAny(data);
		}
	}

	//------------------------------------------------------//

	template<typename T>
	requires std::integral<T>
	static T NativeToBigAny(T data) noexcept
	{
		if constexpr (IsBigEndian())//当前也是big
		{
			return data;
		}

		//当前是little，little转换到big
		return AutoByteSwap(data);
	}

	template<typename T>
	requires std::integral<T>
	static T NativeToLittleAny(T data) noexcept
	{
		if constexpr (IsLittleEndian())//当前也是little
		{
			return data;
		}

		//当前是big，big转换到little
		return AutoByteSwap(data);
	}

	template<typename T>
	requires std::integral<T>
	static T BigToNativeAny(T data) noexcept
	{
		if constexpr (IsBigEndian())//当前也是big
		{
			return data;
		}

		//当前是little，big转换到little
		return AutoByteSwap(data);
	}

	template<typename T>
	requires std::integral<T>
	static T LittleToNativeAny(T data) noexcept
	{
		if constexpr (IsLittleEndian())//当前也是little
		{
			return data;
		}

		//当前是big，little转换到big
		return AutoByteSwap(data);
	}
};