/*
   - KR_Global.cpp - (C++)
*/
#include "KR_Global.h"

//KrLib–¼‘O‹óŠÔ.
namespace KR
{
	//Šp“x‚ğƒxƒNƒgƒ‹‚É•ÏŠ·.
	DBL_XY ANGLE::Vector() const {
		return { cos(_rad(deg)), sin(_rad(deg)) };
	}

	//Šp“x‚ğ0`360‚É³‹K‰».
	ANGLE ANGLE::Fix360() const {
		//‡@ -360`360 ‚É‚·‚é.
		//‡A    0`720 ‚É‚µ‚Ä360‚Å—]‚èZ.
		return ANGLE(fmod(fmod(deg, 360.0) + 360, 360.0));
	}

	//Šp“x‚Ì·(-180`+180)‚ğŒvZ.
	double ANGLE::Diff(ANGLE target) const {
		return ANGLE(target - deg + 180).Fix360() - 180.0;
	}
}