/*
   - KR_FlagEnum.h - (C++)
   ver.2026/12/10

   列挙体フラグ機能。
*/
#pragma once
//[include] KR_Global.
#if !defined DEF_KR_CPP_GLOBAL
  #include "KR_Global.h"
#endif

//KrLib名前空間.
namespace KR
{
	//フラグ用の列挙型の印. 対象の列挙型ごとに true_type で特殊化する.
	template<typename E> struct IsFlagEnum : std::false_type {};

	//列挙型をフラグ用として登録する. namespace KR の中で使う.
	#define _flag_enum(E) template<> struct IsFlagEnum<E> : std::true_type {}

	//列挙型のビットフラグをまとめて扱うクラス.
	template<typename E>
	class Flags
	{
	private:
		using U = std::underlying_type_t<E>;
		U bits;

		//内部用コンストラクタ.
		constexpr explicit Flags(U _bits) : bits(_bits) {}

	public:
		//コンストラクタ.
		constexpr Flags() : bits(0) {}
		constexpr Flags(E _e) : bits(static_cast<U>(_e)) {} //暗黙変換で引数に直接渡せる.

		//指定フラグがすべて立っているか.
		constexpr bool Has(E _e) const {
			return (bits & static_cast<U>(_e)) == static_cast<U>(_e);
		}
		//合成.
		constexpr Flags operator|(Flags _o) const {
			return Flags(static_cast<U>(bits | _o.bits));
		}
		//列挙型が左側の合成(E | Flags).
		friend constexpr Flags operator|(E _e, Flags _f) { return Flags(_e) | _f; }
		//一致判定.
		constexpr bool operator==(const Flags&) const = default;
	};

	//列挙型同士の合成(IsFlagEnumを特殊化した型だけ).
	template<typename E, std::enable_if_t<IsFlagEnum<E>::value, int> = 0>
	constexpr Flags<E> operator|(E a, E b) {
		return Flags<E>(a) | Flags<E>(b);
	}
}