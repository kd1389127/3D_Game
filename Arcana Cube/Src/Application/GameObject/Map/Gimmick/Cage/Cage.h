#pragma once

class Switch;

class Cage : public KdGameObject
{
public:

	Cage() {}
	~Cage() override {}

	void Init(const std::vector<std::shared_ptr<Switch>>& switches,
		const Math::Vector3& basePos, const Math::Vector3& scale,
		float yawDeg = 90.0f);

	void Update()		override;
	void DrawLit()		override;
	
	// ブロック(中心center・半分の大きさhalf)が、檻の立っている範囲に重なるか
	bool OverlapsZone(const Math::Vector3& center, float half) const;

private:

	std::shared_ptr<KdModelWork> m_spModel = nullptr;
	std::vector<std::shared_ptr<Switch>> m_switches;

	float m_dissolve   = 0.0f;
	bool  m_wasActive  = false;
	int   m_closeDelay = 0;


	Math::Vector3 m_zoneMin = {};
	Math::Vector3 m_zoneMax = {};

	// 消える・現れるまでのフレームの数の逆数
	static constexpr float kDissolveStep = 1.0f / 25.0f;

	// この値以上まで消えたら、通れるようにする
	static constexpr float kPassDissolve = 0.9f;

	// 離れてから閉まり始めるまでの待ち時間
	static constexpr int				kCloseDelayFrames = 20;

	// 同じタイミングで複数の檻が切り替わっても、音は1回だけにするための間隔
	static constexpr unsigned long long kSameSeIntervalMs = 100;

	// 開く音・閉じる音
	static constexpr const char* kOpenSePath  = "Asset/Sounds/SE/Gimmick/CageOpen.wav";
	static constexpr const char* kCloseSePath = "Asset/Sounds/SE/Gimmick/CageClose.wav";

	// 魔力の輪郭光(小さいほど面の内側まで光る)
	static constexpr float kRimPower = 1.5f;
	
	// 魔力の脈動：1フレームで進める角度
	static constexpr float kPulseSpeed = 0.04f;

	// 脈動で一番暗くなる時の明るさの倍率
	static constexpr float kPulseMinRate = 0.2f;

	// 開閉の最中(消えかけ・現れかけ)に、光を強める倍率
	static constexpr float kOpenGlowBoost = 3.0f;

	// 脈動の角度
	float m_pulseAngle = 0.0f;	
};