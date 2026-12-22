/*
   - Player.cpp -
   プレイヤー管理.
*/
#include "Player.h"

//依存関係.
#include "GameData.h"
#include "GameManager.h"
#include "LaserManager.h"
#include "Obstacles/Obst_NormalLaser.h"
#include "Modes/Mode_Tutorial.h"
//参照.
static GameData*      gameData;
static GameManager*   gameMng;
static EffectManager* effectMng;
static TutorialMode*  tutorialMode;
//参照(KRライブラリ)
static SoundMng*      soundMng;
static InputMng*      inputMng;

// ▼*--=<[ Player ]>=--*▼ //

//移動したか.
bool Player::IsMoved() const {
	//移動距離が0より大きければtrue.
	return Calc::Dist(hit.pos, after[1].pos) > 0;
}

//初期化(一回のみ行う)
void Player::Init()
{
	//参照取得.
	gameData     = ManagerInsts::Get<GameData>();
	gameMng      = ManagerInsts::Get<GameManager>();
	effectMng    = ManagerInsts::Get<EffectManager>();
	tutorialMode = ManagerInsts::Get<TutorialMode>();
	soundMng     = ManagerInsts::Get<SoundMng>();
	inputMng     = ManagerInsts::Get<InputMng>();
	//画像取得.
	grPlayerNor        = GraphMng::Get(_T("player_nor"));
	grPlayerRef        = GraphMng::Get(_T("player_ref"));
	grPlayerGlass      = GraphMng::Get(_T("player_glass"));
	grPlayerNorLight   = GraphMng::Get(_T("player_nor_light"));
	grPlayerRefLight   = GraphMng::Get(_T("player_ref_light"));
	grPlayerGlassLight = GraphMng::Get(_T("player_glass_light"));
	grPlayerRefBarrier = GraphMng::Get(_T("player_ref_barrier"));

	isDebug = false;
}

//リセット(何回でも行う)
void Player::Reset()
{
	hit       = { App::GetWindowRect().GetMid().ToDbl() + DBL_XY(0, 200), Const::PLAYER_SIZE, {}, {}};
	mode      = PlayerMode::Normal;
	afterCntr = 1;
	active    = true;

	//初期速度.
	velocity = {0,0};
	//最後の移動方向(上方向にしておく)
	lastInputVec = {0, -1};

	// ダッシュ関連の初期化.
	tmDash    = 0;
	tmDashCooldown = 0;

	//ダッシュ関係.
	dashEndEffectTimer = 0;
	//反射成功画像.
	tmRefEffect = 0;

	//フラグリセット.
	isDash        = false;
	isDashReflect = false;

	//残像配列のリセット.
	for (int i = 0; i < _countof(after); i++) {
		after[i].pos      = hit.pos; //初期位置と同じ.
		after[i].isActive = false;
	}
}

//更新.
void Player::Update()
{
#if defined _DEBUG //Releaseでは入れない.
	//無敵モード.
	if (inputMng->IsPushKeyTime(KeyID::M) == 1) {
		isDebug = !isDebug;
	}
#endif

	//有効なら.
	if (active) {

		//画像回転.
		imgRot += (1.0 + velocity.Dist()*0.5) * gameData->speedRate;

		UpdateMove();  //プレイヤー移動.
		UpdateDash();  //ダッシュ更新.
		UpdateAfter(); //残像更新.
	}
}

//描画.
void Player::Draw()
{
#if defined _DEBUG //Releaseでは入れない.
	//無敵モード表示.
	if (isDebug) {
		DrawStr str(_T("[Debug] 無敵モード"), {Const::WINDOW_WID/2, Const::WINDOW_HEI/2+300}, Const::COLOR_PLY_DEBUG);
		str.Draw(Anchor::Mid, gameData->fonts.at("jp-size3").GetFont());
	}
#endif

	//有効なら.
	if (active) {
		//残像描画.
		DrawAfter();
		//本体描画.
		DrawPlayer();
	}
}

//ダッシュ処理.
void Player::UpdateDash()
{
	//ダッシュクールダウン減少.
	if (tmDashCooldown > 0){
		tmDashCooldown -= 1 * gameData->speedRate;
	}
	//反射成功画像の時間減少.
	if (tmRefEffect > 0){
		tmRefEffect -= 1 * gameData->speedRate;
	}

	//ダッシュ中なら.
	if (isDash)
	{
		//タイマー減少.
		tmDash -= 1 * gameData->speedRate;
		tmDashReflect -= 1 * gameData->speedRate;

		//ダッシュ時間切れ.
		if (tmDash <= 0) {
			isDash = false; //ダッシュ終了.
		}
		//ダッシュ反射時間切れ.
		if (tmDashReflect <= 0) {

			isDashReflect = false; //ダッシュ反射終了.

			if (mode == PlayerMode::DashReflect) {
				mode = PlayerMode::Normal;
			}
		}
	}
	//ダッシュしてないなら.
	else
	{
		if (tmDashCooldown <= 0)
		{
			bool dashkey = (inputMng->IsPushActionTime(_T("PlayerDash")) == 1);
			//ダッシュ開始.
			if (dashkey)
			{
				//ダッシュ音再生.
				if (auto i = soundMng->Get(_T("PlayerDash"))) {
					i->Play(false, 50); //再生.
				}

				//タイマー設定.
				tmDash         = Const::PLAYER_DASH_DURATION;
				tmDashReflect  = Const::PLAYER_DASH_REF_DURATION;
				tmDashCooldown = Const::PLAYER_DASH_COOLDOWN;

				isDash = true;

				//ダッシュ反射開始.
				if (mode == PlayerMode::Normal)
				{
					mode = PlayerMode::DashReflect;
				}

				//チュートリアルなら.
				if (gameData->stage == StageType::Tutorial) {
					tutorialMode->SetPlayerDash(true);
				}
			}
		}
	}
}

//残像更新.
void Player::UpdateAfter()
{
	afterCntr -= gameData->speedRate;

	//残像を残すタイミングになったら(基本は毎フレーム)
	if (afterCntr <= 0) {
		afterCntr = 1;

		//残像データを後ろにずらす.
		for (int i = Const::PLAYER_AFT_IMG_NUM - 1; i > 0; i--)
		{
			after[i] = after[i - 1];
		}

		//一旦無効にする.
		after[0].isActive = false;

		//ある程度移動したら.
		if (fabs(hit.pos.x - after[1].pos.x) >= 1.0 ||
			fabs(hit.pos.y - after[1].pos.y) >= 1.0
		){
			//1フレーム目の情報登録.
			after[0].pos = hit.pos;								  //プレイヤー座標.
			after[0].ang = (after[1].pos - after[0].pos).Angle(); //後ろ向き.
			after[0].isDash = isDash;						      //ダッシュ中ならダッシュエフェクトに.
			after[0].isActive = true;							  //残像を出す.
		}
	}
}

//残像描画.
void Player::DrawAfter()
{
	//残像処理.
	for (int i = 0; i < Const::PLAYER_AFT_IMG_NUM; i++)
	{
		if (!after[i].isActive) { continue; }

		if (hit.pos.x != after[i].pos.x || hit.pos.y != after[i].pos.y) {

			//アニメーション値.
			const double anim = _dbl(i) / Const::PLAYER_AFT_IMG_NUM;

			//描画.
			DrawMode::Exe(
				DrawModeID::None, DrawBlendModeID::Alpha, _int(255 * (1 - anim)),
				[&]() {
					//ダッシュエフェクト.
					if (after[i].isDash) {
						DrawAfterDash(i, anim);
					}
					//通常エフェクト.
					else {
						DrawAfterNor(i);
					}
				}
			);
		}
	}
}

//残像描画(通常時)
void Player::DrawAfterNor(int idx) {

	MY_COLOR color;

	//反射カラー.
	if (mode == PlayerMode::ItemReflect ||
		mode == PlayerMode::ItemReflectSuper
	){
		color = Const::COLOR_PLY_AFT_REF;
	}
	//通常カラー.
	else
	{
		color = Const::COLOR_PLY_AFT_NOR;
	}
	//円描画.
	Circle cir = { after[idx].pos, Const::PLAYER_SIZE, color, 1.0f };
	cir.Draw(Anchor::Mid, false, true);
}

//残像描画(ダッシュ時)
void Player::DrawAfterDash(int idx, double anim) {

	//三角形データ.
	const DBL_XY pos1 = after[idx].pos + ANGLE(after[idx].ang     ).Vector() * (30 * (1 - anim));
	const DBL_XY pos2 = after[idx].pos + ANGLE(after[idx].ang + 90).Vector() * (20 * (1 - anim));
	const DBL_XY pos3 = after[idx].pos + ANGLE(after[idx].ang - 90).Vector() * (20 * (1 - anim));

	GradLine line;
	
	//モード別.
	switch (mode)
	{
		case PlayerMode::ItemReflect:
		case PlayerMode::ItemReflectSuper:
		{
			//三角形のグラデーション線を作成.
			line.AddPoint(pos2, { 255,   0, 255, _int_r(255 * (1 - anim)) });
			line.AddPoint(pos1, { 100,   0, 100, _int_r(255 * (1 - anim)) });
			line.AddPoint(pos3, { 255,   0, 255, _int_r(255 * (1 - anim)) });
		}
		break;

		case PlayerMode::Normal:
		case PlayerMode::DashReflect:
		{
			//ダッシュ反射してたら色付き.
			if (isDashReflect) {
				//色の変化.
				MY_COLOR color = Const::ColorPlyAftRefDash(anim);
				//三角形のグラデーション線を作成.
				line.AddPoint(pos2, color);
				line.AddPoint(pos1, color);
				line.AddPoint(pos3, color);
			}
			//してなければ通常カラー.
			else {
				//三角形のグラデーション線を作成.
				line.AddPoint(pos2, { 255, 255, 255, _int_r(255 * (1 - anim)) });
				line.AddPoint(pos1, { 100, 100, 100, _int_r(255 * (1 - anim)) });
				line.AddPoint(pos3, { 255, 255, 255, _int_r(255 * (1 - anim)) });
			}
		}
		break;
	}

	//ダッシュエフェクト描画.
	line.Draw();
}

//本体描画.
void Player::DrawPlayer() {

	//透明度計算.
	const double alpha  = Calc::AnimEase(EaseType::OutQuad, tmDash / Const::PLAYER_DASH_DURATION);
	const double alpha2 = Calc::AnimWave(WaveType::CosLoop, gameMng->GetGameScene()->GetReflectModeTime() * 2);

	//使用する画像名.
	Graph* grDash   = nullptr;
	Graph* grPlayer = nullptr;

	//反射中なら.
	if (mode == PlayerMode::ItemReflect ||
		mode == PlayerMode::ItemReflectSuper
	){
		//ダッシュ中なら.
		if (isDash) {
			grDash = grPlayerRefLight;
		}
		grPlayer = grPlayerRef;
	}
	//通常時なら.
	else 
	{
		//ダッシュ中なら.
		if (isDash) {
			grDash = grPlayerNorLight;
		}
		grPlayer = grPlayerNor;
	}

	//反射成功演出の強さ(1→0)
	const double refRate = (grPlayer == grPlayerNor && tmRefEffect > 0) ? tmRefEffect / Const::PLAYER_REF_IMG_DURATION : 0.0;

	//ダッシュ時.
	if (isDash) {
		//発光画像の描画.
		const auto drawLight = [&](Graph* grLight, double rate) {
			DrawMode::Exe(
				DrawModeID::None, DrawBlendModeID::Alpha, _int(255 * alpha * rate),
				[&]() {
					grLight->DrawExtend(
						hit.pos, { Const::PLAYER_LIGHT_DRAW_SIZE, Const::PLAYER_LIGHT_DRAW_SIZE }, Anchor::Mid, true, true
					);
				}
			);
		};
		//発光(反射成功時はglassへ切り替えて, 徐々に戻す)
		drawLight(grDash, 1.0 - refRate);
		if (refRate > 0) { 
			drawLight(grPlayerGlassLight, refRate); 
		}
	}

	//反射モード時.
	if (mode == PlayerMode::ItemReflect      ||
		mode == PlayerMode::ItemReflectSuper
	){
		//反射バリア.
		DrawMode::Exe(
			DrawModeID::None, DrawBlendModeID::Alpha, _int(80 + 128 * alpha2),
			[&]() {
				grPlayerRefBarrier->DrawExtend(
					hit.pos, { Const::PLAYER_DRAW_SIZE, Const::PLAYER_DRAW_SIZE }, Anchor::Mid, true, true
				);
			}
		);
	}

	//プレイヤー本体.
	{
		grPlayer->DrawRota(
			hit.pos, Const::PLAYER_DRAW_SIZE, imgRot, { 0, 0 }, true, true
		);

		//ダッシュ反射演出.
		if (refRate > 0) {
			DrawMode::Exe(
				DrawModeID::None, DrawBlendModeID::Alpha, _int(255 * refRate),
				[&]() {
					grPlayerGlass->DrawRota(
						hit.pos, Const::PLAYER_DRAW_SIZE, imgRot, { 0, 0 }, true, true
					);
				}
			);
		}
	}

	//チュートリアル用.
	if (gameData->stage == StageType::Tutorial) {
		DrawStr str(_T("プレイヤー"), hit.pos.ToInt() + INT_XY(0, -40), 0xFFFFFF);
		str.Draw(Anchor::Mid, gameData->fonts.at("jp-size1").GetFont());
	}
}

//移動処理(斜め対応)
void Player::UpdateMove()
{
	float speed = Const::PLAYER_MOVE_SPEED;

	//目標速度.
	DBL_XY targetVel{};
	//入力操作.
	DBL_XY input = inputMng->GetKey4Dir() + inputMng->GetPadStick();
	//入力の長さは1.0まで.
	if (input.Dist() > 1.0) { input = input.Normalize(); }
	//入力があれば更新(ダッシュ用は長さ1に揃える)
	if (input.x != 0 || input.y != 0) { lastInputVec = input.Normalize(); }

	//ダッシュ中なら.
	if (isDash) {
		//段々減速.
		const double rate = Calc::AnimEase(EaseType::OutQuad, tmDash / Const::PLAYER_DASH_DURATION);
		//速度変化.
		speed *= _flt(1.0 + Const::PLAYER_DASH_SPEED * rate);
		//目標速度変更.
		targetVel = lastInputVec * speed;
	}
	else {
		//目標速度変更.
		targetVel = input * speed;
	}

	//Lerp速度.
	const double moveLerp = Const::PLAYER_MOVE_LERP_SPEED;
	//Lerpで目標速度に近づける.
	velocity.x += (targetVel.x - velocity.x) * moveLerp;
	velocity.y += (targetVel.y - velocity.y) * moveLerp;
	//誤差は無視.
	if (fabs(velocity.x) < 0.01f) { velocity.x = 0; }
	if (fabs(velocity.y) < 0.01f) { velocity.y = 0; }

	//移動.
	hit.pos += velocity * gameData->speedRate;
	//移動限界.
	Calc::FixPosInArea(&hit.pos, { Const::PLAYER_SIZE * 2,Const::PLAYER_SIZE * 2 }, { 0, 0, Const::WINDOW_WID - 1, Const::WINDOW_HEI - 1 });
}

//死亡処理.
void Player::Death() {

	//デバッグモード中は無敵.
	if (isDebug) { return; }
	//死亡済なら中断.
	if (!active) { return; }
	//無敵なら中断.
	if (isNoDeath) { return; }

	//サウンド.
	if (auto i = soundMng->Get(_T("PlayerDeath"))) {
		i->Play(false, 70); //再生.
	}
	//エフェクト.
	effectMng->SpawnEffect({
		.type = EffectType::PlayerDeath,
		.pos = hit.pos
	});

	gameMng->GameOver(); //ゲーム終了.

	isDash = false;
	tmDash = 0;
	tmDashCooldown = 0;
	tmRefEffect = 0;
	active = false;
}

//プレイヤー復活.
void Player::Revival()
{
	//位置・速度リセット.
	hit.pos = App::GetWindowRect().GetMid().ToDbl();
	velocity = { 0, 0 };
	active = true;

	//残像配列のリセット.
	for (int i = 0; i < _countof(after); i++) {
		after[i].pos = hit.pos;
		after[i].isActive = false;
	}
}

//反射スパーク生成.
void Player::SpawnEffectSpark()
{
	//何個出すか.
	const int sparkNum = 4;
	
	const double baseAng = lastInputVec.Angle();

	//反射成功画像の表示開始.
	tmRefEffect = Const::PLAYER_REF_IMG_DURATION;

	//全スパークループ.
	for (int i = 0; i < sparkNum; i++)
	{
		const ANGLE  ang   = ANGLE(baseAng + Calc::RandNum(-30, 30));	//角度抽選.
		const double speed = Calc::RandNum(4.0, 15.0);					//速度抽選.

		//エフェクト.
		effectMng->SpawnEffect({
			.type	= EffectType::PlayerDashReflect,
			.pos	= hit.pos,
			.vec	= ang.Vector(),
			.speed	= _flt(speed),
			.ang	= _flt(ang)
		});
	}

	//サウンド.
	if (auto i = soundMng->Get(_T("PlayerParry"))) {
		i->Play(false, 75);
	}
}
