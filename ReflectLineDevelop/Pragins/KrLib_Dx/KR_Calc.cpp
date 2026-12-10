/*
   - KR_Calc.cpp - (DxLib)
*/
#include "KR_Calc.h"

//[include] ".cpp"ファイルでのみ使うもの.
#include "../KrLib_cpp/KR_Calc.h"

//KrLib名前空間.
namespace KR
{
	//計算用の関数群.
	namespace Calc
	{
		//当たり判定(円と点)
		bool HitCir(const Circle& cir, DBL_XY pos) {

			//距離差.
			const double dx = pos.x - cir.pos.x;
			const double dy = pos.y - cir.pos.y;
			//半径以下ならhit(√を削減するために2乗して計算)
			return pow(dx, 2) + pow(dy, 2) <= pow(cir.r, 2);
		}

		//当たり判定(四角形と点)
		bool HitBox(const Box& box, DBL_XY pos) {

			//中心から端までの距離(サイズの半分)
			const double halfW = box.size.x / 2;
			const double halfH = box.size.y / 2;

			//四角形の範囲内ならhit.
			return
				pos.x >= box.pos.x - halfW && pos.x <= box.pos.x + halfW &&
				pos.y >= box.pos.y - halfH && pos.y <= box.pos.y + halfH;
		}

		//当たり判定(扇形と点)
		bool HitPie(const Pie& pie, DBL_XY pos) {

			//扇形の中心からの距離.
			const double distLen = (pos - pie.pos).Dist();
			//扇形の中心からの角度.
			const double ang     = (pos - pie.pos).Angle();
			//扇形の中心角.
			const double centerAng = pie.stAng + pie.arcAng / 2;
			//角度差(1.0～-1.0の範囲, 距離差が少ないほど1.0に近づく)
			const double distAng = cos(_rad(centerAng - ang));

			//hit条件.
			if (distLen <= pie.r &&						//条件1: 扇形の半径内に入っている.
				distAng >= cos(_rad(pie.arcAng / 2))    //条件2: 扇形の角度の範囲に入っている.
			) {
				return true;
			}
			return false;
		}

		//当たり判定(円と円)
		bool HitCirCir(const Circle& cir1, const Circle& cir2) {

			//距離差.
			const double dx = cir1.pos.x - cir2.pos.x;
			const double dy = cir1.pos.y - cir2.pos.y;
			//距離が半径の合計以下ならhit(√を削減するために2乗して計算)
			return pow(dx, 2) + pow(dy, 2) <= pow(cir1.r + cir2.r, 2);
		}

		//当たり判定(四角と四角)
		bool HitBoxBox(const Box& box1, const Box& box2) {

			//中央基準座標での判定.
			return
				fabs(box1.pos.x - box2.pos.x) <= (box1.size.x + box2.size.x) / 2 &&
				fabs(box1.pos.y - box2.pos.y) <= (box1.size.y + box2.size.y) / 2;
		}

		//当たり判定(四角と円)
		//任意で引数から当たった面を受け取れる.
		bool HitBoxCir(const Box& box, const Circle& cir, Flags<Surface>* surface) {

			DBL_XY nearest = cir.pos;

			//円の中心から一番近い四角形の点を求める.
			NumLimRange(&nearest.x, box.pos.x - box.size.x/2, box.pos.x + box.size.x/2);
			NumLimRange(&nearest.y, box.pos.y - box.size.y/2, box.pos.y + box.size.y/2);
			//円の中心との座標差.
			const DBL_XY dist = nearest - cir.pos;

			//当たったかどうか(距離が半径以下ならhit)
			if (dist.Dist() <= cir.r) {
				//当たった方向を返す.
				if (abs(dist.x) > abs(dist.y)) {
					_param_ret_ptr(surface, Surface::Horizontal); //左右面.
				}
				else {
					_param_ret_ptr(surface, Surface::Vertical);   //上下面.
				}
				return true;
			}
			else {
				_param_ret_ptr(surface, Surface::None); //当たってない.
				return false;
			}
		}

		//当たり判定(線と円)
		bool HitLineCir(const Line& line, const Circle& cir, DBL_XY* nearestPos) {

			//線の長さが0なら計算しない.
			if ((line.stPos - line.edPos).Dist() == 0) {
				return false;
			}

			//線の始点→終点.
			const DBL_XY v1 = line.edPos - line.stPos;
			//線の終点→始点.
			const DBL_XY v2 = line.stPos - line.edPos;
			//線の始点→円.
			const DBL_XY v3 = cir.pos - line.stPos;
			//線の終点→円.
			const DBL_XY v4 = cir.pos - line.edPos;

			//[外積] 線から円の距離を計算.
			const double dist = abs(Calc::CrossProduct(v1.Normalize(), v3));
			//[内積] 線と円の角度差を計算.
			const double ang1 = Calc::DotProduct(v1, v3);
			const double ang2 = Calc::DotProduct(v2, v4);

			//最近傍点の計算.
			if (nearestPos) {
				//線の始点～最近傍点 の距離を求める.
				double distNear = Calc::DotProduct(v3, v1.Normalize());
				//線の範囲外にはしない.
				NumLimRange(&distNear, 0.0, v1.Dist());
				//最近傍点の座標を返す.
				*nearestPos = line.stPos + v1.Normalize() * distNear;
			}

			//当たり判定.
			if (
				(dist <= cir.r && ang1 >= 0 && ang2 >= 0) || //線と円の距離が円の半径以下 & 線と円の角度差が2つとも鋭角.
				v3.Dist() <= cir.r ||						 //端点が円の中にある.
				v4.Dist() <= cir.r							 //端点が円の中にある.
			) {
				return true; //当たった.
			}
			return false; //当たってない.
		}
		
		static double Cross(DBL_XY a, DBL_XY b, DBL_XY p)
		{
			return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
		}
		static bool OnSegment(DBL_XY a, DBL_XY b, DBL_XY p)
		{
			return
				min(a.x, b.x) <= p.x && p.x <= max(a.x, b.x) &&
				min(a.y, b.y) <= p.y && p.y <= max(a.y, b.y);
		}
		//当たり判定(線と線)
		bool HitLineLine(const Line& line1, const Line& line2) {

			const double s1 = Cross(line1.stPos, line1.edPos, line2.stPos);
			const double s2 = Cross(line1.stPos, line1.edPos, line2.edPos);
			const double s3 = Cross(line2.stPos, line2.edPos, line1.stPos);
			const double s4 = Cross(line2.stPos, line2.edPos, line1.edPos);

			//通常の交差.
			if ((s1 * s2 < 0) && (s3 * s4 < 0)) {
				return true;
			}

			//線上にある場合.
			if (s1 == 0 && OnSegment(line1.stPos, line1.edPos, line2.stPos)) { return true; }
			if (s2 == 0 && OnSegment(line1.stPos, line1.edPos, line2.edPos)) { return true; }
			if (s3 == 0 && OnSegment(line2.stPos, line2.edPos, line1.stPos)) { return true; }
			if (s4 == 0 && OnSegment(line2.stPos, line2.edPos, line1.edPos)) { return true; }

			return false;
		}

		//前方宣言(.cpp内でのみ使うため)
		vector<double> CreateOpenUniformKnots(int controlCount, int degree);
		double         BSplineBasis          (int i, int degree, double t, const vector<double>& knots);

		//ベジエ曲線から一点を取得.
		DBL_XY BezierPoint(const BezierLine& bLine, double time) {

			double x = 
				      (1 - time) * (1 - time) * (1 - time) * bLine.stPos.x 
				+ 3 * (1 - time) * (1 - time) *      time  * bLine.stContrPos.x
				+ 3 * (1 - time) *      time  *      time  * bLine.edContrPos.x 
				+          time  *      time  *      time  * bLine.edPos.x;
			double y = 
				      (1 - time) * (1 - time) * (1 - time) * bLine.stPos.y
				+ 3 * (1 - time) * (1 - time) *      time  * bLine.stContrPos.y
				+ 3 * (1 - time) *      time  *      time  * bLine.edContrPos.y
				+          time  *      time  *      time  * bLine.edPos.y;

			return { x, y };
		}
		//スプライン曲線から一点を取得.
		DBL_XY SplinePoint(const Spline& spline, int degree, double time)
		{
			const int  count = _int(spline.points.size());
			const auto knots = CreateOpenUniformKnots(count, degree);

			//timeが0.0(始点)以前なら.
			if (time <= 0.0) {
				return spline.points.front(); //始点の座標.
			}
			//timeが1.0(終点)以降なら.
			if (time >= 1.0) {
				return spline.points.back();  //終点の座標.
			}

			DBL_XY p{ 0, 0 };

			for (int j = 0; j < count; j++) {
				double b = BSplineBasis(j, degree, time, knots);
				p.x += b * spline.points[j].x;
				p.y += b * spline.points[j].y;
			}
			return p;
		}
		//Knots生成.
		vector<double> CreateOpenUniformKnots(int controlCount, int degree)
		{
			//TODO: 整理する.
			const int knotCount = controlCount + degree + 1;
			vector<double> knots(knotCount);

			for (int i = 0; i < knotCount; i++) {
				if (i <= degree) {
					knots[i] = 0.0f;
				}
				else if (i >= controlCount) {
					knots[i] = 1.0f;
				}
				else {
					knots[i] =
						(double)(i - degree) /
						(double)(controlCount - degree);
				}
			}
			return knots;
		}
		//Bスプライン基底関数.
		double BSplineBasis(int i, int degree, double t, const vector<double>& knots)
		{
			//TODO: 整理する.
			//0次.
			if (degree == 0) {
				return (knots[i] <= t && t < knots[i + 1]) ? 1.0f : 0.0f;
			}

			double left = 0.0;
			double right = 0.0;

			const double denom1 = knots[i + degree] - knots[i];
			const double denom2 = knots[i + degree + 1] - knots[i + 1];

			if (denom1 > 0.0f) {
				left = (t - knots[i]) / denom1
					* BSplineBasis(i, degree - 1, t, knots);
			}
			if (denom2 > 0.0f) {
				right = (knots[i + degree + 1] - t) / denom2
					* BSplineBasis(i + 1, degree - 1, t, knots);
			}

			return left + right;
		}
	}
}