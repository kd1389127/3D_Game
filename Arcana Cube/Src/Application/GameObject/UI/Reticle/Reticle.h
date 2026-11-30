#pragma once

class Player;
class WandPickup;

class Reticle : public KdGameObject
{
public:

	Reticle() {}
	~Reticle()			override {}

	void Init()			override;
	void Update()		override;
	void DrawSprite()	override;

	// 削除モード中かどうかを見るためにPlayerへの参照を持たせる
	void SetTarget(const std::shared_ptr<Player>& player) { m_wpPlayer = player; }

	// Eキーの案内を出すステージか(GameSceneから渡す。Map2だけtrue)
	void SetShowHint(bool show) { m_showHint = show; }

	// 杖を持っているか(GameSceneから渡す。チュートリアルで杖を取るまでfalse)
	void SetHasWand(bool hasWand) { m_hasWand = hasWand; }

	// 台座の杖(チュートリアルだけ。レティクルを合わせた時に、左クリックの案内を出す)
	void SetWandPickup(const std::shared_ptr<WandPickup>& pickup) { m_wpPickup = pickup; }

private:

	void StartShake();

	KdTexture m_texNormal;			// 通常時(青)
	KdTexture m_texDelete;			// 削除モード中(赤)
	KdTexture m_texGrab;			// ギミックブロックを運んでいる、または狙っている時(緑)
	KdTexture m_texNone;			// 杖を持っていない時

	KdTexture m_texHintGrab;		// Eキーの案内(持ち上げる)
	KdTexture m_texHintRelease;		// Eキーの案内(置く)
	KdTexture m_texHintPickup;		// 左クリックの案内(取る)

	// Eキーの案内の位置と大きさ(Yは数字を大きくマイナスにするほど下がる)
	static constexpr float kHintY = -100.0f;
	static constexpr float kHintGrabW = 167.0f;
	static constexpr float kHintReleaseW = 109.0f;
	static constexpr float kHintH = 41.0f;
	bool m_showHint = false;
	bool m_hasWand  = true;

	// 杖の案内(左クリックで取る)。最初に見る所なので、他の案内より大きくする
	static constexpr float kHintPickupY = -80.0f;	// 数字を大きくマイナスにするほど下がる
	static constexpr float kHintPickupW = 176.0f;
	static constexpr float kHintPickupH = 67.0f;

	std::weak_ptr<Player>	  m_wpPlayer;
	std::weak_ptr<WandPickup> m_wpPickup;

	// 魔力切れ演出用
	int m_lastSeenFailId = 0;
	bool m_isShaking	 = false;
	int m_shakeFrame	 = 0;
	int m_shakeDuration  = 12;
	Math::Vector2 m_shakeOffset = Math::Vector2::Zero;
	float m_shakeScale   = 1.0f;

	int m_lastSeenDropBlockedId = 0;	// 前回見た「離せなかった回数」
};
