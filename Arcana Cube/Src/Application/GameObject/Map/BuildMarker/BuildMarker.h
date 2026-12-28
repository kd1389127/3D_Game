#pragma once
class Magicwand;

class BuildMarker : public KdGameObject
{
public:
	BuildMarker() {}
	~BuildMarker()		override {}

	void Init(const Math::Vector3& pos);

	void Update()		override;
	void DrawUnLit()	override;

	void SetMagicwand(const std::shared_ptr<Magicwand>& magicwand) { m_wpMagicwand = magicwand; }

private:
	static constexpr const char* kModelPath = "Asset/Models/Block/MagicBlock/MagicBlock.gltf";

	static constexpr float kScale		= 7.6f;			// 1マス(8)より少し小さくして、チラつきを防ぐ
	static constexpr float kBlinkSpeed  = 0.08f;		// 点滅の速さ(1フレームで進む角度)
	static constexpr float kMinAlpha    = 0.2f;			// 一番薄い時
	static constexpr float kMaxAlpha    = 0.6f;			// 一番濃い時

	std::shared_ptr<KdModelData> m_spModel = nullptr;

	std::weak_ptr<Magicwand>     m_wpMagicwand;			// プレビューの位置を聞く相手

	Math::Vector3 m_cellPos = Math::Vector3::Zero;		// 示すマスの中心
	float         m_angle   = 0.0f;						// 点滅用の角度

	bool          m_isDone  = false;					// 一度ブロックが置かれたらtrue(もう出さない)
};