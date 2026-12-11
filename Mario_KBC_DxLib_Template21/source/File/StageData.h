#pragma once

#include "../Utility/Math/Vector2.h"
#include <unordered_map>
#include <vector>

/// <summary>
/// パネルの情報
/// </summary>
enum class ePanelID : unsigned char
{
	eNone,//何もなし
	eWall,//壁と床
	eBranch,
	eGate,
	eBlock,//ブロック
	eHardBlock,//固いブロック
	ekaraBlock,//空ブロック
	eHiddenBlock,//隠しブロック
	eHatena,//ハテナブロック
	eDokan_a,//土管　左上
	eDokan_b,//土管　右上
	eDokan_c,//土管　左下
	eDokan_d,//土管　右下
	ePole,//ゴールポール
	eFlag,//ゴール旗
	eFort,//お城
	ePoleTop,//ゴールポールのてっぺん
	eCoin,//コイン
	eUnderWall,//地下の壁や床
	eUnderBlock,//地下のブロック
	eYokoDokan_up,//横向き土管入口・上
	eYokoDokan_down,//横向き土管・下
	eYokoDokan_fork_up,//横向き土管分かれ道・上
	eYokoDokan_fork_down,//横向き土管分かれ道・下
	ePipe_up,//横向き土管パイプ・上
	ePipe_down,//横向き土管パイプ・下
	ekara_block,
	eSky//空画像、何もない
};

/// <summary>
/// 進行方向の指定
/// </summary>
enum class eAdjacentDirection : unsigned char
{
	eUp,
	eDown,
	eLeft,
	eRight,
};

/// <summary>
/// ステージデータクラス
/// </summary>
class StageData final
{
public:
	static const float CHIP_SIZE;//１ブロックの大きさ
	static const float FORT_CHIP_SIZE;//城のブロックの大きさ
	static const float STAGE_OFFSET_X;//ステージのずれている量（横）
	static const float STAGE_OFFSET_Y;//ステージのずれている量（縦）
	static const Vector2 STAGE_OFFSET;//ステージのずれている量（ベクター）

private:
	static StageData* instance;
	std::vector<std::vector<ePanelID>> data;

private:
	StageData() = default;
	StageData(const StageData&) = delete;
	StageData& operator = (StageData&) = delete;
	~StageData() = default;

public:
	static StageData* Get();//インスタンス取得
	static void Destroy();//インスタンス破棄

	void Clear();//ステージデータの初期化

public:
	//ステージデータの取得
	const std::vector<std::vector<ePanelID>>& GetAll();
	//位置情報から各進行方向のパネル情報を取得
	const std::unordered_map<eAdjacentDirection, ePanelID> GetAdjacentPanelData(const Vector2& location) const;
	//位置情報からパネル情報を取得
	const ePanelID GetPanelData(const Vector2& location) const;
	//パネル情報の登録
	void SetPanelData(ePanelID id, const Vector2& location, int mx, int my);
	//位置情報から升目情報に変換
	void ConvertToIndex(const Vector2& location, int& x, int& y) const;
	//マス番号を指定してパネル情報を変更
	void ChangePanel(int gx, int gy, ePanelID id);

private:
	void Load();//読み込み
	void Unload();//解放

};
