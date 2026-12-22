/*
   - KR_Global.h - (DxLib)
   ver.2026/12/22

   KrLib全体で使う汎用プログラム。
*/
#pragma once

//このヘッダが定義されているか判別する用.
#define DEF_KR_DX_GLOBAL

//C++用のグローバルを導入.
#if !defined DEF_KR_CPP_GLOBAL
  #include "../KrLib_cpp/KR_Global.h"
#endif
//DxLibを導入.
#include "DxLib.h"

//KrLib名前空間.
namespace KR
{
	constexpr int NONE_HANDLE = -1; //ハンドルなし.

	//アンカー(基準点)
	enum class Anchor
	{
		LU, U,   RU, //[例] Anchor::LU = 左上(Left Up)
		L,  Mid, R,
		LD, D,   RD,
	};

	//有効にする入力の軸.
	enum class InputAxis 
	{
		Horizontal	= 1 << 0,	//水平(左右)
		Vertical	= 1 << 1,	//垂直(上下)
		All			= Horizontal | Vertical
	};
	template<> struct IsFlagEnum<InputAxis> : std::true_type {};

	//移動キー.
	enum class MoveKey 
	{
		WASD	= 1 << 0,	//WASDキー.
		Arrow	= 1 << 1,	//矢印キー.
		All		= WASD | Arrow
	};
	template<> struct IsFlagEnum<MoveKey> : std::true_type {};

	//カラーID(基本15色+拡張16色対応)
	enum class ColorID
	{
		//--- 基本色 ---
		Red,			//赤.
		Orange,			//橙.
		Yellow,			//黄.
		Lime,			//黄緑.
		Green,			//緑.
		SpringGreen,	//青みがかった明るい緑.
		SkyBlue,		//空色.
		Cyan,			//水色(シアン).
		Blue,			//青.
		Purple,			//青紫.
		Pink,			//ピンク(赤紫寄り).
		Magenta,		//赤紫.
		White,			//白.
		Gray,			//灰色.
		Black,			//黒.

		//--- 拡張色 ---
		Gold,			//深みのある金色.
		Silver,			//銀色.
		Platinum,		//青みがかった明るい銀白色.
		DarkGray,		//濃い灰色.
		Copper,			//銅色(赤みの強い茶橙).
		Brown,			//茶色.
		Beige,			//肌色(薄いピーチ).
		Olive,			//暗い黄緑(オリーブ色).
		DarkGreen,		//深い緑.
		Mint,			//淡い緑(ミント).
		Teal,			//暗い青緑.
		Turquoise,		//明るい青緑(ターコイズ).
		SteelBlue,		//くすんだ青(鋼色).
		Navy,			//濃い紺色.
		Lavender,		//淡い青紫(ラベンダー).
		Plum,			//くすんだ赤紫(プラム).
	};

	//色データ.
	class MY_COLOR
	{
	private:
		COLOR_U8 color;

	public:
		//コンストラクタ.
		MY_COLOR();
		MY_COLOR(int _r, int _g, int _b);
		MY_COLOR(int _r, int _g, int _b, int _a);
		MY_COLOR(UINT _colorCode);
		MY_COLOR(ColorID id);
		//get.
		COLOR_U8 GetColorU8()   const;
		UINT     GetColorCode() const;

		//線形補間.
		static MY_COLOR Lerp(const MY_COLOR& from, const MY_COLOR& to, double rate = 0);

		//代入演算子.
		void operator=(const COLOR_U8& rgba);
		void operator=(UINT colorCode);
		void operator=(ColorID id);
		//比較演算子.
		bool operator==(ColorID id) const;
	};

	/*
	   ===== 図形用の型 =====

	   for文で回した時に、変えたい値はメンバにする.
	   共通でもいいものは描画関数の引数でもいい.
	*/

	//円データ.
	struct Circle
	{
		DBL_XY   pos;    //座標.
		float    r;      //半径.
		MY_COLOR color;  //色.
		float    thick;  //線の太さ.

		//コンストラクタ.
		Circle();
		Circle(DBL_XY _pos, float _r, MY_COLOR _color, float _thick);
		//描画.
		void Draw(Anchor anc = Anchor::Mid, bool isFill = true, bool isAnti = false, bool isCameraDisp = true) const;
	};

	//四角形データ.
	struct Box
	{
		DBL_XY   pos;    //座標.
		DBL_XY   size;   //サイズ.
		MY_COLOR color;  //色.
		float    thick;  //線の太さ.

		//コンストラクタ.
		Box();
		Box(DBL_XY _pos, DBL_XY _size, MY_COLOR _color, float _thick);
		//描画.
		void Draw(Anchor anc = Anchor::Mid, bool isFill = true, bool isAnti = false, bool isCameraDisp = true) const;
	};

	//三角形データ.
	struct Triangle
	{
		DBL_XY   pos[3]; //3点の座標.
		MY_COLOR color;  //色.
		float    thick;  //線の太さ.

		//コンストラクタ.
		Triangle();
		Triangle(DBL_XY _pos1, DBL_XY _pos2, DBL_XY _pos3, MY_COLOR _color, float _thick);
		//描画.
		void Draw(bool isFill = true, bool isAnti = false, bool isCameraDisp = true) const;
	};

	//線データ.
	struct Line
	{
		DBL_XY   stPos;  //始点座標.
		DBL_XY   edPos;  //終点座標.
		MY_COLOR color;  //色.
		float    thick;  //線の太さ.

		//コンストラクタ.
		Line();
		Line(DBL_XY _stPos, DBL_XY _edPos, MY_COLOR _color, float _thick);
		//描画.
		void Draw(bool isAnti = false, bool isCameraDisp = true) const;
	};

	//扇形データ.
	struct Pie
	{
		DBL_XY   pos;    //中心座標.
		double   r;      //半径.
		ANGLE    stAng;  //開始角度.
		ANGLE    arcAng; //弧の角度.
		MY_COLOR color;  //色.
		float    thick;  //線の太さ.

		//コンストラクタ.
		Pie();
		Pie(DBL_XY _pos, double _r, ANGLE _stAng, ANGLE _arcAng, MY_COLOR _color, float _thick);
		//描画.
		void Draw(bool isAnti = false, bool isCameraDisp = true) const;
	};

	//ベジエ曲線.
	struct BezierLine
	{
		DBL_XY   stPos;      //始点座標    (start pos)
		DBL_XY   edPos;      //終点座標    (end   pos)
		DBL_XY   stContrPos; //始点側制御点(start control pos)
		DBL_XY   edContrPos; //終点側制御点(end   control pos)
		MY_COLOR color;      //色.
		float    thick;      //線の太さ.

		//コンストラクタ.
		BezierLine();
		BezierLine(DBL_XY _stPos, DBL_XY _edPos, DBL_XY _stContrPos, DBL_XY _edContrPos, MY_COLOR _color, float _thick);
		//描画.
		void Draw(bool isDot, bool isAnti = false, bool isCameraDisp = true) const;
	};

	//スプライン曲線.
	struct Spline
	{
		vector<DBL_XY> points; //制御点(可変)
		MY_COLOR       color;  //色.
		float          thick;  //線の太さ.

		//コンストラクタ.
		Spline();
		Spline(const vector<DBL_XY>& _points, MY_COLOR _color, float _thick);
		//描画.
		void Draw(int degree, bool isDot, bool isAnti = false, bool isCameraDisp = true) const;
	};

	//ポリゴン.
	struct Polygon
	{
		DBL_XY         pos;    //座標(基準点)
		vector<DBL_XY> points; //頂点(相対座標)
		MY_COLOR       color;  //色.
		float          thick;  //線の太さ.

		//コンストラクタ.
		Polygon();
		Polygon(DBL_XY _pos, const vector<DBL_XY>& _points, MY_COLOR _color, float _thick);
		//描画.
		void Draw(bool isSurround = false, bool isAnti = false, bool isCameraDisp = true) const;
	};
}