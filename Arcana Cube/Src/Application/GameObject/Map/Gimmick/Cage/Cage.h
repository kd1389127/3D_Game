#pragma once

class Switch;

class Cage : public KdGameObject
{
public:

	Cage() {}
	~Cage() override {}

	void Init(const std::vector<std::shared_ptr<Switch>>& switches,
		const Math::Vector3& basePos, const Math::Vector3& scale,
		float maxHeight, float yawDeg = 90.0f);

	void Update()		override;
	void DrawLit()		override;
	
	// ブロック(中心center・半分の大きさhalf)が、檻の立っている範囲に重なるか
	bool OverlapsZone(const Math::Vector3& center, float half) const;

private:

	std::shared_ptr<KdModelWork> m_spModel = nullptr;
	std::vector<std::shared_ptr<Switch>> m_switches;

	Math::Vector3 m_basePos       = {};				// 閉じている時の位置

	float         m_maxHeight     = 0.0f;			// 開いた時に上がる高さ
	float         m_currentHeight = 0.0f;
	bool          m_wasActive     = false;			// 前のフレームで開いていたか(開閉の始まりを見つけるため)
	int           m_closeDelay    = 0;

	Math::Vector3 m_zoneMin = {};
	Math::Vector3 m_zoneMax = {};

	static constexpr float kOpenSpeed  = 0.2f;		// 開く時の1フレームの移動量(ゆったり)
	static constexpr float kCloseSpeed = 3.0f;		// 閉じる時の1フレームの移動量(すぐ閉まる)
	static constexpr float kPassHeight = 12.0f;		// 下をくぐれる高さ(身長10＋余裕2)

	// 離れてから閉まり始めるまでの待ち時間(フレーム)
	static constexpr int kCloseDelayFrames = 20;

	// 開閉の音
	static constexpr const char* kOpenSePath  = "Asset/Sounds/SE/Gimmick/CageOpen.wav";
	static constexpr const char* kCloseSePath = "Asset/Sounds/SE/Gimmick/CageClose.wav";
	static constexpr float       kSeVolume = 0.35f;
};