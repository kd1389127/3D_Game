#include "Cage.h"
#include "../Switch/Switch.h"
#include "../../../Block/BlockGridManager.h"

static std::shared_ptr<KdSoundInstance> s_spcageSe;	// 檻の音(全Cage共通で1つ)
static ULONGLONG s_lastSeTick = 0;

void Cage::Init(const std::vector<std::shared_ptr<Switch>>& switches,
	const Math::Vector3& basePos, const Math::Vector3& scale, float yawDeg)
{
	m_switches = switches;

	if (!m_spModel)
	{
		m_spModel = std::make_shared<KdModelWork>();
		m_spModel->SetModelData("Asset/Models/Map/Cage1/Cage1.gltf");
	}

	if (!m_pCollider)
	{
		m_pCollider = std::make_unique<KdCollider>();

		// 幅と厚みは見た目に合わせ、高さだけ極端に長くして、上から入れないようにする
		// (モデルの高さ1が57倍されるので、Extents.yの9だと足元から約1,000の高さになる)
		DirectX::BoundingBox wallBox;
		wallBox.Center = DirectX::XMFLOAT3(0.0f, 9.0f, 0.0f);
		wallBox.Extents = DirectX::XMFLOAT3(0.5f, 9.0f, 0.1f);
		m_pCollider->RegisterCollisionShape("CageWall", wallBox, KdCollider::TypeBump);
	}

	// 通常の描画に加えて、にじむ光の描画も行う
	m_drawType = eDrawTypeLit | eDrawTypeBright;

	// 檻の中のマスにも、魔法ブロックを置かせない
	// 当たり判定の半分の大きさ(ローカル)：幅0.5×scale.x、厚み0.1×scale.z
	const float yawRad = DirectX::XMConvertToRadians(yawDeg);
	const float lx     = 0.5f * scale.x;
	const float lz     = 0.1f * scale.z;

	// 回転後の「ワールドで見た半分の大きさ」(Y回転だけなので、cosとsinの絶対値で足せばよい)
	const float hx = fabsf(cosf(yawRad)) * lx + fabsf(sinf(yawRad)) * lz;
	const float hz = fabsf(sinf(yawRad)) * lx + fabsf(cosf(yawRad)) * lz;

	// マスの「中心」で判定するので、マスの半分(4)だけ広げておく
	constexpr float cellHalf = BlockGridManager::GridSize * 0.5f;
	BlockGridManager::Instance().AddForbiddenZone(
		Math::Vector3(basePos.x - hx - cellHalf, basePos.y - cellHalf, basePos.z - hz - cellHalf),
		Math::Vector3(basePos.x + hx + cellHalf, basePos.y + scale.y + cellHalf, basePos.z + hz + cellHalf));

	// 檻が立っている範囲(開いていても、ここにはブロックを入れさせない)
	m_zoneMin = Math::Vector3(basePos.x - hx, basePos.y, basePos.z - hz);
	m_zoneMax = Math::Vector3(basePos.x + hx, basePos.y + scale.y, basePos.z + hz);

	// 魔法ブロックはマスの「中心」で判定するので、マスの半分(4)だけ広げて登録
	const Math::Vector3 margin(cellHalf, cellHalf, cellHalf);
	BlockGridManager::Instance().AddForbiddenZone(m_zoneMin - margin, m_zoneMax + margin);

	Math::Matrix scaleMat = Math::Matrix::CreateScale(scale);
	Math::Matrix rotMat   = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(yawDeg));
	Math::Matrix transMat = Math::Matrix::CreateTranslation(basePos);

	m_mWorld = scaleMat * rotMat * transMat;
}

void Cage::Update()
{
	// 全部のスイッチがオンのときだけ開く
	// 最初は「開く」と仮定して、1つでもオフのスイッチがあれば「閉じる」に変える
	bool active = !m_switches.empty();
	for (auto& sw : m_switches)
	{
		if (!sw || !sw->IsActive())
		{
			active = false;
			break;
		}
	}

	// 踏まれている間は待ち時間を満タンにし、離れたら減らす。０で閉まる
	if (active)
	{
		m_closeDelay = kCloseDelayFrames;
	}
	else if (m_closeDelay > 0)
	{
		--m_closeDelay;
	}
	const bool isOpening = (m_closeDelay > 0); // 待ち時間も「開いたまま」として扱う

	// 開閉が始まった瞬間だけ鳴らす
	if (isOpening != m_wasActive)
	{
		m_wasActive = isOpening;

		// 開く音と閉じる音を分ける
		const char* sePath = kCloseSePath;
		if (isOpening) { sePath = kOpenSePath; }

		// 前に鳴らしてから間もなければ、鳴らさない
		const ULONGLONG now = GetTickCount64();
		if (now - s_lastSeTick > kSameSeIntervalMs)
		{
			s_lastSeTick = now;

			// 前の音が鳴っていても止めて、新しい音を必ず鳴らす
			if (s_spcageSe) { s_spcageSe->Stop(); }

			s_spcageSe = KdAudioManager::Instance().Play(sePath, false);
			if (s_spcageSe)
			{
				s_spcageSe->SetVolume(0.35f);
			}
		}
	}

	// 開く間は消えていき、閉じる間は現れる
	if (isOpening)
	{
		m_dissolve = std::min(m_dissolve + kDissolveStep, 1.0f);
	}
	else
	{
		m_dissolve = std::max(m_dissolve - kDissolveStep, 0.0f);
	}

	// ほぼ消えたら通れる。現れ始めたら判定が戻る
	if (m_pCollider)
	{
		const bool canPass = (m_dissolve >= kPassDissolve);
		m_pCollider->SetEnableAll(!canPass);
	}
}

void Cage::DrawLit()
{
	if (!m_spModel) return;

	// 消えきったら描かない
	if (m_dissolve >= 1.0f) return;

	// 消えかけ・現れかけの間だけ、ディゾルブで描く
	if (m_dissolve > 0.0f)
	{
		float range = 0.08f;
		Math::Vector3 edgeColor = { 0.5f,1.0f,1.0f };
		KdShaderManager::Instance().m_StandardShader.SetDissolve(m_dissolve, &range, &edgeColor);
	}

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}

void Cage::DrawBright()
{
	if (!m_spModel) return;

	// 消えかけ・現れかけの間だけ光らせる(閉じている間と、消えきった後は光らせない)
	if (m_dissolve <= 0.0f || m_dissolve >= 1.0f) return;

	float range = 0.08f;
	Math::Vector3 edgeColor = { 0.5f,1.0f,1.0f };
	KdShaderManager::Instance().m_StandardShader.SetDissolve(m_dissolve, &range, &edgeColor);

	// 黒いモデルでも光るように、発光色(明るい水色)を足す
	const Math::Vector3 glowColor = { 0.5f, 1.0f, 1.0f };
	KdShaderManager::Instance().m_StandardShader.DrawModel(
		*m_spModel, m_mWorld, kWhiteColor, glowColor);
}

bool Cage::OverlapsZone(const Math::Vector3& center, float half) const
{
	// X・Y・Zの3軸すべてで範囲が重なっている時だけ「重なり」
	const bool overlapX = center.x + half > m_zoneMin.x && center.x - half < m_zoneMax.x;
	const bool overlapY = center.y + half > m_zoneMin.y && center.y - half < m_zoneMax.y;
	const bool overlapZ = center.z + half > m_zoneMin.z && center.z - half < m_zoneMax.z;

	return overlapX && overlapY && overlapZ;
}
