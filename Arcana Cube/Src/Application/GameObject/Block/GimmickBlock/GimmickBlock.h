#pragma once

#include "../Grabbable.h"

// スイッチ起動用の専用ブロック
// 通常ブロック(NormalBlock)と同様にグリッドに設置・持ち運びされるが、
// BlockGridManager上では種別(GimmickKey)として区別して登録される
class GimmickBlock : public KdGameObject, public IGrabbable
{
public:

	GimmickBlock() {}
	~GimmickBlock() override {}

	void Init(const Math::Vector3& pos);
	void Update()		override;
	void DrawLit()		override;

	void SetCarried(bool isCarried) override;
	bool IsCarried() const override { return m_isCarried; }
	BlockGridManager::BlockKind GetBlockKind() const override
	{
		return BlockGridManager::BlockKind::GimmickKey;
	}

	// 掴める対象として狙われる間、緑に点滅させる
	void SetGrabHighlight(bool enable) override { m_isGrabTargeted = enable; }

	// 最初に置かれた場所に戻す(奈落に落ちた時などに使う)
	void ResetToStartPos();

	// スイッチに乗っている時の「見た目の持ち上げ量」を教えてもらう(Switchが毎フレーム呼ぶ)
	void SetRideOffset(float y) { m_rideTarget = y; }

private:

	// 真下の地面の高さを探す(見つかればtrue)。落下と、置く位置の表示の両方で使う
	bool FindGroundY(const Math::Vector3& pos, float range, float& outY) const;

	// 持っている間、離したら止まる位置(置く位置の表示用)
	static constexpr float kLandSearchRange = 200.0f;	// 探す深さ。これより深い穴は「落ちる」扱いで表示しない
	
	// 置く位置の表示は、本体より少しだけ小さく描く
	// (同じ大きさだと重なった面がチラつく。小さければ重なる所は本体の裏に隠れる)
	static constexpr float kGhostScale = 0.97f;
	
	bool  m_hasLanding = false;							// 止まる位置が見つかったか
	float m_landingY = 0.0f;							// その時のブロックの中心の高さ

	std::shared_ptr<KdModelWork> m_spModel = nullptr;

	bool m_isCarried      = false;
	bool m_isGrabTargeted = false;
	int  m_blinkTimer = 0;
	int  m_bobTimer   = 0;						// 持ってから何フレーム経ったか(浮く動きに使う)

	float m_fallSpeed = 0.0f;
	Math::Vector3 m_startPos = Math::Vector3::Zero;

	float m_rideTarget = 0.0f;   // スイッチが決める「持ち上げたい量」
	float m_rideCurrent = 0.0f;  // 今、描画に使っている量(目標へ少しずつ近づく)

	// 持っている間の、ふわふわ浮く動き(見た目だけ)
	static constexpr float kBobHeight  = 1.5f;	// 浮き上がる高さ(0.8 → 1.5)
	static constexpr float kBobSpeed   = 0.06f;	// 浮く速さ

	// 置く位置の表示は、本体が着地点に近いほど薄くして、浮く動きでの帯の見え方を隠す
	static constexpr float kGhostFadeEnd   = kBobHeight;	// これ以下で消す(浮く高さの分)
	static constexpr float kGhostFadeRange = 2.5f;			// 距離に応じて濃くなる幅
	static constexpr float kGhostMaxAlpha  = 0.35f;			// 通常の濃さ

};