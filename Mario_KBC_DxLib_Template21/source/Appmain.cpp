#include "DxLib.h"
#include "Input/InputManager.h"
#include "Scene/SceneManager.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	// ウインドウモードで起動
	ChangeWindowMode(TRUE);
	// 画面サイズの設定
	SetGraphMode(1024, 768, 32);

	// 垂直同期を無効にし、自前のタイマーで正確に60FPS制御する
	SetWaitVSyncFlag(FALSE);

	// Dxライブラリの初期化処理
	if (DxLib_Init() == -1)
	{
		return -1;
	}

	// 裏画面からウインドウを表示する
	SetDrawScreen(DX_SCREEN_BACK);

	SceneManager scenemanagaer;

	// 高精度タイマーで1フレーム前の時刻（マイクロ秒）を取得
	LONGLONG prev_time = GetNowHiPerformanceCount();
	const LONGLONG target_frame_time = 1000000 / 60; // 1フレームあたりの理想時間（16,666マイクロ秒 = 60FPS）

	while (ProcessMessage() != -1)
	{
		LONGLONG now_time = GetNowHiPerformanceCount();
		LONGLONG elapsed = now_time - prev_time;

		// 1/60秒（約16.6ms）経つまで待機して60FPSに固定する
		if (elapsed < target_frame_time)
		{
			// 残り時間が2ms以上あるときだけSleepしてCPU負荷を下げる
			if (target_frame_time - elapsed > 2000)
			{
				Sleep(1);
			}
			continue;
		}

		// 実際の経過時間（秒）を算出
		float delta_second = static_cast<float>(elapsed) / 1000000.0f;
		if (delta_second > 0.05f)
		{
			delta_second = 0.05f;
		}
		prev_time = now_time;

		InputManager::Update();

		// ★全体のゲームスピード倍率（1.3f 〜 1.5f くらいでお好みのテンポに調整）
		const float game_speed = 2.0f;
		scenemanagaer.Update(delta_second * game_speed);

		// 画面の初期化
		ClearDrawScreen();

		scenemanagaer.Draw();

		// 裏画面を表画面にする
		ScreenFlip();
	}

	// Dxライブラリの終了処理
	DxLib_End();
	return 0;
}