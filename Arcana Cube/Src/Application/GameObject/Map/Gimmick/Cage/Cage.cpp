#include "Cage.h"
#include "../Switch/Switch.h"
#include "../../../Block/BlockGridManager.h"

// 全Cage共通で1つずつ(複数の檻が同時に動いても重ねて鳴らさない)
static std::shared_ptr<KdSoundInstance> s_spCageOpenSe;
static std::shared_ptr<KdSoundInstance> s_spCageCloseSe;

void Cage::Init(const std::vector<std::shared_ptr<Switch>>& switches,
	const Math::Vector3& basePos, const Math::Vector3& scale,float maxHeight, float yawDeg)
{
	m_switches  = switches;
	m_basePos   = basePos;
	m_maxHeight = maxHeight;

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
		wallBox.Center  = DirectX::XMFLOAT3(0.0f, 9.0f, 0.0f);
		wallBox.Extents = DirectX::XMFLOAT3(0.5f, 9.0f, 0.1f);
		m_pCollider->RegisterCollisionShape("CageWall", wallBox, KdCollider::TypeBump);
	}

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

	// 踏まれている間は待ち時間を満タンにし、離れたら減らす。0で閉まる
	if (active)
	{
		m_closeDelay = kCloseDelayFrames;
	}
	else if (m_closeDelay > 0)
	{
		--m_closeDelay;
	}
	const bool isOpening = (m_closeDelay > 0);	// 待ち時間も「開いたまま」として扱う

	// 開き始めた瞬間だけ鳴らす
	if (isOpening != m_wasActive)
	{
		m_wasActive = isOpening;

		if (isOpening && (!s_spCageOpenSe || !s_spCageOpenSe->IsPlaying()))
		{
			s_spCageOpenSe = KdAudioManager::Instance().Play(kOpenSePath, false);
			if (s_spCageOpenSe) { s_spCageOpenSe->SetVolume(kSeVolume); }
		}
	}

	// 目標の高さへ、1フレームごとに近づける(DeltaTimeは使わない固定フレーム前提)
	float target = 0.0f;
	if (isOpening) { target = m_maxHeight; }

	if (m_currentHeight < target)
	{
		m_currentHeight = std::min(m_currentHeight + kOpenSpeed, target);
	}
	else if (m_currentHeight > target)
	{
		m_currentHeight = std::max(m_currentHeight - kCloseSpeed, target);

		// 下まで閉まりきった瞬間に「バン！」
		if (m_currentHeight <= 0.0f && (!s_spCageCloseSe || !s_spCageCloseSe->IsPlaying()))
		{
			s_spCageCloseSe = KdAudioManager::Instance().Play(kCloseSePath, false);
			if (s_spCageCloseSe) { s_spCageCloseSe->SetVolume(kSeVolume); }
		}
	}

	// 位置を動かせば、見た目も判定もついてくる
	Math::Vector3 pos = m_basePos;
	pos.y += m_currentHeight;
	SetPos(pos);

	// 下をくぐれる高さまで上がったら判定を消す。下がり始めたら戻す
	if (m_pCollider)
	{
		// maxHeightが低いMapでも消えるように、小さい方を使う
		const float passHeight = std::min(kPassHeight, m_maxHeight);

		const bool canPass = (m_currentHeight >= passHeight);
		m_pCollider->SetEnableAll(!canPass);
	}
}

void Cage::DrawLit()
{
	if (!m_spModel) { return; }

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}

bool Cage::OverlapsZone(const Math::Vector3& center, float half) const
{
	// X・Y・Zの3軸すべてで範囲が重なっている時だけ「重なり」
	const bool overlapX = center.x + half > m_zoneMin.x && center.x - half < m_zoneMax.x;
	const bool overlapY = center.y + half > m_zoneMin.y && center.y - half < m_zoneMax.y;
	const bool overlapZ = center.z + half > m_zoneMin.z && center.z - half < m_zoneMax.z;

	return overlapX && overlapY && overlapZ;
}
